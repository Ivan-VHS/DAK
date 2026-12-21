# DAK Function Access Audit v1

**Scope:** Mora browser/PWA shell, native Qt desktop shell, native launch host, and ecosystem workbenches.  
**Purpose:** every declared capability must have a truthful, discoverable route or an explicit maturity state.

## Current entry points

| Area | Current route | Boundary |
|---|---|---|
| Built-in Mora applications | `ecosystem/mora/index.html` tiles → `appDefinitions` → `panelMarkup` / `extensionPanelMarkup` | Browser-local panels; many are demo or partial-local features |
| Ecosystem workbenches | Reaper, Pytyliki, OPlague, VentuSample, Kaskad K3 tiles | Native launch is allowlisted and user initiated; build/runtime may be required |
| Native host applications | `mora/apps.json` → `native_apps.cpp` action mapping | Only entries with a native action are launchable |
| Shell settings | Control / Sentinel / SetupUP panels | Browser preferences are not OS-enforced permissions or installer actions |
| Continuity dashboard | Continuity panel + authenticated loopback read-only service | Evidence viewing only; no device actuation |

The registry currently declares 31 built-in apps, five ecosystem workbenches and five native-host apps. The shell index also has a News tile. Registry presence, a browser panel, native backend availability and a launchable executable are four different states and must not be collapsed into one badge.

## Confirmed access gaps

1. **News route:** the former dead dock route is wired in this branch to the existing Newsroom page and local RSS/Atom service. The iframe relies on the explicitly documented loopback service at `127.0.0.1:8765`; when that service is absent, the Newsroom page must show its unavailable state rather than invented items.
2. **Catalog duplication:** visible tiles, `mora/apps.json`, native action mappings and the native launcher allowlist are maintained separately. Their availability can drift.
3. **Native readiness is not universal:** `mora_host.py` launches only the four configured ecosystem workbenches (Reaper, OPlague, VentuSample and Windows Pytyliki), and only when their entry points/builds exist. Kaskad K3 and other catalogue items need their actual native route and maturity checked.
4. **Historical applications:** `NativeApps::open()` explicitly reports when a historical catalogue entry has not been ported. Keep this behavior; do not replace it with a pretend working window.
5. **Demo panels:** Cockos, Kavun, Ka-bon, Gloverty, Po, Illidia and Unify have demonstration data/controls. Keep the DEMO label visible until their native/provider integration is real.
6. **Partial services:** Sentinel stores shell preferences but does not enforce process capabilities; Restore stores local shell recovery preferences but is not an OS image updater; Bridge performs bounded file inspection and is not a Windows compatibility runtime.

## Required access model

Each registry item must expose:
- stable ID, user-facing name, category and concise purpose;
- maturity: `implemented-local`, `implemented-native`, `partial`, `demo`, `needs-build`, `not-ported`, `planned` or `unsupported`;
- direct route: panel action, native action, or allowlisted launcher target;
- platform requirements and required permissions, if any;
- a reason and documentation/CLI route when it cannot launch.

The Mora catalogue must be generated from the registry rather than duplicated in hard-coded index lists. A tile must never silently do nothing. If the backend is missing, open a capability detail panel with the exact state, limitation and next available route.

## Acceptance

- Every visible app tile resolves to exactly one registered ID and a valid route or explicit unavailable-state panel.
- No duplicate app IDs, missing definitions or unlabelled demo data. The News dock route opens the existing Newsroom UI and preserves its local-service availability state.
- Native launches remain allowlisted, no-shell and user-confirmed.
- Browser panels never claim OS authority, sensor data or process state without a real native provider.
- Search, category filters, favorites and the command launcher include all launchable and non-launchable catalogue entries, preserving their maturity labels.
- Registry/index/native-launcher consistency is tested in CI.
