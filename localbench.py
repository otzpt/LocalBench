"""LocalBench: give a local model real coding tasks with tools, then grade the result with hidden tests.

  python3 localbench.py selftest                     every task fails untouched and passes with its reference fix
  python3 localbench.py run MODEL [--run N] [--task NAME] [--name LABEL] [--extra JSON]
  python3 localbench.py report                       score and speed table from results/

MODEL is an Ollama model ("qwen4:35b-a3b-q4_K_M"), "openai:NAME" for any OpenAI-compatible server
(llama-server, Strata, vLLM, LM Studio) at $OPENAI_URL, default http://127.0.0.1:8080/v1,
or "opencode:PROVIDER/MODEL[#variant]" to run the task inside the OpenCode agent with its own prompt and tools,
using the providers in ~/.config/opencode.
--extra is merged into the request: sampling settings for OpenAI servers, Ollama "options" for Ollama.

Commands the model runs go through bubblewrap: no network, no $HOME, only the task folder is writable.
In opencode mode the whole OpenCode process runs in that sandbox, with network (it has to reach the model).
"""
import argparse
import importlib.util
import json
import os
import pathlib
import shlex
import shutil
import stat
import statistics
import subprocess
import tempfile
import threading
import time
import urllib.request

ROOT = pathlib.Path(__file__).resolve().parent
TASKS = sorted(p.name for p in (ROOT / "tasks").iterdir() if p.is_dir() and not p.name.startswith("_") and p.name != "__pycache__")
NUM_CTX = 65536
MAX_TOKENS = 40000  # large on purpose: thinking models scored 0 in early rounds only because they were cut off
MAX_STEPS = 80
MAX_WALL = 2 * 3600
TIMEOUT = 90 * 60
OUT_LIMIT = 12000
OUT_CAP = 4 << 20  # bytes kept from each of stdout and stderr; the rest is read and dropped
FILE_CAP = 4 << 20  # largest file the read and edit tools open
GRADE_CAP = 64 << 20  # files above this are left out of the graded copy
COMPACT_AT = NUM_CTX // 2  # tokens; the other half is room for one long answer
OLLAMA = os.environ.get("OLLAMA_URL", "http://127.0.0.1:11434") + "/api/chat"
OPENAI = os.environ.get("OPENAI_URL", "http://127.0.0.1:8080/v1") + "/chat/completions"

SYSTEM = ("You are a coding agent working in a project folder. Use the tools to read, edit and run code. "
          "Paths are relative to the project root. There is no network. "
          "When the work is finished, reply without calling tools and say what you changed and what you tested.")


def slug(model):
    return model.replace(":", "_").replace("/", "_")


def post(url, body):
    headers = {"Content-Type": "application/json"}
    if url == OPENAI and os.environ.get("OPENAI_KEY"):
        headers["Authorization"] = "Bearer " + os.environ["OPENAI_KEY"]
    t = time.time()
    req = urllib.request.Request(url, json.dumps(body).encode(), headers)
    r = json.load(urllib.request.urlopen(req, timeout=TIMEOUT))
    return r, round(time.time() - t, 1)


def chat(model, messages, tools, extra):
    """Returns {message, content, thinking, calls, tokens, prompt_tokens, wall, tok_s, cut}.

    `message` is what goes back into the history; calls = [(id, name, args dict or None)].
    """
    if model.startswith("openai:"):
        body = {"model": model[7:], "messages": messages, "tools": tools, "max_tokens": MAX_TOKENS, "stream": False, **extra}
        r, wall = post(OPENAI, body)
        msg, use = r["choices"][0]["message"], r.get("usage") or {}
        tokens, prompt = use.get("completion_tokens") or 0, use.get("prompt_tokens") or 0
        tok_s = (r.get("timings") or {}).get("predicted_per_second") or tokens / max(wall, 0.1)
        cut = r["choices"][0].get("finish_reason") == "length"
        thinking = msg.get("reasoning_content") or ""
    else:
        body = {"model": model, "messages": messages, "tools": tools, "stream": False,
                "options": {"num_ctx": NUM_CTX, "num_predict": MAX_TOKENS, **extra}}
        r, wall = post(OLLAMA, body)
        msg = r["message"]
        tokens, prompt = r.get("eval_count") or 0, r.get("prompt_eval_count") or 0
        tok_s = tokens / r["eval_duration"] * 1e9 if r.get("eval_duration") else 0
        cut = r.get("done_reason") == "length"
        thinking = msg.get("thinking") or ""
    calls = []
    for c in msg.get("tool_calls") or []:
        a = c["function"].get("arguments")
        if isinstance(a, str):
            try:
                a = json.loads(a)
            except ValueError:
                a = None
        calls.append((c.get("id"), c["function"]["name"], a if isinstance(a, dict) else None))
    return {"message": msg, "content": msg.get("content") or "", "thinking": thinking, "calls": calls,
            "tokens": tokens, "prompt_tokens": prompt, "wall": wall, "tok_s": round(tok_s, 1), "cut": cut}


def tool(name, desc, **props):
    return {"type": "function", "function": {"name": name, "description": desc, "parameters": {
        "type": "object", "required": list(props),
        "properties": {k: {"type": "string", "description": v} for k, v in props.items()}}}}


TOOLS = [
    tool("list_files", "List every file in the project."),
    tool("read_file", "Read a text file.", path="file path"),
    tool("write_file", "Create or overwrite a file.", path="file path", content="full new content"),
    tool("edit_file", "Replace one exact piece of text in a file. old_text must occur exactly once.",
         path="file path", old_text="text to replace", new_text="replacement"),
    tool("run_command", "Run a shell command in the project root (60 s limit). Returns exit code and output.",
         command="shell command"),
]


def system_dirs():
    """/bin, /lib and friends are symlinks into /usr on most distros and real folders on some. Copy what the host has."""
    out = []
    for d in ("/bin", "/sbin", "/lib", "/lib32", "/lib64"):
        if os.path.islink(d):
            out += ["--symlink", os.readlink(d), d]
        elif os.path.isdir(d):
            out += ["--ro-bind", d, d]
    return out


def sandbox(work, command, timeout=60, net=False, binds=()):
    home = pathlib.Path.home()
    # net: OpenCode has to reach the model server or a cloud API, so it shares the network and reads /etc (DNS, TLS).
    cmd = ["bwrap", "--unshare-all", *(["--share-net", "--ro-bind", "/etc", "/etc"] if net else []),
           "--die-with-parent", "--new-session", "--clearenv",
           "--ro-bind", "/usr", "/usr", *system_dirs(),
           "--ro-bind", "/etc/ld.so.cache", "/etc/ld.so.cache", "--ro-bind-try", "/etc/alternatives", "/etc/alternatives",
           "--proc", "/proc", "--dev", "/dev", "--tmpfs", "/tmp", "--dir", "/tmp/home",
           # Rust through rustup lives in $HOME, which is otherwise hidden. Only the toolchains are shown, read-only.
           "--ro-bind-try", str(home / ".rustup"), "/opt/rustup", "--ro-bind-try", str(home / ".cargo" / "bin"), "/opt/cargo-bin",
           *binds, "--bind", str(work), "/work", "--chdir", "/work",
           "--setenv", "PATH", "/opt/cargo-bin:/usr/lib/rustup/bin:/usr/local/bin:/usr/bin:/bin",
           "--setenv", "HOME", "/tmp/home", "--setenv", "RUSTUP_HOME", "/opt/rustup", "--setenv", "CARGO_HOME", "/tmp/cargo",
           "--setenv", "LANG", "C.UTF-8", "--setenv", "TERM", "xterm-256color",
           "timeout", "-k", "2", str(timeout), "bash", "-c", command]
    if shutil.which("systemd-run"):  # memory and process caps; without systemd the sandbox still runs, uncapped
        cmd = ["systemd-run", "--user", "--scope", "-q", "--expand-environment=no", "-p", "MemoryMax=6G", "-p", "TasksMax=512", *cmd]
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, stdin=subprocess.DEVNULL)
    bufs = [bytearray(), bytearray()]

    def drain(f, buf):  # keeps reading so the command never blocks, keeps only the first OUT_CAP bytes
        while chunk := f.read(65536):
            buf += chunk[:max(0, OUT_CAP - len(buf))]

    readers = [threading.Thread(target=drain, args=(f, b)) for f, b in zip((p.stdout, p.stderr), bufs)]
    for r in readers:
        r.start()
    try:
        p.wait(timeout + 30)
    except subprocess.TimeoutExpired:
        p.kill()
        p.wait()
    for r in readers:
        r.join()
    return p.returncode, bytes(bufs[0] + bufs[1]).decode("utf-8", "replace")


def inside(work, path):
    p = (work / path).resolve()
    if not p.is_relative_to(work.resolve()):
        raise ValueError("path is outside the project")
    return p


def regular(p):
    """The read and edit tools run on the host: refuse pipes, devices and huge files the model may have made."""
    st = os.stat(p)
    if not stat.S_ISREG(st.st_mode):
        raise ValueError("not a regular file")
    if st.st_size > FILE_CAP:
        raise ValueError(f"file is larger than {FILE_CAP} bytes")
    return p


def unsafe(path):
    """Links, pipes, devices and huge files. Graders run on the host and write into the copy, so none of these may be in it."""
    try:
        st = os.lstat(path)
    except FileNotFoundError:
        return False
    return not (stat.S_ISDIR(st.st_mode) or (stat.S_ISREG(st.st_mode) and st.st_size <= GRADE_CAP))


def scrub(root):
    """Removes what unsafe() matches. Run after every command, since the model's own programs run during grading.
    bwrap has its own PID namespace, so nothing from the command is still running when this walks the tree."""
    for folder, dirs, names in os.walk(root):
        for n in dirs + names:
            q = os.path.join(folder, n)
            if unsafe(q):
                os.unlink(q)
        dirs[:] = [d for d in dirs if os.path.isdir(os.path.join(folder, d)) and not os.path.islink(os.path.join(folder, d))]


def clip(s):
    return s if len(s) <= OUT_LIMIT else s[:OUT_LIMIT // 2] + "\n... (cut) ...\n" + s[-OUT_LIMIT // 2:]


def files(work):
    skip = {"target", "node_modules", "__pycache__", ".git"}
    return sorted(str(p.relative_to(work)) for p in work.rglob("*")
                  if p.is_file() and not skip & set(p.relative_to(work).parts))


def call_tool(work, name, a):
    try:
        if a is None:
            return "error: arguments were not valid JSON"
        if name == "list_files":
            return "\n".join(files(work)) or "(empty)"
        if name == "read_file":
            return clip(regular(inside(work, a["path"])).read_text(errors="replace"))
        if name == "write_file":
            p = inside(work, a["path"])
            if p.exists():
                regular(p)
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(a["content"])
            return "ok"
        if name == "edit_file":
            p = regular(inside(work, a["path"]))
            s = p.read_text()
            n = s.count(a["old_text"])
            if n != 1:
                return f"error: old_text occurs {n} times, must be exactly 1"
            p.write_text(s.replace(a["old_text"], a["new_text"]))
            return "ok"
        if name == "run_command":
            code, out = sandbox(work, a["command"])
            return f"exit code {code}\n{clip(out)}"
        return f"error: no tool named {name}"
    except Exception as e:
        return f"error: {type(e).__name__}: {e}"


def compact(messages, keep=8):
    """Shrinks old steps in place. The request, answers, code and the last `keep` messages stay as they are."""
    for m in messages[2:-keep]:
        m.pop("thinking", None)
        m.pop("reasoning_content", None)
        if m["role"] == "tool" and len(m["content"]) > 300:
            m["content"] = m["content"][:200] + "\n[rest of this old output removed to save space, run it again if you need it]"


def grade(task, work, final=""):
    spec = importlib.util.spec_from_file_location("check_" + task.replace("-", "_"), ROOT / "tasks" / task / "check.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    # Graded on a copy, so a hidden test never lands in the saved result.
    with tempfile.TemporaryDirectory() as d:
        copy = pathlib.Path(d) / "w"
        shutil.copytree(work, copy, ignore=lambda folder, names: [n for n in names if unsafe(os.path.join(folder, n))])

        def sh(command, timeout=60):
            result = sandbox(copy, command, timeout)
            scrub(copy)
            return result

        return mod.check(copy, sh, ROOT / "tasks" / task / "repo", final)


def run(model, task, n, label, extra):
    out = ROOT / "results" / label / f"run{n}" / task
    if (out / "result.json").exists():
        return
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    work = out / "work"
    shutil.copytree(ROOT / "tasks" / task / "repo", work)
    messages = [{"role": "system", "content": SYSTEM},
                {"role": "user", "content": (ROOT / "tasks" / task / "prompt.md").read_text()}]
    log, tokens, start, end, final, peak, compacted = [], 0, time.time(), "steps", "", 0, 0
    for _ in range(MAX_STEPS):
        try:
            r = chat(model, messages, TOOLS, extra)
        except Exception as e:
            detail = e.read().decode("utf-8", "replace")[:500] if hasattr(e, "read") else ""
            log.append({"error": repr(e)[:300], "detail": detail})
            end = "error"
            break
        tokens += r["tokens"]
        peak = max(peak, r["prompt_tokens"] + r["tokens"])
        messages.append(r["message"])
        entry = {k: r[k] for k in ("content", "thinking", "tokens", "prompt_tokens", "wall", "tok_s", "cut")}
        entry["tools"] = []
        for cid, name, args in r["calls"]:
            res = call_tool(work, name, args)
            entry["tools"].append({"name": name, "args": args, "result": res[:3000]})
            m = {"role": "tool", "content": res, "tool_name": name}
            if cid:
                m["tool_call_id"] = cid
            messages.append(m)
        log.append(entry)
        (out / "log.json").write_text(json.dumps(log, ensure_ascii=False, indent=1))
        if r["cut"]:
            end = "cut"
            break
        if not r["calls"]:
            end, final = "done", r["content"]
            break
        if time.time() - start > MAX_WALL:
            end = "wall"
            break
        if r["prompt_tokens"] + r["tokens"] > COMPACT_AT:
            compact(messages)
            compacted += 1
    (out / "log.json").write_text(json.dumps(log, ensure_ascii=False, indent=1))
    if end == "error":  # server or memory problem, not a wrong answer: no result.json, so the next run retries it
        print(f"{label:34} run{n} {task:12} SERVER ERROR, not scored: {log[-1]['detail'][:200]}", flush=True)
        return
    checks = grade(task, work, final)
    shutil.rmtree(work / "target", ignore_errors=True)
    ok = sum(v for _, v in checks)
    res = {"model": model, "extra": extra, "end": end, "steps": len(log), "tokens": tokens, "peak_context": peak,
           "compacted": compacted, "wall": round(time.time() - start), "passed": ok, "total": len(checks),
           "checks": checks, "final": final}
    (out / "result.json").write_text(json.dumps(res, ensure_ascii=False, indent=1))
    print(f"{label:34} run{n} {task:12} {ok:2}/{len(checks):2} end={end:5} steps={len(log):2} "
          f"tok={tokens:6} peak={peak:6} {res['wall']:5}s", flush=True)


def run_opencode(model, task, n, label, instructions=None):
    """Runs the task through `opencode run` and grades it like run(). model is PROVIDER/MODEL[#variant]."""
    out = ROOT / "results" / label / f"run{n}" / task
    if (out / "result.json").exists():
        return
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    work = out / "work"
    shutil.copytree(ROOT / "tasks" / task / "repo", work)
    (out / "prompt.txt").write_text((ROOT / "tasks" / task / "prompt.md").read_text())
    shutil.copy(out / "prompt.txt", work / ".localbench-prompt")  # read inside the sandbox, so no shell quoting
    # The model's commands run in this sandbox, with network. So it gets a per-run config holding only the provider
    # under test, and only that provider's auth.json entry, never the real files (backups and other keys live there).
    # SIMPLIFICATION: the selected provider's key is still readable inside the sandbox, and the network is open.
    # Use a local server or a low-limit key. Upgrade path: a host-side proxy that adds the key, reached through a socket.
    home = pathlib.Path.home()
    provider = model.split("/")[0]
    secrets = pathlib.Path(tempfile.mkdtemp(prefix="localbench-oc-"))
    try:
        cfg_file = home / ".config" / "opencode" / "opencode.json"
        cfg = json.loads(cfg_file.read_text()) if cfg_file.exists() else {}
        mini = {"$schema": cfg.get("$schema", "https://opencode.ai/config.json"), "share": "disabled",
                "providers": {provider: cfg["providers"][provider]} if provider in cfg.get("providers", {}) else {}}
        (secrets / "config").mkdir(mode=0o700)
        (secrets / "config" / "opencode.json").write_text(json.dumps(mini))
        if instructions:  # OpenCode reads a global AGENTS.md from its config folder
            shutil.copy(instructions, secrets / "config" / "AGENTS.md")
        binds = ["--ro-bind", str(secrets / "config"), "/tmp/home/.config/opencode"]
        auth_file = home / ".local" / "share" / "opencode" / "auth.json"
        entry = json.loads(auth_file.read_text()).get(provider) if auth_file.exists() else None
        if entry is not None:
            (secrets / "auth.json").write_text(json.dumps({provider: entry}))
            binds += ["--ro-bind", str(secrets / "auth.json"), "/tmp/home/.local/share/opencode/auth.json"]
        for f in secrets.rglob("*"):
            f.chmod(0o700 if f.is_dir() else 0o600)
        command = ('p=$(cat .localbench-prompt); rm .localbench-prompt; '
                   f'exec opencode run --standalone --auto --archived --format json -m {shlex.quote(model)} "$p"')
        start = time.time()
        code, text = sandbox(work, command, MAX_WALL, net=True, binds=binds)
    finally:
        shutil.rmtree(secrets, ignore_errors=True)
    (out / "opencode.jsonl").write_text(text)
    log, open_step, final, tokens, peak = [], None, "", 0, 0
    for line in text.splitlines():
        try:
            e = json.loads(line)
        except ValueError:
            continue
        part = e.get("part", {})
        if e.get("type") == "step_start":
            open_step = {"start": e["timestamp"], "tools": []}
        elif e.get("type") == "tool_use" and open_step is not None:
            st = part.get("state", {})
            open_step["tools"].append({"name": part.get("tool"), "args": st.get("input"), "result": str(st.get("output", ""))[:3000]})
        elif e.get("type") == "text":
            final = part.get("text", "")
        elif e.get("type") == "step_finish" and open_step is not None:
            t = part.get("tokens", {})
            gen = t.get("output", 0) + t.get("reasoning", 0)
            secs = (e["timestamp"] - open_step["start"]) / 1000
            # Step time includes reading the prompt, so this is lower than pure generation speed.
            open_step.update(tokens=gen, prompt_tokens=t.get("input", 0) + t.get("cache", {}).get("read", 0),
                             wall=round(secs, 1), tok_s=round(gen / secs, 1) if secs > 0 and gen else None, reason=part.get("reason"))
            tokens += gen
            peak = max(peak, open_step["prompt_tokens"] + gen)
            log.append(open_step)
            open_step = None
    (out / "log.json").write_text(json.dumps(log, ensure_ascii=False, indent=1))
    if not log:  # OpenCode or the server failed before the model did anything: not scored, the next run retries it
        print(f"{label:34} run{n} {task:12} NO STEPS (exit {code}), not scored: {text[-300:]!r}", flush=True)
        return
    end = "done" if log[-1].get("reason") == "stop" else ("wall" if time.time() - start > MAX_WALL else f"exit{code}")
    checks = grade(task, work, final)
    shutil.rmtree(work / "target", ignore_errors=True)
    ok = sum(v for _, v in checks)
    res = {"model": "opencode:" + model, "extra": {"instructions": str(instructions)} if instructions else {}, "end": end, "steps": len(log), "tokens": tokens, "peak_context": peak,
           "compacted": 0, "wall": round(time.time() - start), "passed": ok, "total": len(checks),
           "checks": checks, "final": final}
    (out / "result.json").write_text(json.dumps(res, ensure_ascii=False, indent=1))
    print(f"{label:34} run{n} {task:12} {ok:2}/{len(checks):2} end={end:5} steps={len(log):2} "
          f"tok={tokens:6} peak={peak:6} {res['wall']:5}s", flush=True)


def selftest():
    bad = False
    for t in TASKS:
        with tempfile.TemporaryDirectory() as d:
            for label in ("untouched", "reference"):
                w = pathlib.Path(d) / label
                shutil.copytree(ROOT / "tasks" / t / "repo", w)
                if label == "reference":
                    shutil.copytree(ROOT / "tasks" / t / "ref", w, dirs_exist_ok=True)
                c = grade(t, w, "REFERENCE")
                fails = [k for k, v in c if not v]
                good = bool(fails) if label == "untouched" else not fails
                bad |= not good
                print(f"{t:12} {label:10} {len(c) - len(fails):2}/{len(c):2} {'ok' if good else 'PROBLEM'}", flush=True)
    raise SystemExit(bad)


def report():
    """One line per model and run, then each task's score across runs."""
    rows = {}
    for f in sorted((ROOT / "results").glob("*/run*/*/result.json")):
        label, run_, task = f.parts[-4:-1]
        r = json.loads(f.read_text())
        log = f.with_name("log.json")
        speeds = [e["tok_s"] for e in json.loads(log.read_text()) if e.get("tok_s")] if log.exists() else []
        d = rows.setdefault(label, {}).setdefault(run_, {"tasks": {}, "speeds": [], "wall": 0})
        d["tasks"][task] = (r["passed"], r["total"], r["end"])
        d["speeds"] += speeds
        d["wall"] += r["wall"]
    print("| Model | Run | Tasks | Checks passed | Minutes | Median tok/s |\n|---|---|---|---|---|---|")
    for label, runs in sorted(rows.items()):
        for run_, d in sorted(runs.items()):
            p = sum(v[0] for v in d["tasks"].values())
            t = sum(v[1] for v in d["tasks"].values())
            speed = f"{statistics.median(d['speeds']):.0f}" if d["speeds"] else "-"
            print(f"| {label} | {run_} | {len(d['tasks'])}/{len(TASKS)} | {p}/{t} | {d['wall'] // 60} | {speed} |")
    print("\n| Model | " + " | ".join(TASKS) + " |\n|---|" + "---|" * len(TASKS))
    for label, runs in sorted(rows.items()):
        cells = []
        for t in TASKS:
            got = [d["tasks"][t] for d in runs.values() if t in d["tasks"]]
            cells.append(" ".join(f"{p}/{n}" + ("" if e == "done" else f" ({e})") for p, n, e in got) or "-")
        print(f"| {label} | " + " | ".join(cells) + " |")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("cmd", choices=["run", "selftest", "report"])
    p.add_argument("model", nargs="?")
    p.add_argument("--run", type=int, default=1, help="run number, to repeat a model (default 1)")
    p.add_argument("--task", choices=TASKS, help="only this task")
    p.add_argument("--name", help="results folder name (default: the model name)")
    p.add_argument("--instructions", help="opencode mode: a file given to OpenCode as its global AGENTS.md")
    p.add_argument("--extra", type=json.loads, default={}, help='JSON merged into the request, e.g. \'{"temperature": 1.0}\'')
    a = p.parse_args()
    if a.cmd == "selftest":
        selftest()
    elif a.cmd == "report":
        report()
    else:
        if not a.model:
            p.error("run needs a MODEL")
        for t in [a.task] if a.task else TASKS:
            if a.model.startswith("opencode:"):
                run_opencode(a.model.removeprefix("opencode:"), t, a.run, a.name or slug(a.model), a.instructions)
            else:
                run(a.model, t, a.run, a.name or slug(a.model), a.extra)
