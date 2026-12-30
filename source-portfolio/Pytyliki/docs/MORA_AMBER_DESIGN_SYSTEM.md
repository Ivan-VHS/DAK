# Mora Revival · Native Win32 profile

Pytyliki's native workstation uses the shared Mora Revival palette. Existing compatibility macro names (`MORA_AMBER_*`, `MORA_DARK_*`, `MORA_LIGHT_*`) remain source-compatible aliases; the native Light/Dark selector now resolves to a graphite/gold dark profile or a warm-paper/walnut light profile.

| Role | Dark | Warm light |
|---|---|---|
| Workspace | `#050505` | `#F7F1E6` |
| Header | `#070707` | `#231911` |
| Input / card | `#101010` | `#FFFDF8` |
| Primary text | `#FFFFFF` | `#2B2118` |
| Supporting text | `#D8D8D8` | `#514334` |
| Muted metadata | `#A3A3A3` | `#6D5E4E` |
| Gold action | `#FFD700` | `#805400` |
| Hover / focus | `#FFE36E` | `#966B24` |
| Critical signal | `#FF7777` | `#A63D36` |
| Selection | `#3B3000` | `#F2E6D1` |
| Border | `#343434` | `#D6C6AE` |

Logs remain opaque and monospaced; measurement-specific telemetry remains semantic and is not recoloured to match the shell. No animation enters precision controls, C11 workers, FFI, benchmarks or processor execution.

## Verification

The UI policy tests cover dark and warm-light contrast, target geometry, spacing, motion bounds and font scaling. Native scaling, keyboard and physical-display review remains part of desktop release acceptance.
