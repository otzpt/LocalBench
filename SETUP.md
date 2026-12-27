# Setup

How to run LocalBench, and how the published results were produced so they can be repeated. The machine itself is described in [SPECS.md](SPECS.md).

## 1. Requirements

Linux, with:

| Tool | Why |
|---|---|
| `bwrap` (bubblewrap) | runs every command the model sends, with no network and no access to your home folder |
| Python 3.9 or newer | the harness; standard library only |
| `gcc`, `make` | the C tasks, graded under AddressSanitizer and UBSan |
| Node.js | the JavaScript task |
| Rust (`cargo`) | the Rust task; from your distro or from rustup |
| matplotlib | optional, only for `leaderboard/build.py` |

Then check that the sandbox and graders work on your machine:

```sh
python3 localbench.py selftest
```

Every line must end in `ok`: each task fails untouched and passes with its reference fix. If a line says `PROBLEM`, the results from that machine are not comparable.

## 2. Ollama

Install Ollama from [ollama.com](https://ollama.com/download). The published runs used these service settings (see SPECS.md for what each does):

```sh
sudo systemctl edit ollama
```
```ini
[Service]
Environment="OLLAMA_FLASH_ATTENTION=1"
Environment="OLLAMA_KV_CACHE_TYPE=q8_0"
```

Then pull a model and run it:

```sh
ollama pull qwen4:35b-a3b-q4_K_M
python3 localbench.py run qwen4:35b-a3b-q4_K_M
python3 localbench.py run qwen4:35b-a3b-q4_K_M --run 2
```

The harness sets the context (65,536) and the output limit (40,000) on every request, so the model's own defaults for those do not matter. Sampling is left at the model's defaults unless you pass `--extra`.

## 3. Strata, for the 3-bit Qwen4 run

[Strata](https://github.com/Niko1221/Strata) keeps the most used experts of a mixture-of-experts model on the GPU and the rest in system RAM. Install it with the instructions in its README.

Download both files from [ISTA-DASLab/Qwen4-35B-A3B-GSQ-RCO-GGUF](https://huggingface.co/ISTA-DASLab/Qwen4-35B-A3B-GSQ-RCO-GGUF) into one folder:

| File | Size |
|---|---|
| `Qwen4-35B-A3B-GSQ-RCO-IQ3_XXS-00001-of-00002.gguf` | 15.5 GB |
| `Qwen4-35B-A3B-ngram-BF16.gguf` | 41 GB |

The published run used the full BF16 n-gram table. Strata does not offer that table for IQ3_XXS by itself, so it was linked in as the quant's second part:

```sh
ln -s Qwen4-35B-A3B-ngram-BF16.gguf Qwen4-35B-A3B-GSQ-RCO-IQ3_XXS-00002-of-00002.gguf
strata launch --model-path "$PWD/Qwen4-35B-A3B-GSQ-RCO-IQ3_XXS-00001-of-00002.gguf" \
  --context 65536 --vision off --parallel 1 --access local --port 8080
```

Check that the generated config's `--ple-gguf` points at the BF16 table. Then run with the sampling Qwen recommends for thinking:

```sh
python3 localbench.py run openai:qwen4-35b-a3b-gsq-rco-iq3_xxs \
  --name strata_qwen4-35b-a3b-gsq-rco-iq3_xxs \
  --extra '{"temperature": 1.0, "top_p": 0.95, "top_k": 20, "min_p": 0}'
```

The model name after `openai:` must match what the server lists at `http://127.0.0.1:8080/v1/models`. Stop the server with `strata launch --stop`.

## 4. Other OpenAI-compatible servers

llama-server (llama.cpp), vLLM and LM Studio all work the same way:

```sh
OPENAI_URL=http://127.0.0.1:1234/v1 python3 localbench.py run openai:MODEL_NAME --name my-setup
```

If you build llama.cpp yourself for an NVIDIA card, build it for your card only: `-DGGML_CUDA=ON -DCMAKE_CUDA_ARCHITECTURES=<your compute capability, e.g. 75> -DGGML_NATIVE=ON -DCMAKE_BUILD_TYPE=Release`. `nvidia-smi --query-gpu=compute_cap --format=csv` prints the compute capability.

## 5. Reports and charts

```sh
python3 localbench.py report       # tables from every run in results/
python3 leaderboard/build.py       # leaderboard tables and charts from leaderboard/scores.json
```

## Before you compare numbers

- Close games and other GPU programs. A model that fits only just is slowed down a lot by anything else using VRAM.
- Run the same model at least twice. Scores move by a few checks between runs, see the README.
- Write down the engine version, the quant and every setting you changed, and put them in your pull request.
