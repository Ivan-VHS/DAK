# Duck + Pytyliki system tools provider v1

Duck already owns the canonical 563-entry `DKSYS-0001`–`DKSYS-0563` catalogue. This integration preserves those IDs and adds an explicit mapping for the first 14 native Linux read-only probes. It does not fork or regenerate the catalogue.

## Current integration state

- Reaper policy validates the source catalogue and the 14 binding tuples.
- Reaper admits only a bound DKSYS ID, an exact read capability, the trusted `linux-host-readonly-v1` target profile, and zero argument bytes.
- The return value is `host-bootstrap-only` plus the existing typed request envelope. Reaper does not run an OS operation.
- The Pytyliki submodule contains a C11 bootstrap compatibility module, not code compiled from Pytyliki source.
- A native host execution adapter is **not attached** to the Duck runtime. The host must independently validate caller identity, grant provenance and target identity before dispatching.

## Bound IDs

`DKSYS-0025`, `0041`, `0057`, `0063`, `0085`, `0109`, `0141`, `0199`, `0203`, `0209`, `0265`, `0361`, `0531`, `0533`. Every binding is read-only and Linux-only. Exact names, domain, capability and native operation are defined in `integrations/pytyliki/duck-pytyliki-system-tools-provider.v1.json` and cross-checked against `catalogs/duck-system-programs-563.v1.json`.

## Coverage truth

| Measure | Count |
|---|---:|
| Canonical DKSYS catalogue | 563 |
| Native bootstrap handlers | 14 |
| Entries with no native handler yet | 549 |
| Write handlers | 0 |
| Privileged handlers | 0 |

The other 549 entries remain policy-catalogued/native-adapter-required. Their presence in the catalogue is not evidence of implementation.

## Test contract

`tests/reaper/pytyliki_host_provider_v1.rpr` checks catalogue consistency, all 14 mapping rows, read-only effects, capability admission, target mismatch, unsupported arguments, and rejection of unbound write/privileged entries. It runs under both the Reaper reference interpreter and VM in CI.

The separate provider workflow builds and tests the submodule bootstrap on Linux, then performs smoke probes. This still does not count as Duck kernel/userland runtime attachment.
