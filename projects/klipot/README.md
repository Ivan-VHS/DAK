# Klipot — Security Center

Klipot is the central, local-first security control plane for Duck. It brings specialist security signals together without pretending that every specialist tool is a full endpoint antivirus or a network firewall.

## What works in v1

- **Host protection inventory:** reads Microsoft Defender antivirus and Windows Firewall profile state on Windows; reads ClamAV and UFW/firewalld/nftables/PF availability and state on supported hosts.
- **On-demand scanning:** runs ClamAV against a selected file or directory with bounded recursion, file/scan-size limits, symlink traversal disabled and a timeout. On Windows it can request a custom Microsoft Defender scan through MpCmdRun; if the provider cannot return a portable clean verdict, Klipot reports unknown rather than clear.
- **Unified evidence intake:** imports bounded JSON reports from BAV, Beelzebul and OPlague without importing or executing their code.
- **Conservative aggregation:** preserves component identity, gives blocked precedence over review, treats unknown as not clear and uses the maximum risk score rather than adding scores from overlapping scanners.
- **Privacy:** no network calls, no upload, no deletion, no quarantine and no firewall-rule modification.

## Quick start

From this directory:

~~~sh
python -m klipot status
python -m klipot status --json
python -m klipot scan ./Downloads --json
python -m klipot ingest ./reports/bav-report.json ./reports/beelzebul-report.json
~~~

Install as a local CLI:

~~~sh
python -m pip install .
klipot status
~~~

For scan command exit codes: 0 means a provider-confirmed clear result, 1 means a provider reported findings for review, and 2 means unavailable, failed, timed-out or unknown.

## Integration map

| Existing solution | Klipot role | Boundary |
|---|---|---|
| BAV | Endpoint scan / signed policy report intake | BAV bundle signature trust and native enforcement are separate gates |
| Beelzebul (Reaper) | Repository and supply-chain audit report intake | Repository scanner; not host-file real-time antivirus |
| OPlague | Driver/package/signature evidence intake | Inspection evidence is not permission to install a driver |
| Duck capability ledger | Future authoritative access-control signal | Klipot v1 does not issue or revoke kernel capabilities |
| Host firewall | Read-only profile/ruleset state | Klipot does not alter host firewall rules |

## Important status semantics

The state ready means a provider was found and its documented status was observed. It does not mean the entire machine is safe. States degraded, unavailable, unknown, timeout and error are never converted into a clean verdict. A firewall state is kept separate from a malware verdict.

Klipot v1 does not implement kernel process blocking, on-access filesystem interception, a native quarantine broker, signed BAV bundle verification, cloud reputation or behavioral sandboxing. Those remain explicit future integration gates.

## Tests

~~~sh
python -m unittest discover -s tests -v
~~~

The project uses only the Python standard library.

## Consolidation workstream v2

The v2 consolidation keeps Python as the local orchestration layer, adds a separately testable Reaper policy contract and records explicit maturity boundaries for the specialist security components. These additions do not claim kernel enforcement or replace the existing native Duck security authority.

- [Capability and maturity matrix](docs/CAPABILITY_MATRIX_V2.md)
- [Unified architecture and trust boundaries](docs/UNIFIED_ARCHITECTURE_V2.md)
- [Specialist integration map](docs/INTEGRATION_MAP_V2.md)
- [Release and assurance gate](docs/RELEASE_GATE_V2.md)
- [Reaper policy source](reaper/klipot_policy.rpr)

The Reaper contract is checked and executed by the dedicated `.github/workflows/klipot-reaper.yml` workflow against the pinned Reaper commit. Its output is a recommendation only; all privileged host actions remain behind their owning provider and capability boundary.
