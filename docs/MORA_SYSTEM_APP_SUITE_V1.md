# Mora System Application Suite v1

**Owner:** DAK / Mora  
**Surface:** browser-hosted desktop panels  
**Status:** browser-side implementation; native process launch and privileged services remain unavailable.

## Purpose

Adapt the ten supplied Mora v3 screens to the existing DAK desktop shell. The suite is an additive adapter over the existing `mora/apps.json` catalogue; it does not create a second identity for Kavun or Settings. The native Qt launcher reads the extension, merges new entries and retargets the two canonical records to their browser presentation adapters. `desktop/system-apps.json` contains the ten-screen presentation extension, while `canonical_id` points to the existing Mora identity where one already exists.

The visual treatment follows DAK's Imperial Noir / White / Gold palette (`#FFD700`), responsive geometry tokens and Industrial Glass interaction contract. Opaque fallbacks, readable text, visible focus, 44px controls and reduced motion take priority over blur or motion.

## Screens

| Reference | DAK implementation | Behavior and boundary |
|---|---|---|
| Store | DAK Store | Reads local Mora manifests and stores a request queue. It does not install packages or claim a package provider. |
| Terminal | Reaper Terminal | Only `help`, `status`, `apps`, `open <app-id>` and `clear`; not a shell. |
| Workspaces | Mora Workspaces | Creates, switches and deletes local workspace labels using browser storage. |
| Control | Control Center | Shows browser network/storage state; no kernel or device authority. |
| Expedition | Expedition | Browser file/folder picker and metadata listing; source files are not changed. |
| Monitor | Mora Monitor | Browser-exposed signals only; absent metrics are unavailable. |
| Gallery | Kavun | Local image preview; source files are not uploaded. |
| Visual Studio | VHS Visual Studio | Local image/video contact sheet with muted video preview. Audio stays in VentuSample. |
| Cloud | DAK Cloud | Bounded JSON export/import of local preferences, workspace labels and app requests; no remote sync. |
| Settings | Mora Settings adapter | Persists scale, high contrast and reduced-motion preferences locally. |

## Runtime boundaries

- Panels run inside the existing `desktop/` host shell; they are not kernel processes or a completed native desktop session.
- Native process launch remains `not-implemented`.
- The terminal never invokes cmd, PowerShell, Bash, a process API or a Reaper evaluator.
- File selection is user-initiated and read-only. Source files are never rewritten.
- Store requests are local intents only. Package verification, installation and rollback need a separate tested package-manager service.
- Cloud snapshot import validates the schema and bounds before changing browser-local storage.
- Monitor values are limited to browser-disclosed values such as logical CPU count, coarse device memory, connection metadata, display geometry, online state and uptime.

## Run

From the repository root, serve with Python 3: `python -m http.server 4173 --bind 127.0.0.1` and open `http://127.0.0.1:4173/desktop/`.

Node.js 18+ runs `node --test tests/mora-system-app-suite.test.mjs`. C11 route admission is covered by CMake test `dak-mora-app-catalog`.

## NEXT-10

See `engineering/next10/mora-system-app-suite-v1.md` for the evidence-backed execution horizon.
