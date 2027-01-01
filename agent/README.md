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

Reports are local JSON files. Do not upload them publicly without reviewing them; hardware identifiers and machine details can be sensitive.


## Neuro code improvement

The optional developer-side AI reviewer is separate from the hardware agent. Build the DAK C11 admission library first, then configure `DAK_NEURO_ENDPOINT`, `DAK_NEURO_MODEL` and `DAK_NEURO_API_KEY` before running:

```powershell
python agent/neuro_improve.py propose --root . --base-ref origin/main --output build/neuro/neuro-proposal.json
python agent/neuro_improve.py apply --root . --proposal build/neuro/neuro-proposal.json --confirm-sha256 <exact-patch-sha256>
```

Review findings and the patch before applying. The tool cannot execute model-generated commands or make changes in protected kernel, boot, ABI, driver or CI areas.
