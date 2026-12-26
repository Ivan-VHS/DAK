# Mora System Pulse v1

## Purpose

System Pulse is the persistent, glanceable health indicator in Mora's top bar. It closes the gap between the desktop shell and MoonTreach System Intelligence Center: the current host-backed state is visible from every workspace, and one click opens the detailed system view.

The indicator is a navigation and status surface, not a second monitoring product.

## Data source and trust

- Read only `GET /api/moontreach/v1/overview`.
- Accept only snapshots that pass `validateOverview` and identify `source.runtime = native-host`.
- Use `system.overall_state` and `system.health_score` only when they are present and in range.
- Show `unknown` / `no signal` when the native host is absent, the request fails, or the host omits a recognized overall state.
- Never substitute browser preview metrics, hard-coded percentages, or inferred kernel health.

The pill does not request capabilities and cannot perform privileged actions. Staging, activation preparation and rollback remain inside System Intelligence Center and continue to require the Host capability checks and user confirmation defined by the existing contract.

## Shared overview feed

The System Pulse and System Intelligence Center subscribe to one in-module overview feed:

- First subscriber triggers an immediate snapshot request.
- All concurrent refreshes share the same in-flight request.
- One 30-second timer refreshes the snapshot while at least one subscriber is mounted.
- Closing the System Intelligence window removes only its subscription; the top-bar pulse keeps the feed alive.
- When the final subscriber is removed, the timer stops.
- Each accepted snapshot or request failure is broadcast to all active subscribers.

This avoids two independent polling loops while keeping the existing API and schema unchanged.

## Status presentation

| Host state | Pulse state | Display |
|---|---|---|
| `healthy` | `healthy` | ВСЁ В НОРМЕ |
| `degraded` | `degraded` | ЕСТЬ ПРЕДУПРЕЖДЕНИЯ |
| `critical` | `critical` | ТРЕБУЕТ ВНИМАНИЯ |
| `unknown`, omitted, or unavailable | `unknown` | НЕТ ОЦЕНКИ / НЕТ СИГНАЛА |

The score is shown only when the Host supplies an integer from 0 to 100. The secondary line summarizes the observed component attention count; it does not convert that count into a health score.

## Mora integration

- `desktop/index.html` provides the top-bar mount point and loads `system-pulse.css`.
- `desktop/app.js` mounts the indicator after the shell is ready.
- The pulse button uses Mora's existing `data-app` navigation route to open System Intelligence Center.
- Keyboard focus, an accessible name, reduced-motion behavior and a compact narrow-window presentation are provided.

## Verification

Run:

```sh
node --check desktop/moontreach-center.mjs
node --check desktop/app.js
node --test tests/moontreach-center.test.mjs
```

The tests cover the existing Host overview contract plus the pulse's healthy/degraded/unknown mapping and the rule that missing telemetry never appears healthy.
