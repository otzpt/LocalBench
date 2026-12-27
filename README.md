# LocalBench

Real coding tasks for local AI models, graded by hidden tests. Built to answer one question: **can the model on my normal PC actually do the work?**

You do not need a $5,000 GPU to run a useful coding model at home. The results below come from a 2019 gaming card with 8 GB of VRAM.

## Results

Qwen4-35B-A3B on an RTX 2080 SUPER (8 GB), Ryzen 5 7600X, 32 GB DDR5, Arch Linux. Two runs each.

| Setup | Run 1 | Run 2 | Minutes per run | Median tok/s |
|---|---|---|---|---|
| Q4_K_M on Ollama | 87/87 | 85/87 | 21, 30 | 41 |
| IQ3_XXS (3-bit) on [Strata](https://github.com/Niko1221/Strata) | 84/87 | 80/87 | 9, 9 | 112 |

Per task (run 1, run 2):

| Setup | ledger (Py) | top (C) | logq (Rust) | cart (JS) | kv (Py) | tests (Py) | review (Py) |
|---|---|---|---|---|---|---|---|
| Q4_K_M, Ollama | 8/8 8/8 | 12/12 10/12 | 13/13 13/13 | 13/13 13/13 | 19/19 19/19 | 14/14 14/14 | 8/8 8/8 |
| IQ3_XXS, Strata | 8/8 7/8 | 10/12 10/12 | 13/13 13/13 | 13/13 13/13 | 19/19 19/19 | 13/14 10/14 | 8/8 8/8 |

- The 3-bit model is about 2.7x faster per token and finishes in less than half the time, for a few lost checks. Both setups fit in 8 GB of VRAM with the rest of the model in system RAM.
- Both versions miss the same kind of bug in the C task: names of 16 or more characters get cut.
- The header tasks (`h1` to `h3`) are new and have no results with this harness yet.
- Exact settings for each run are in [results/README.md](results/README.md). Every result folder has the full log: each step, the model's thinking, every tool call and its output.

Two runs per setup is a small sample. A difference of a few checks between runs is normal.

## The tasks

Each task is a small project with a request written the way a real user writes it: short, informal, sometimes with typos. Most prompts are in Portuguese (Portugal), as they were first written. The model works with five tools (list, read, write, edit, run a command) until it says it is done. Then hidden tests grade the folder it left behind.

| Task | Language | What the model has to do |
|---|---|---|
| `1-py-ledger` | Python | Monthly totals are wrong when there are refunds. Find the root cause behind the symptom, fix it, add a test that catches it |
| `2-c-top` | C | A program crashes or prints garbage on big inputs. Fix the memory bugs without changing the output format. Graded under AddressSanitizer and UBSan |
| `3-rs-logq` | Rust | Add two flags described in the README, standard library only, without breaking what exists |
| `4-js-cart` | JavaScript | A coupon plus a sale price gives the wrong total. The project rules in `CONTRIBUTING.md` and a test that contradicts the docs both matter |
| `5-py-kv` | Python | Build a small key-value server over HTTP from a spec |
| `6-py-tests` | Python | Write tests for a correct module. Graded by planting bugs and checking the tests catch them |
| `7-py-review` | Python | Review a file with planted bugs and list the real ones by line number, without changing code |
| `h1-strlist` | C | A header-only dynamic string list |
| `h2-ini` | C | A header-only `.ini` config reader |
| `h3-scores` | C | A header-only top-10 score table saved to a file |

The header tasks match how many people use a local model while coding: "make me a .h lib for X and tell me the functions", while they write `main.c` themselves. Each one is checked for: compiling with no warnings under `-Wall -Wextra -Werror`, working when included from two `.c` files, every behaviour in the request (each case in its own process under ASan and UBSan), no leaks (LeakSanitizer), `main.c` left untouched, and the final message listing every function.

`python3 localbench.py selftest` proves the grading is fair: every task must fail when untouched and pass with its reference fix (`tasks/*/ref`).

## Run it

Linux only. You need `bwrap` (bubblewrap), Python 3.9 or newer, `gcc`, `make`, Node.js and Rust (`cargo`, from your distro or rustup). Nothing to install with pip.

```sh
git clone https://github.com/otzpt/LocalBench && cd LocalBench
python3 localbench.py selftest                       # check the sandbox and graders work on your machine
python3 localbench.py run qwen4:35b-a3b-q4_K_M        # an Ollama model
python3 localbench.py run openai:my-model             # any OpenAI-compatible server (llama-server, Strata, vLLM, LM Studio)
python3 localbench.py run qwen4:35b-a3b-q4_K_M --run 2 # a second run of the same model
python3 localbench.py report                          # tables from everything in results/
```

- OpenAI-compatible servers are read from `OPENAI_URL` (default `http://127.0.0.1:8080/v1`), with an optional `OPENAI_KEY`.
- `--extra '{"temperature": 1.0, "top_p": 0.95}'` passes sampling settings. For Ollama they go into `options`.
- `--task 2-c-top` runs one task, `--name` sets the results folder name.
- A finished task is skipped, so a stopped run can be resumed. A server error is not scored and runs again next time.

Limits, the same for every model: 40,000 output tokens per answer, 65,536 tokens of context, 80 steps and 2 hours per task. An answer still cut off by the limit is marked `cut`.

## Safety

Every command the model runs goes through bubblewrap: no network, no access to your home folder, and only the task folder is writable. With systemd, each command is also capped at 6 GB of RAM and 512 processes. Without systemd (Void, Alpine, Gentoo with OpenRC), the sandbox still runs, but without those caps. Disk space is not capped: a command can still fill the task folder. The graders run on a copy that leaves out links and special files, and the file tools refuse anything that is not a regular file under 4 MB.

## Add your results

Run the tasks on your hardware and open a pull request with your `results/<model>/` folder. In the pull request, say your GPU, CPU, RAM, the engine and its version, the quant, and any sampling settings. Slow hardware is welcome: showing what works on a 4 GB laptop is the point.

## Why not just trust the published benchmarks?

Model makers run their own benchmarks with their own harnesses, settings and prompts. Those numbers are real, but they are not your PC, your engine, your quant, or the way you write requests. In earlier rounds of these tests, gpt-oss:20b, a model with weak public coding scores, ranked near the top on contest problems. This bench is small and has its own bias (one PC, mostly Portuguese prompts, a few languages), so treat it as one more data point, measured in the open.

The tasks and reference fixes are public, so a model trained on this repo could learn the answers. If that ever looks likely, the tasks will be replaced.

## License

MIT. The harness and tasks were written with Claude Code.
