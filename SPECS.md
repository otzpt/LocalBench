# Test machine

Every published result in this repo ran on this one desktop. Overclocks are listed because they change speed numbers; scores should not depend on them.

## Hardware

| Part | Model |
|---|---|
| GPU | MSI GeForce RTX 2080 SUPER, 8 GB GDDR6 (Turing, compute capability 7.5) |
| CPU | AMD Ryzen 5 7600X, 6 cores / 12 threads, one CCD |
| RAM | 32 GB DDR5, 2 x 16 GB TEAMGROUP T-Create (rated 6000 MT/s) |
| Motherboard | MSI MAG X870E GAMING PLUS WIFI, BIOS 1.A63 |
| CPU cooler | Thermalright Assassin 120, single-tower air |
| Case | Lian Li O11 Dynamic Mini V2, 9 x Arctic P12 Pro PST fans, positive pressure |
| Power supply | MSI MAG A750GL, 750 W, 80 Plus Gold |
| Storage | Kingston NV2 1 TB NVMe (OS and models), Kingston NV3 1 TB NVMe |
| Monitor | Philips Evnia 27", curved, 1080p 240 Hz |

## Overclocks

### GPU (LACT)

| Setting | Value |
|---|---|
| Core clock offset | +25 MHz |
| Memory clock offset | +1000 MHz |
| Voltage boost | 25% |
| Power limit | 250 W (the card's default and maximum) |
| Target temperature | 88 °C |
| PowerMizer mode | Prefer maximum performance |
| Fan control | Stock curve |

Read from the LACT config. The memory offset matters most here: a model partly on the GPU is limited by memory bandwidth, not by core clock.

### CPU (BIOS)

| Setting | Value |
|---|---|
| Mode | Precision Boost Overdrive |
| Boost override | +200 MHz |
| Curve Optimizer | -25, all cores |
| PPT / TDC / EDC | limits removed |

Measured in October with TDC 205 A / EDC 225 A (raising them further did not change clocks): 30 minutes of Prime95 Small FFTs on 12 threads with 0 errors, 5.13 GHz mean all-core clock, 95.6 °C peak. Zen 4 is built to boost until it reaches about 95 °C, so the peak is expected under this load.

### RAM (BIOS)

| Setting | Value |
|---|---|
| Speed | 6200 MT/s (from 6000) |
| Memory controller | UCLK = MCLK, 1:1 (3100 MHz) |
| Infinity Fabric (FCLK) | 2067 MHz |
| Timings | tuned by hand |
| Voltage | 1.43 V |

The CPU settings, RAM speed and timings are as the owner gave them on 2026-12-27. The RAM controller ratio, FCLK and voltage come from notes taken in October 2026 and were not re-read from the BIOS. The GPU values and drive models were read from the machine on 2026-12-27.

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
