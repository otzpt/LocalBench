# Settings for the published results

Hardware for all of them: RTX 2080 SUPER 8 GB (memory +1000 MHz), Ryzen 5 7600X (PBO), 32 GB DDR5 6200, Arch Linux.
Same harness limits for all: 40,000 output tokens per answer, 65,536 context, 80 steps.

| Folder | Engine | Model file | Sampling | Date |
|---|---|---|---|---|
| `ollama_qwen4_35b-a3b-q4_K_M` | Ollama 0.40.22, about 70% CPU / 30% GPU | `qwen4:35b-a3b-q4_K_M` from the Ollama library | the model's own defaults | 2026-12-15 |
| `strata_qwen4-35b-a3b-gsq-rco-iq3_xxs` | Strata 0.2.44 (Qwen4 engine 0.1.94), 64k context, int8 KV cache, MTP drafts on | [ISTA-DASLab/Qwen4-35B-A3B-GSQ-RCO-GGUF](https://huggingface.co/ISTA-DASLab/Qwen4-35B-A3B-GSQ-RCO-GGUF) IQ3_XXS, with the BF16 n-gram table | temperature 1.0, top_p 0.95, top_k 20, min_p 0, reasoning effort high | 2026-12-27 |

Speeds are generation only: Ollama's `eval_duration`, Strata's `predicted_per_second`. Reading the prompt is not included.
These two runs were made with the harness this repo grew out of. Its agent loop, tools, limits and graders are the same as `localbench.py`.
