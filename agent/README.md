# DAK Host Hardware Inventory Agent

Python 3 standard library only. The script retains its historical `duckos_hardware_agent.py` filename; the product name is DAK. Start with a read-only report:

\`\`\`powershell
python agent/duckos_hardware_agent.py snapshot --output hardware-snapshot.json
\`\`\`

Windows driver operations are separate:

\`\`\`powershell
python agent/duckos_hardware_agent.py export-drivers --output D:\\DAKDriverBackup
python agent/duckos_hardware_agent.py scan-driver-updates --output driver-offers.json
python agent/duckos_hardware_agent.py install-driver-update --update-id <GUID> --backup-dir D:\\DAKDriverBackup
\`\`\`

The export folder must be empty and the path absolute. Run elevated for a full Driver Store export. Installation is never unattended: the agent rechecks the exact Windows Update ID, asks for a confirmation phrase, exports the existing Driver Store and creates a Windows System Restore checkpoint before installing one offer. The EULA must already have been reviewed and accepted by the user in Windows Update Settings; the agent will not accept it automatically. A failed prerequisite aborts the operation.

Linux snapshot collection reads sysfs/procfs/DMI/EFI where available. It does not invoke a package manager, load/unload modules or write firmware. macOS currently receives only a platform-level report.

Reports are local JSON files. Do not upload them publicly without reviewing them; hardware identifiers and machine details can be sensitive.


## Neuro code improvement — offline-only

The reviewer now uses the DAK local GGUF host. It does not accept provider API keys or non-loopback endpoints.

1. Install `llama-cpp-python` only from an operator-provided offline wheelhouse.
2. Place a GGUF model under the local model root and register it in `agent/models/catalog.local.json`, with its real SHA-256, context limit and reviewed licence.
3. Start `python agent/offline_ai_host.py --catalog agent/models/catalog.local.json --model <local-model-id> serve`.
4. Set `DAK_NEURO_MODEL` to that exact catalog id, then run:

```powershell
python agent/neuro_improve.py propose --root . --base-ref origin/main --output build/neuro/neuro-proposal.json
python agent/neuro_improve.py apply --root . --proposal build/neuro/neuro-proposal.json --confirm-sha256 <exact-patch-sha256>
```

The endpoint defaults to `http://127.0.0.1:8765/v1/chat/completions`; an override must use numeric loopback HTTP. The model may return findings and a patch, but cannot execute commands, write files directly, approve a review or merge. The native admission gate and exact patch-hash confirmation remain mandatory.

See [Offline AI Fabric v1](../docs/OFFLINE_AI_FABRIC_V1.md) for model setup, the local API and the limits of the network-isolation guarantee.
