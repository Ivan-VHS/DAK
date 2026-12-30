# DAK System Pulse

The native Mora / Blackline desktop exposes **System Pulse** from the System page and the home-page system summary.

## Signals

- **Desktop session:** the active Qt 6 host shell is running. This is not evidence of a kernel-launched desktop session.
- **Boot and kernel:** limited while the current process is a host-side shell.
- **Application surface:** counts native actions, launchable child processes, and catalogue-only records from the validated application catalogue.
- **Continuum:** reports whether the shared host state store is attached; it does not infer that a kernel provider is attached.
- **Root storage:** samples host root-volume capacity and marks the signal limited at 10% free or less.
- **Network and GPU/NPU:** remain unknown until the overview has a dedicated telemetry provider. Provider-specific readings remain available in their native panels.
- **Real-time security:** unavailable while file interception and launch blocking are not connected. On-demand scanning is a separate capability.

## State semantics

| State | Meaning |
| --- | --- |
| READY | A direct, positive local observation is available. |
| LIMITED | A feature exists with a documented boundary or reduced scope. |
| UNAVAILABLE | The capability is not connected in this session. |
| UNKNOWN | No authoritative sample is available; no healthy state is inferred. |

The summary counts signals. It does not manufacture an overall percentage or pass/fail score from missing telemetry. Storage percentage is computed only when capacity data is valid.

The snapshot is refreshed on demand and by the desktop's existing host-facts refresh cycle. It is read-only and does not start services, change device state, or apply system configuration.
