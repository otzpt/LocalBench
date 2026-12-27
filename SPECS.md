# Test machine

Every published result in this repo ran on this one desktop. Overclocks are listed because they change speed numbers; scores should not depend on them.

## Hardware

| Part | Model | Settings |
|---|---|---|
| GPU | MSI GeForce RTX 2080 SUPER, 8 GB GDDR6 (Turing, compute capability 7.5) | Overclocked with [LACT](https://github.com/ilya-zlobintsev/LACT), see below |
| CPU | AMD Ryzen 5 7600X, 6 cores / 12 threads | Precision Boost Overdrive on. The kernel reports a 5.65 GHz max clock |
| RAM | 32 GB DDR5, two modules | 6200 MT/s |
| Motherboard | MSI X870E GAMING PLUS WIFI | BIOS 1.A63 |
| Storage | NVMe SSD | Models load from the same drive as the OS |

## GPU overclock (LACT)

| Setting | Value |
|---|---|
| Core clock offset | +25 MHz |
| Memory clock offset | +1000 MHz |
| Voltage boost | 25% |
| Power limit | 250 W (the card's default and maximum) |
| Target temperature | 88 °C |
| PowerMizer mode | Prefer maximum performance |
| Fan control | Stock curve |

The memory offset matters most here: a model partly on the GPU is limited by memory bandwidth, not by core clock.

## Not recorded

These live in the BIOS and cannot be read from Linux, so they are not listed rather than guessed: the PBO limits and Curve Optimizer values, the RAM timings and whether they come from an EXPO profile, and the CPU cooler.

## Software

| Component | Version |
|---|---|
| OS | Arch Linux, kernel 7.3 |
| NVIDIA driver | 620.85.02 |
| CUDA toolkit | 13.5 |
| Ollama | 0.40.22 |
| Strata | 0.2.44 (Qwen4 engine 0.1.94) |
| Python | 3.14 |
| CPU governor | performance |

## Ollama service settings

| Variable | Value | Effect |
|---|---|---|
| `OLLAMA_FLASH_ATTENTION` | `1` | flash attention on |
| `OLLAMA_KV_CACHE_TYPE` | `q8_0` | context cache in 8-bit, about half the memory of the default |
| `LLAMA_ARG_FIT_TARGET` | `1500` | leaves about 1.5 GB of VRAM free when placing layers, so the desktop stays responsive |
| `LLAMA_ARG_MMPROJ_OFFLOAD` | `0` | the vision projector stays off the GPU |

Context size and output limits are set per request by `localbench.py`, not by the service.
