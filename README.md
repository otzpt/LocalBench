# LocalBench

Real tasks for local AI models, graded by hidden tests and compilers, on a normal PC.

You do not need a $5,000 GPU or an AI rig to run a useful model at home. Every result here comes from one desktop with a 2019 gaming card with 8 GB of VRAM ([SPECS.md](SPECS.md)).

## Leaderboard

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="leaderboard/overall-dark.png">
  <img alt="Overall score per model: qwen4 3-bit on Strata 91.0%, qwen4 Q4 89.6%, gemma4 88.9%, qwen3.6 84.7%, gpt-oss 76.8%, laguna 61.4%, nemotron 53.9%, qwen3-coder 52.2%" src="leaderboard/overall-light.png">
</picture>

| # | Model | Overall | Contest problems | Logic in casual chat | Real bug fix in Rust | tok/s |
|---|---|---|---|---|---|---|
| 1 | `Qwen4-35B-A3B IQ3_XXS (3-bit)` | **91.0%** | 79% | 100% | 94% | 112 |
| 2 | `qwen4:35b-a3b-q4_K_M` | **89.6%** | 81% | 100% | 88% | 57.6 |
| 3 | `gemma4:26b` | **88.9%** | 85% | 100% | 81% | 45.3 |
| 4 | `qwen3.6:35b-a3b-coding` | **84.7%** | 79% | 100% | 75% | 46.7 |
| 5 | `gpt-oss:20b` | **76.8%** | 92% | 95% | 44% | 43.5 |
| 6 | `laguna-xs-2.1` | **61.4%** | 67% | 80% | 38% | 65.5 |
| 7 | `nemotron-3.5-lightning` | **53.9%** | 67% | 95% | 0% | 27 |
| 8 | `qwen3-coder:30b` | **52.2%** | 60% | 65% | 31% | 44.5 |

**Overall** is the mean of the three tests every ranked model took. Models that skipped one are not ranked (see [why](#read-this-before-trusting-a-score)). The 3-bit row ran on Strata; every other ranked model ran on Ollama, at the quant their tag pulls. tok/s is generation speed on this PC, measured in the contest round, except the 3-bit row (median of the agent runs).

The top three are a tie: 2.1 points cover them, and one contest run alone can move a model by 3 problems (19 points on that test). The two Qwen4 rows also got a larger token budget than the older models on two of the three tests. What the top row does show: the 3-bit file on Strata kept the Q4's quality at about twice the speed.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="leaderboard/tests-dark.png">
  <img alt="The three tests side by side for each ranked model" src="leaderboard/tests-light.png">
</picture>

### Not ranked yet

These took fewer tests, so they have no overall score.

| Model | Engine | Contest problems | LocalBench agent tasks | tok/s |
|---|---|---|---|---|
| `flint-1.1:40b-a2b-q4_K_M` | Ollama | 94% | - | 57 |
| `Sage-Evolve-35B Q4_K_M` | Ollama | 85% | - | 55 |
| `qwen3:14b` | Ollama | 71% | - | 14.6 |
| `qwen3.5:9b` | Ollama | 54% | - | 69.2 |
| `glm-4.7-flash` | Ollama | 52% | - | 45.6 |
| `qwen2.5-coder:14b` | Ollama | 50% | - | 13.3 |
| `gemma3:12b` | Ollama | 27% | - | 18.8 |
| `qwen2.5-coder:7b` | Ollama | 27% | - | 75.8 |


### LocalBench agent tasks

The tasks in this repo, where the model works with tools and hidden tests grade the result. Two runs each, out of 87 checks.

| Setup | Run 1 | Run 2 | Minutes per run | Median tok/s |
|---|---|---|---|---|
| Qwen4 Q4_K_M on Ollama | 87/87 | 85/87 | 21, 30 | 41 |
| Qwen4 IQ3_XXS (3-bit) on [Strata](https://github.com/Niko1221/Strata) | 84/87 | 80/87 | 9, 9 | 112 |

The 3-bit model also ran the three `h` tasks (a C string list, an INI parser and a score table, 52 checks): 50/52 in both runs. Every missed check was a compiler warning or a leak, not a wrong result. The Q4 row has not run them in this harness yet.

The 3-bit model on Strata is about 2.7x faster per token and finishes in less than half the time, for a few lost checks. Both fit an 8 GB card with the rest of the model in system RAM. Per-task scores: `python3 localbench.py report`.

### Inside the Codebreu editor

The same agent tasks with the system prompt and tools of [Codebreu](https://github.com/otzpt/Codebreu), three rounds each, 78 checks per round. The harness is not in this repo because the prompt comes from an AGPL/GPL project; [what it did and the full results](results/codebreu-prompt/).

| Setup | Average | Minutes per round |
|---|---|---|
| Q4_K_M, Ollama | 98% | 42 (clean round) |
| IQ3_XXS, Strata, effort high | 96% | 10 |
| IQ3_XXS, Strata, effort xhigh | 90% | 15 to 25 |

### Inside the OpenCode agent

`python3 localbench.py run opencode:PROVIDER/MODEL` runs a task inside [OpenCode](https://opencode.ai) (2.6.7) with its own prompt and tools, in the same sandbox, and grades it with the same hidden tests. `--instructions FILE` gives OpenCode an AGENTS.md. Two runs each on the four tasks every setup ran (`2-c-top` and the three `h` tasks, 64 checks):

| Setup | Run 1 | Run 2 | Median tok/s |
|---|---|---|---|
| Qwen4 IQ3_XXS, Strata, this repo's harness | 60/64 | 60/64 | 105-110 |
| Qwen4 IQ3_XXS, Strata, OpenCode | 62/64 | 64/64 | 109-111 |
| same, OpenCode with a personal instruction file | 62/64 | 63/64 | 104 |
| same, OpenCode with an older version of that file | 62/64 | 61/64 | 105 |
| Glimmer 30B IQ2_S (dense), Strata, OpenCode | 60/64 | - | 4 |

The instruction file is the owner's own coding rules and is not in this repo. With two runs per row, the differences between the OpenCode rows are within run-to-run noise. The dense 30B model scored the same as the MoE model but ran at 4 tok/s, because on 8 GB most of a dense model's weights are read from system RAM for every token.

## Where the speed comes from

Same 8 GB card, same prompts, each setup from a fresh load ([details and raw output](results/speed/)):

| Setup | Median tok/s |
|---|---|
| Ollama, Q4_K_M | 48 |
| Ollama, the same IQ3_XXS file Strata uses | 38 |
| Strata, IQ3_XXS, MTP off | 81 |
| Strata, IQ3_XXS, MTP on | 96 (112 in the coding agent runs) |

The 3-bit file alone made Ollama slower, not faster. The engine doubled the speed with the same file, and the model's draft head (MTP) added the rest.

## Read this before trusting a score

Small benchmarks can make a weaker model look stronger, or a strong one look weak. These are the ways it happens here, with the cases where we saw it.

- **Token budgets decide scores.** Thinking models need room. In the contest test, older models had 14,000 output tokens per answer: gemma4 was cut off 6 times out of 48 and scored zero each time. Re-run with 30,000 tokens, those problems take it from 13.7 to about 15.0 out of 16, ahead of gpt-oss. Newer models got 40,000. A model that answers short looks better under a small budget.
- **Contest problems reward contest training.** gpt-oss:20b is first on contest problems (92%) and fourth overall, because it scored 44% on the real Rust fix. Clean puzzles with exact statements are a different skill from editing a real project.
- **Averages hide missing tests.** A model that only took the easy tests would get a high average. That is why only models with all three tests get an overall score.
- **Few runs, real noise.** gpt-oss scored 16, 13 and 15 out of 16 on the same contest problems. A gap of a few points between models is not a ranking.
- **Default settings, not tuned ones.** Each model ran with its Ollama defaults (except where noted). Some models do much better with their makers' recommended sampling, so a model can be underrated here.
- **One machine, one engine version.** Engines change. A tool-call parsing bug in one Ollama version can cost a model points that a later version gives back.
- **Language.** Most prompts are in Portuguese (Portugal), written the way a real user writes. A model weak in Portuguese loses points that have nothing to do with code.
- **Hand grading.** The logic chat and the Rust fix were graded by reading and running the answers against a written key, by an AI reviewer (Claude), not a person. Everything else is graded by code.
- **Scores do not show honesty.** Several models said they had "verified" or "tested" things that did not work. One claimed an AddressSanitizer pass that its own log showed never ran. A high score does not mean you can skip reviewing what a model writes.
- **Public tasks can leak into training.** The tasks in this repo and their answers are public. A model trained on them would score well without being better. If that starts to look likely, the tasks will be replaced.

## The tests

| Test | What the model does | Graded by | In this repo |
|---|---|---|---|
| Contest problems | 16 problems from ToPAS 2025 and 2026, a Portuguese programming contest. Any language | the official examples plus 12 hidden tests each | No, the problems belong to the contest |
| Logic in casual chat | 10 logic questions asked casually, some with a detail changed from the textbook version. Two runs | a written answer key | Not yet |
| Real bug fix in Rust | Fix a real bug in a Zed-based editor: an install button that ran Windows package managers on Linux. Must compile, with 2 retries | `cargo check`, then 4 requirements scored 0, 0.5 or 1 | Not yet |
| LocalBench agent tasks | Work in a small project with tools until done | hidden tests | Yes, `tasks/` |

The agent tasks in this repo:

| Task | Language | The request |
|---|---|---|
| `1-py-ledger` | Python | Monthly totals are wrong when there are refunds. Find the root cause, fix it, add a test that catches it |
| `2-c-top` | C | A program crashes or prints garbage on big inputs. Fix the memory bugs without changing the output. Graded under ASan and UBSan |
| `3-rs-logq` | Rust | Add two flags described in the README, standard library only |
| `4-js-cart` | JavaScript | A coupon plus a sale gives the wrong total. Project rules and a test that contradicts the docs both matter |
| `5-py-kv` | Python | Build a small key-value server over HTTP from a spec |
| `6-py-tests` | Python | Write tests for a correct module. Graded by planting bugs and checking the tests catch them |
| `7-py-review` | Python | Review a file with planted bugs and list the real ones by line number |
| `h1-strlist`, `h2-ini`, `h3-scores` | C | "Make me a .h lib for X and tell me the functions": a string list, an `.ini` reader, a saved top-10 table. Checked for no warnings under `-Werror`, two translation units, every behaviour under ASan and UBSan, no leaks, `main.c` untouched, every function listed |

`python3 localbench.py selftest` proves the grading is fair: every task fails untouched and passes with its reference fix.

## Run it

```sh
git clone https://github.com/otzpt/LocalBench && cd LocalBench
python3 localbench.py selftest
python3 localbench.py run qwen4:35b-a3b-q4_K_M        # an Ollama model
python3 localbench.py run openai:my-model             # any OpenAI-compatible server
python3 localbench.py report
```

Linux only, standard library Python, no pip installs. [SETUP.md](SETUP.md) has the requirements, the exact engine settings behind the published results, and how to run the 3-bit Strata setup.

Every command the model runs goes through bubblewrap: no network, no access to your home folder, only the task folder is writable. With systemd, each command is also capped at 6 GB of RAM and 512 processes. Disk space is not capped. The graders work on a copy without links or special files, and the file tools only open regular files under 4 MB.

## Get involved

- **Want a model tested?** [Request a model](../../issues/new?template=model-request.yml).
- **Want to see a kind of test?** [Suggest a test](../../issues/new?template=test-idea.yml). Tests here are graded by code, so the idea needs a way to check the answer.
- **Ran it on your hardware?** Open a pull request with your `results/<model>/` folder, and say your GPU, CPU, RAM, engine version, quant and settings. Small hardware is welcome: what works on a 4 GB laptop is the point.

## License

MIT. The harness, tasks and this README were written with Claude Code.
