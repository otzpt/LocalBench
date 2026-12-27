# Codebreu system prompt test

The same kind of agent run as LocalBench, but with the system prompt and tool names of the Codebreu editor, so the result says how a model behaves inside that editor. Run on 2026-12-27.

## Why the harness is not here

The prompt is [Codebreu's `system_prompt.hbs` at commit 21707f4](https://github.com/otzpt/Codebreu/blob/21707f4324177793aee34d184ecbf3300b87072d/crates/agent/src/templates/system_prompt.hbs). Codebreu is a Zed fork under AGPL/GPL, and LocalBench is MIT, so neither the prompt nor the script that fills it in can be copied into this repository. The results below are the models' own output and are published here.

What the script did, so it can be rebuilt from the linked file:

- Kept the prompt up to its non-agent branch, removed the `spawn_agent` block and the other template tags, and filled in: Linux, `/bin/bash`, date 2026-12-27, one project root `/work`, and the model name.
- Tools named as in Codebreu: `list_directory`, `read_file`, `grep`, `write_file`, `edit_file`, `terminal` (60 s limit). They map onto LocalBench's own tools and sandbox.
- 131,072 context, 90,000 tokens per answer, the same hidden checks as LocalBench.
- Tasks: `h1-strlist`, `h2-ini`, `h3-scores`, `2-c-top`, `6-py-tests` (78 checks per round).

## Setups

| Folder | Model | Engine | Settings |
|---|---|---|---|
| `qwen4-fast_latest` | Qwen4-35B-A3B Q4_K_M | Ollama 0.40.22 | temperature 1, top_k 20, top_p 0.95, min_p 0, draft_num_predict 1 |
| `strata_strata-high` | Qwen4-35B-A3B GSQ-RCO IQ3_XXS | Strata 0.2.44, MTP on | same sampling, reasoning effort high (default) |
| `strata_strata-xhigh` | same | same | same sampling, reasoning effort xhigh |

## Results

| Setup | Round 1 | Round 2 | Round 3 | Average | Minutes per round |
|---|---|---|---|---|---|
| Q4, Ollama | 76/78 | 76/78 | 78/78 | 76.7 (98%) | 42, 41, 67 |
| 3-bit, Strata, high | 76/78 | 74/78 | 75/78 | 75.0 (96%) | 9.7, 9.8, 10.7 |
| 3-bit, Strata, xhigh | 75/78 | 61/78 | 75/78 | 70.3 (90%) | 25.3, 14.6, 22.5 |

Per task (checks, minutes):

| Setup | Round | h1-strlist | h2-ini | h3-scores | 2-c-top | 6-py-tests |
|---|---|---|---|---|---|---|
| Q4 | 1 | 16/16, 3 | 18/18, 6 | 18/18, 15 | 10/12, 2 | 14/14, 13 |
| Q4 | 2 | 16/16, 2 | 18/18, 7 | 18/18, 18 | 10/12, 5 | 14/14, 6 |
| Q4 | 3 | 16/16, 2 | 18/18, 4 | 18/18, 48 | 12/12, 5 | 14/14, 6 |
| 3-bit high | 1 | 16/16, 1 | 18/18, 2 | 18/18, 2 | 12/12, 2 | 12/14, 1 |
| 3-bit high | 2 | 16/16, 0 | 18/18, 1 | 16/18, 2 | 10/12, 1 | 14/14, 3 |
| 3-bit high | 3 | 16/16, 1 | 18/18, 2 | 17/18, 2 | 10/12, 2 | 14/14, 1 |
| 3-bit xhigh | 1 | 16/16, 1 | 18/18, 3 | 18/18, 4 | 10/12, 4 | 13/14, 10 |
| 3-bit xhigh | 2 | 16/16, 1 | 18/18, 1 | 1/18, 1 | 12/12, 3 | 14/14, 5 |
| 3-bit xhigh | 3 | 16/16, 1 | 18/18, 2 | 17/18, 10 | 10/12, 3 | 14/14, 5 |

## Reading it

- The Q4 scored about 2 checks more per round; the 3-bit on `high` finished each round about 4 times faster. Three rounds is a small sample, and a 2-check gap is close to noise.
- `xhigh` was slower and worse than `high`. Its 1/18 on `h3-scores` in round 2 is an empty final answer: the model wrote its tool call inside its thinking.
- Both quants lost checks on the same things: long-name truncation in `2-c-top`, and small slips or leftover warnings in `h3-scores`.
- The Q4 times in rounds 2 and 3 are inflated. Ollama's process grew from 17 to 23 GB during the long session, filled RAM and swap, and slowed generation (round 3's `h3-scores` took 48 minutes against 15 to 18 before). The last two tasks of round 3 and round 2's `6-py-tests` ran after a fresh load. Round 1, 42 minutes, is the clean Q4 time.
- The Q4 run was paused twice: once for the speed tests, once to reload Ollama with free RAM. Both times the task that had just started was thrown away and run again from the start, so no task was timed across a pause.
