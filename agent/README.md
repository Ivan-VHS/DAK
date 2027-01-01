# DAK Host Hardware Inventory Agent

Python 3 standard library only. The script retains its historical `duckos_hardware_agent.py` filename; the product name is DAK. Start with a read-only report:

`offline_ai_host.py` serves one local GGUF model over numeric loopback. It does not download weights or packages, accept API keys, call cloud endpoints or execute model-generated tools.

See [DAK Offline AI Fabric v1](../docs/OFFLINE_AI_FABRIC_V1.md) for the model catalog, offline setup, local API and isolation boundary.

\`\`\`powershell
python agent/duckos_hardware_agent.py export-drivers --output D:\\DAKDriverBackup
python agent/duckos_hardware_agent.py scan-driver-updates --output driver-offers.json
python agent/duckos_hardware_agent.py install-driver-update --update-id <GUID> --backup-dir D:\\DAKDriverBackup
\`\`\`

~~~sh
python agent/offline_ai_host.py doctor --catalog agent/models/catalog.local.json
python -m unittest discover -s agent/tests -v
~~~

The model and a compatible `llama-cpp-python` runtime must already be present locally. Use `pip --no-index` with an operator-managed wheelhouse.

## Hardware inventory agent

The hardware snapshot workflow remains read-only. Windows driver export and installation stay separate, explicit workflows; never let an AI model execute a privileged driver operation.

## Neuro code improvement — offline-only

`neuro_improve.py` uses the DAK local GGUF host. It does not accept provider API keys or non-loopback endpoints.

1. Register a local GGUF model in `agent/models/catalog.local.json` with its actual SHA-256 and reviewed licence.
2. Start `python agent/offline_ai_host.py serve --catalog agent/models/catalog.local.json --model <local-model-id>`.
3. Set `DAK_NEURO_MODEL` to that exact catalog id, then run:

~~~powershell
python agent/neuro_improve.py propose --root . --base-ref origin/main --output build/neuro/neuro-proposal.json
python agent/neuro_improve.py apply --root . --proposal build/neuro/neuro-proposal.json --confirm-sha256 <exact-patch-sha256>
~~~

The reviewer defaults to `http://127.0.0.1:8765/v1/chat/completions`; an override must use numeric loopback HTTP. The model can return findings and a patch, but cannot execute commands, write files directly, approve a review or merge. The native admission gate and exact patch-hash confirmation remain mandatory.

## Offline knowledge retrieval

`offline_rag.py` builds a local SQLite FTS5 index and answers questions from retrieved source passages using the local DAK model host. It has no vector or remote search service and is intentionally lexical/BM25 in v1.

~~~sh
python agent/offline_rag.py index --root ./docs
python agent/offline_rag.py search --query "local inference policy"
python agent/offline_rag.py ask --model <local-model-id> --question "What does the policy allow?"
~~~

Answers include the exact retrieved file and line spans. A local model is required for `ask`; `index` and `search` work without loading a model.


## Offline model manager and hardware inventory

`offline_model_manager.py` scans already-present GGUF files, calculates SHA-256 digests, prepares a review-only catalogue and reports local CPU/RAM/NVIDIA availability. It never downloads weights or packages, accepts a licence automatically or loads a model.

~~~sh
python agent/offline_model_manager.py hardware
python agent/offline_model_manager.py scan --root ~/.local/share/dak/models --output agent/models/catalog.local.json
~~~

Review every model licence and set `license_accepted` to `true` only after review. Then verify the catalogue before inference:

~~~sh
python agent/offline_model_manager.py verify --catalog agent/models/catalog.local.json --root ~/.local/share/dak/models
~~~


## Local ASR, TTS and OCR

`offline_media_tools.py` uses only preinstalled local engines and assets. It never downloads weights, voices, language packs or Python dependencies.

~~~sh
python agent/offline_media_tools.py asr --audio ./voice.wav --model-dir ./models/whisper-small --language uk
python agent/offline_media_tools.py tts --text "Offline speech." --model ./models/piper/uk_UA-voice.onnx --output ./speech.wav
python agent/offline_media_tools.py ocr --image ./scan.png --languages eng+ukr
~~~

- ASR: local faster-whisper model directory; CPU default, CUDA optional.
- TTS: Piper binary, local ONNX voice and `.onnx.json` sidecar.
- OCR: Tesseract binary and installed language data.
