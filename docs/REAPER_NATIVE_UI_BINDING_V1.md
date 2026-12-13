# DAK — Reaper Native UI Binding v1

**Binding schema:** `dak.reaper.native-ui.binding.v1`  
**Canonical semantic source:** the Reaper submodule at `ecosystem/Reaper`

DAK does not maintain a second component grammar. It imports the scene schema and the complete surface registry from Reaper and exposes small DAK-facing functions for scene lookup, source-route resolution, responsive layout and capability authorization.

## Responsibilities

- Reaper owns scene semantics, component vocabulary, layout policy, action descriptions and fail-closed authorization decisions.
- DAK owns native application sessions, native windows, platform input, system settings and the Qt/Wayland host.
- DABI64 remains the versioned native host boundary for system operations.

The bridge is deliberately explicit about its rendering status: a scene is not a rendered window. The current DAK Qt and Wayland hosts must consume the scene descriptor through a native renderer adapter before the migration can replace existing HTML deployment surfaces.

## Verification

The dedicated GitHub Actions workflow initializes the Reaper submodule, installs the Reaper package from that exact submodule revision, validates both bridge modules and executes the binding checks.

```sh
git submodule update --init --recursive ecosystem/Reaper
python -m pip install -e ecosystem/Reaper
python -m reaper --check dak/ui/reaper_scene_binding_v1.rpr
python -m reaper dak/ui/reaper_scene_binding_v1.checks.rpr
```
