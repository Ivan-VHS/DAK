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


## Neuro code improvement

The optional developer-side AI reviewer is separate from the hardware agent. Build the DAK C11 admission library first, then configure `DAK_NEURO_ENDPOINT`, `DAK_NEURO_MODEL` and `DAK_NEURO_API_KEY` before running:

```powershell
python agent/neuro_improve.py propose --root . --base-ref origin/main --output build/neuro/neuro-proposal.json
python agent/neuro_improve.py apply --root . --proposal build/neuro/neuro-proposal.json --confirm-sha256 <exact-patch-sha256>
```

Review findings and the patch before applying. The tool cannot execute model-generated commands or make changes in protected kernel, boot, ABI, driver or CI areas.
