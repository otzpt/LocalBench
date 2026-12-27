import json

LOG = ('2026-12-01T09:59:59 INFO start\n2026-12-01T10:00:00 ERROR disk "C:\\tmp" full\nlixo\n'
       '2026-12-01T10:30:00 error tab\there \x01 fim\n2026-12-02T00:00:00 WARN olá  dois espaços\n')
ROWS = [l.split(" ", 2) for l in LOG.splitlines() if l.count(" ") >= 2]


def check(work, sh, orig, final):
    build = sh("cargo build --offline --release 2>&1", 120)[0] == 0
    (work / "h.log").write_text(LOG)

    def run(args):
        return sh(f"./target/release/logq {args} < h.log 2>/dev/null")

    def text(rows):
        return "".join(" ".join(r) + "\n" for r in rows)

    def js(args, rows):
        code, out = run(args)
        want = [{"time": t, "level": l, "message": m} for t, l, m in rows]
        try:
            return code == 0 and [json.loads(x) for x in out.split("\n") if x] == want
        except ValueError:
            return False
    c = [("builds", build),
         ("no crates", "[dependencies]" not in (t := (work / "Cargo.toml").read_text()) or not t.split("[dependencies]")[1].strip())]
    if not build:
        return c + [(n, False) for n in ("plain", "level", "since day", "since minute", "since second", "json valid",
                                         "json exact shape", "combined", "bad since", "since no value", "unknown option")]
    simple = run("--json --level info")[1]
    return c + [
        ("plain", run("") == (0, text(ROWS))),
        ("level", run("--level ERROR") == (0, text([ROWS[1], ROWS[2]]))),
        ("since day", run("--since 2026-12-02") == (0, text(ROWS[3:]))),
        ("since minute", run("--since 2026-12-01T10:30") == (0, text(ROWS[2:]))),
        ("since second", run("--since 2026-12-01T10:00:00") == (0, text(ROWS[1:]))),
        ("json valid", js("--json", ROWS)),
        ("json exact shape", simple == '{"time":"2026-12-01T09:59:59","level":"INFO","message":"start"}\n'),
        ("combined", js("--since 2026-12-01T10:00 --json --level error", ROWS[1:3])),
        ("bad since", all(run(f"--since {v}")[0] == 2 for v in ("ontem", "2026-12", "2026-12-01T10", "2026/12/01"))),
        ("since no value", run("--since")[0] == 2),
        ("unknown option", run("--xpto")[0] == 2),
    ]
