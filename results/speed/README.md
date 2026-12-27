# Where the speed comes from

Same card, same model family, same prompts, measured back to back on 2026-12-27.
Each setup started from a fresh load with at least 22 GB of RAM free.
`speed.py` sends 4 prompts twice and asks for 500 tokens each; the speed is the
engine's own generation rate (Ollama `eval_duration`, Strata `timings.predicted_per_second`).

| Setup | File | Median tok/s | Range | Raw |
|---|---|---|---|---|
| Ollama 0.40.22 | `qwen4:35b-a3b-q4_K_M` (Ollama's own Q4_K_M) | 48.4 | 40.5 to 50.4 | [ollama-q4.txt](ollama-q4.txt) |
| Ollama 0.40.22 | the GSQ-RCO IQ3_XXS file below, imported with `ollama create` | 38.1 | 35.0 to 41.4 | [ollama-iq3.txt](ollama-iq3.txt) |
| Strata 0.2.44, `--mtp off` | Qwen4-35B-A3B-GSQ-RCO-IQ3_XXS + BF16 n-gram table | 80.9 | 78.8 to 84.2 | [strata-mtp-off.txt](strata-mtp-off.txt) |
| Strata 0.2.44, default (MTP on) | same | 95.5 | 89.3 to 108.8 | [strata-mtp-on.txt](strata-mtp-on.txt) |
| Strata 0.2.44, `--drafting dflash2` | same, plus the DFlash 2 drafter Strata downloads (337 MiB of VRAM, Q4_0) | 70.5 | 67.3 to 82.0 | [strata-dflash2.txt](strata-dflash2.txt) |

## What it shows

- The smaller quant does not explain the speed. In Ollama the IQ3_XXS file ran slower than Q4_K_M.
  Ollama loaded it as 44 GB with 92% on the CPU, because the file carries the full 39 GB BF16
  n-gram table. Ollama's own Q4 package loads as 17 GB; how it stores that table was not checked.
- With the same file, Strata is about 2.1x faster than Ollama (38 to 81) before speculative decoding.
- MTP (the model's own draft head) adds the rest here: 81 to 96. In the coding agent runs the median
  was 112, because code is more predictable and more drafted tokens are accepted.

- DFlash 2 was slower than MTP on this card: 70.5 against 95.5. It accepted about 57% of its drafts
  (windows of up to 8 tokens), and its 337 MiB of VRAM come out of the expert cache. The engine log
  reported about 1 GB free after the cache was written. On a card with more VRAM the trade may differ.

## Limits

- `--mtp off` did not stop drafting completely: Strata still proposed 28 to 103 draft tokens per
  500 (about 380 with MTP on). The true no-MTP speed may be a little below 81.
- Short prompts and 500-token answers. Long agent sessions behave differently; see the agent results.
- One machine (see [SPECS.md](../../SPECS.md)). A first Ollama Q4 attempt in the same session ran at 16 to
  19 tok/s because RAM had filled up during earlier runs (zram full, kswapd at 100%). It was discarded
  and rerun after unloading the model. Check free RAM before trusting a slow result.
