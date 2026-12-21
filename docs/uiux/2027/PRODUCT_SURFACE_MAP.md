# Mora 2027 product-surface integration map

This change modernizes the existing DAK Mora host-side desktop shell and its already catalogued Unify application. It does not create a new product or claim that the DAK kernel provides a native desktop session.

## Reuse of the 12 visual concepts

| Image concept | Existing product surface | Adaptation boundary |
|---|---|---|
| Plain Fight / Blocker / Line Fighters | Potreby in DAK | The game remains owned by DAK. Preserve its canonical Ivan/Mora roster and active game-catalogue/review work. The three image tiles are visual directions, not three new games. |
| Orbital Desk / Mission Planner / Space Ops | Pytyliki, Kaskad and OPlague workbenches | Reuse the image's orbital information hierarchy, route visualization and instrument-panel density for existing measurement, mathematics and device-evidence views. Do not introduce fictional space telemetry or space missions. |
| Unify / Bridge / Hub+ | DAK Unify, Ynifed and SAM | Unify owns user-space preferences and service discovery; Ynifed owns federation/decision records; SAM owns GitHub merge policy and the merge queue. Keep those responsibilities separate. |
| Human × AI | Reaper Studio and Ynifed Workbench | Add assistive workflow surfaces only behind explicit, inspectable provider/decision contracts. No invented live AI connection. |
| Physical Internet | DAK user-space services and OPlague device inventory | Present only supported local/network/device evidence. Do not imply that drones, IoT fleets or external hardware have been connected. |
| Low-Tech High-Impact | MEMENTO and offline-capable workbenches | Favor local-first operation, portable data, recovery, bounded resource use and clear offline states. |

## Implemented in this change

- Mora app-window controls: drag, maximize/restore and minimize-to-task-strip.
- A restore path for minimized application windows.
- A functional local Unify workspace with project catalogue, pinning, four shell preference profiles, activity log and bounded JSON export/import.
- Preference profiles update the existing dak.desktop.shell-ux.v1 values and the current Mora shell presentation.
- The Unify catalogue points only to the ten current Ivan-VHS repositories.

## Explicitly not claimed

- Browser preview is not the native Duck compositor/window manager.
- Unify's catalogue is not a live cross-repository API connection or remote event bus.
- A pinned repository is not a running process or installed application.
- No host device toggles, kernel services, network connections or hardware telemetry are activated by this browser UI.
- The space-related image language is a design reference for actual analytical apps, not a new space product.
