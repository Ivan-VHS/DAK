# DAK Offline AI Fabric v1

**Status:** local GGUF inference host implemented; model-specific hardware and quality qualification remain outstanding.  
**Network:** no outbound provider requests; loopback API only.  
**Artifacts:** operator-supplied local model weights, pinned by SHA-256 and licence acceptance.

## Purpose

DAK Offline AI Fabric is the shared local inference boundary for the Ivan-VHS project family. It removes mandatory dependence on hosted model APIs, account credentials, cloud fallbacks, external MCP services, runtime model downloads and telemetry. Applications call a local host; they do not run inference inside a kernel, combat tick, audio callback or GUI event loop.

This is a common runtime boundary, not a claim that one language model can replace every specialised neural system. A text model does not replace a diffusion image model, speech recogniser, music generator, OCR model or game policy network. Domain-specific inference remains owned by each product.

## Implemented v1 surface

`agent/offline_ai_host.py` provides:

- Local GGUF inference through an already-installed `llama-cpp-python` package.
- Chat Completions-compatible JSON API on numeric IPv4 loopback only.
- `GET /health`, `GET /v1/models` and `POST /v1/chat/completions`.
- No API keys; requests with an `Authorization` header are rejected.
- No cloud provider, remote endpoint, model download, telemetry upload or package installation.
- No tool/function execution, shell execution or model-generated command dispatch.
- A strict model catalog with local relative path, GGUF format, file-size ceiling, SHA-256, context/output limits and explicit licence acceptance.
- Path traversal and symlink rejection, digest verification before load and a second digest check after model initialisation.
- Bounded request sizes, message roles, token budgets and sampling parameters; unknown fields fail closed.
- Optional JSON-object response mode for structured local tasks.
- Prompt contents excluded from HTTP access logs.
- CPU as the default execution path; GPU offload must be explicitly requested and depends on the installed llama.cpp build.

The host loads one selected model per process. Multiple models require separate local instances; this version is not a dynamic multi-model scheduler.

## Network and trust boundary

The host binds to `127.0.0.1`, accepts loopback clients only and never calls an external inference endpoint. Common model-hub telemetry and proxy environment variables are disabled before importing the model runtime.

A loopback bind is not a machine-wide firewall. A separately launched ComfyUI process, custom node, plugin or another library may have its own network behaviour. For strict machine-wide isolation, run the application and every inference worker inside an OS firewall policy, network namespace or sandbox that denies outbound traffic. DAK does not silently change system firewall settings.

No pretrained model weights or third-party runtime binaries are redistributed. The operator supplies a local GGUF file and an offline-compatible runtime wheel. Review model and dataset terms before setting `license_accepted` to `true`.

## Offline installation

1. Put a compatible `llama-cpp-python` wheel in an operator-managed wheelhouse.
2. Install without package-index access:

   ~~~sh
   python -m pip install --no-index --find-links ./wheelhouse llama-cpp-python
   ~~~

3. Place a GGUF model beneath the local model root. The default is `~/.local/share/dak/models/`.
4. Copy `agent/models/catalog.example.json` to `agent/models/catalog.local.json`.
5. Enter the actual relative model path, SHA-256, context/output limits and reviewed licence. Set `license_accepted` to `true` only after review.
6. Verify the local catalog:

   ~~~sh
   python agent/offline_ai_host.py doctor --catalog agent/models/catalog.local.json
   ~~~

7. Start the model:

   ~~~sh
   python agent/offline_ai_host.py serve \
     --catalog agent/models/catalog.local.json \
     --model local-instruct-q4 --port 8765 \
     --threads 8 --gpu-layers 0
   ~~~

`--gpu-layers 0` selects CPU inference. A positive layer count is an explicit local accelerator request. There is no online fallback if the selected runtime or device is missing.

## Local API

Endpoint: `http://127.0.0.1:8765/v1/chat/completions`.

~~~json
{
  "model": "local-instruct-q4",
  "messages": [
    {"role": "system", "content": "You are a local assistant."},
    {"role": "user", "content": "Summarise this local note."}
  ],
  "max_tokens": 512,
  "temperature": 0.2,
  "top_p": 0.9,
  "seed": 721,
  "stream": false
}
~~~

The API rejects `tools`, function calls, credentials, arbitrary provider extensions and remote URLs. Applications dispatch tools only through deterministic host code after capability and argument validation. Model output is never executable authority.

## Ecosystem ownership

| Project | Offline AI responsibility | Safety boundary |
|---|---|---|
| DAK | Local model admission, inference host, lifecycle, privacy and resource policy | No inference in the kernel; no implicit network or privileged model action |
| Reaper | Typed model, prompt, retrieval, memory, generation and agent semantics | Host policy controls all side effects |
| SAM | Native neural/numerical primitives, evaluation and bounded training | No hidden telemetry or persistence |
| Pytyliki | CPU/GPU numerical kernels, calibration and hardware evidence | Measurements cannot autonomously control hardware |
| DIND | Local image/video diffusion and temporal media workflows | Every model and auxiliary node must be local; isolate external worker processes at OS level |
| VentuSample | Local music/audio analysis, ONNX inference and production assistance | No inference in a real-time audio callback |
| Potreby | Local post-round analysis and practice guidance | The eight-cell tactics and deterministic combat simulation remain authoritative |
| Kaskad | Local research assistance and counterexample discovery | Suggestions are not proofs or accepted axioms |
| Kungen | Source-grounded local retrieval and knowledge synthesis | Preserve source spans and corpus revision provenance |
| OPlague | Offline device-risk, driver and security evidence triage | Read-only recommendations; privileged changes require approval |
| Noi | Local media understanding and editing assistance | Native media pipeline owns editing operations |
| Builder-UPT | Local build diagnostics, code explanation and task planning | Build execution remains explicit and deterministic |

## Verification and maturity

Run the conformance suite:

~~~sh
python -m unittest discover -s agent/tests -v
python -m py_compile agent/offline_ai_host.py
~~~

The tests cover catalog digest/licence checks, path traversal, request boundaries and a loopback HTTP exchange with a deterministic fake model. They do not establish real-model quality, GPU correctness, speech/image/video generation, throughput or host-wide firewall isolation. Those require local tests with the exact model, runtime, driver and hardware.

Existing domain-specific offline foundations remain separate: DIND already has a strict local inference runner; VentuSample has local ONNX/audio analysis and a trainable settings assistant; Reaper has an offline reference Transformer and typed neural semantics. They are not silently replaced with a text-only server.

## Local retrieval and document Q&A

`agent/offline_rag.py` adds an offline source-grounded knowledge tool:

- Indexes Markdown, plain text, source code, Reaper files, JSON and YAML from an operator-selected local directory.
- Uses only Python's standard library and SQLite FTS5; no embedding service, vector database, browser or remote index is contacted.
- Splits files into bounded overlapping line chunks and stores the relative source path, line range and SHA-256 document record.
- Supports deterministic local full-text retrieval and BM25 ranking.
- Sends only retrieved local passages to the numeric loopback DAK host for answer generation.
- Requires source citations in the model response and prints the exact retrieved source spans separately.
- Rejects hostnames, HTTPS, remote addresses, redirects, proxy routing and API keys.

Build a local index:

~~~sh
python agent/offline_rag.py index --root ./docs --db ~/.local/share/dak/knowledge/docs.sqlite3
~~~

Search without invoking a model:

~~~sh
python agent/offline_rag.py search --db ~/.local/share/dak/knowledge/docs.sqlite3 --query "offline model weights"
~~~

Ask a question using the running local model:

~~~sh
python agent/offline_rag.py ask --db ~/.local/share/dak/knowledge/docs.sqlite3 \
  --model local-instruct-q4 --question "Which runtime limits are defined?"
~~~

This v1 retrieval layer is lexical/full-text BM25, not dense-vector semantic search. It deliberately makes no claim to embedding-based recall. An optional local embedding model and a separately qualified vector index can be added without changing the no-network boundary.


## Local model inventory and hardware diagnostics

`agent/offline_model_manager.py` scans only existing GGUF weights, writes a SHA-256-pinned catalog with `license_accepted=false`, verifies each reviewed local model through the host's strict admission gate, and reports CPU/RAM plus optional local `nvidia-smi` data. It does not download packages, models or drivers, load the weights, or change system firewall settings. Review every model licence and explicitly accept it before model admission.


## Offline speech and OCR adapters

`agent/offline_media_tools.py` adds local-only ASR, TTS and OCR:

- ASR uses a preinstalled `faster-whisper` runtime and a complete local Whisper model directory. It passes `local_files_only=True`, defaults to CPU and allows CUDA only when that local runtime supports it.
- TTS invokes an already-installed Piper executable with a local ONNX voice and its `.onnx.json` sidecar. It uses an argument vector, `shell=False`, a timeout and an offline process environment.
- OCR invokes an already-installed Tesseract executable with already-installed language data. There is no language-pack download.
- Audio/image input and output paths are local regular files. Model paths and sidecars must already exist. Symlink inputs and outputs are rejected.

Examples:

~~~sh
python agent/offline_media_tools.py asr --audio ./voice.wav --model-dir ./models/whisper-small --language uk
python agent/offline_media_tools.py tts --text "Offline speech." --model ./models/piper/uk_UA-voice.onnx --output ./speech.wav
python agent/offline_media_tools.py ocr --image ./scan.png --languages eng+ukr
~~~

The repository does not bundle voice/ASR model weights, Piper, Tesseract, tokenizer files or language packs. Install dependencies and assets from an operator-managed offline wheelhouse/media library. Missing assets fail closed; there is no download or cloud fallback.
