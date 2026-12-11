# DAK OS component inventory v1

The inventory is derived from the user-supplied Library list on 2026-12-11. It contains **1,853 top-level source entries**, assigned stable IDs `OS-0001` through `OS-1853`. The item order and repeated labels are preserved. Commas nested in parentheses, square brackets or backtick literals are not treated as top-level separators.

## Why this is not a kernel checklist

The list combines multiple layers of a complete operating system. DAK must not implement every item in ring 0. Core kernel mechanisms are few and privileged; filesystems, networking, devices and audio use isolated system services; the desktop, applications and controls are user-space components.

The companion registry records, for each item, its source index and name, a broad domain, the owner layer and the kernel boundary. These classifications are architecture-routing metadata, not implementation status. Every item remains catalogued until a separately tested native provider or user-space application is delivered.

## Owner layers

- `kernel`: privileged mechanisms only.
- `system-service`: capability-mediated OS providers.
- `desktop-session`: shell, windows and interactive session.
- `desktop-service`: settings and other unprivileged system UX.
- `application`: end-user applications and utilities.
- `userland-tool`: command-line and administration clients.
- `ui_toolkit`: reusable UI controls.
- `compatibility`: optional compatibility conventions/adapters.

The canonical repository artifact is `contracts/os/os_component_inventory.v1.csv.gz`; use `python tools/export_os_component_inventory.py --output os_component_inventory.v1.csv` to obtain the plain UTF-8 CSV. The Reaper policy module validates this separation and refuses to treat UI/application components as kernel effects.
