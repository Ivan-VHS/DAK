# Mora calm desktop 2026

**Product:** DAK  
**Shell:** Mora  
**Native host:** `desktop-native` (Qt 6 Widgets)  
**Status:** implementation branch; host-native integration is not the kernel-owned compositor.

## Product behavior

Mora keeps the DAK black, white and restrained yellow visual identity. The calm-screen layout places the application catalogue in the central work area, keeps the top status strip and search discoverable, and moves workspace-specific context into a secondary rail. It uses solid graphite surfaces and a thin gold focus/selection cue; transparency is progressive enhancement, not a readability dependency.

The native host supports four local workspace views:

| Workspace | Catalogue filter |
|---|---|
| Home | All registered applications |
| Studio | Productivity, multimedia, developer tools, Reaper, Pytyliki, OPlague and VentuSample entries |
| Play | Games, Illidia and game-related registered entries |
| System | System, Tools, Utilities, security, hardware and driver entries |

Filtering reuses the single `ApplicationCatalog`; it does not create a second registry, grant capabilities or alter process permissions. Search and category filters continue to apply inside the selected workspace.

## Responsive composition

The C11 resolver in `foundation/mora_layout_contract.c` provides a bounded, deterministic profile:

| Logical width | Profile | Columns | Navigation | Context rail | Dock |
|---|---|---:|---|---|---|
| 320–719 px | Compact | 1 | Drawer | Hidden | Horizontal scroll |
| 720–1279 px | Medium | 2 | Rail | Hidden | Compact |
| 1280–1919 px | Wide | 3 | Rail | Visible when height ≥600 px | Full |
| 1920–16384 px | Ultrawide | 4 | Full | Visible when height ≥600 px | Full |

The centered content width is capped at 1480 px. Minimum safe margins are 16, 24, 32 and 40 logical pixels by profile. Display scale is validated from 0.75× to 4×; accessibility enlargement is bounded from 75% to 300% and reduces catalogue density at larger scales. Short landscape screens compact the dock and suppress the context rail. The native Dock scrolls horizontally rather than compressing its 44 px controls. The C contract covers 320–16384 px widths, while the current Qt desktop window intentionally retains a 720×520 px minimum; the compact profile is available to smaller host surfaces but is not reachable by resizing this specific window below its minimum.

The profile is a presentation decision only. It does not infer unsupported display capabilities, hardware health or GPU acceleration.

## Focus and keyboard behavior

- `Alt+1` — Home
- `Alt+2` — Studio
- `Alt+3` — Play
- `Alt+4` — System
- `Ctrl+Shift+F` — toggle Focus Mode
- `Escape` — leave Focus Mode
- `Ctrl+K`, `Ctrl+Space` or `Meta+K` — focus application search
- `F11` — toggle full screen
- `Ctrl+Q` — quit the host

Focus Mode hides the editorial heading, subtitle, workspace switcher and context rail while retaining the top status strip, search, application catalogue and an explicit exit control. The user's current workspace and search remain intact.

## Architecture and safety boundaries

- `foundation/mora_layout_contract.c` is the tested C11 native mechanism.
- `policy/specs/ui/mora_calm_desktop_v1.rpr` is the DAK-owned Reaper policy equivalent. Its decisions remain policy-only; the host owns rendering and actions.
- `desktop-native` consumes the native layout result and existing application catalog.
- App launches continue through the existing fixed-target `ApplicationLauncher`; no manifest-provided command string or arbitrary shell command was introduced.
- Existing Continuum publication remains limited to measured display/input data. Processor fields remain UNKNOWN without a real provider.
- The browser Mora surface remains a reference/compatibility preview and is not treated as a native compositor.

The current workspaces filter the application catalogue within one Qt host window. They are not yet independent persisted virtual desktops with per-workspace top-level windows. Kernel-owned window placement, focus enforcement, input routing, display ownership, process isolation, crash recovery and the compositor's graphical shell remain separate native/kernel milestones.

## Verification

Build the native desktop with testing enabled:

```sh
cmake -S desktop-native -B build/mora-desktop -DBUILD_TESTING=ON
cmake --build build/mora-desktop --target dak-mora-layout-contract-tests duckos-desktop
ctest --test-dir build/mora-desktop --output-on-failure -R 'mora-calm-layout-contract|native-desktop-smoke|native-desktop-catalog'
```

Run Reaper conformance for `tests/reaper/mora_calm_desktop_v1.rpr` using the repository's configured Reaper test runner.

The C unit test covers null outputs, invalid bounds and scale, compact/medium/wide/ultrawide profiles, high accessibility scaling and short landscape layouts. A successful build or test on a host does not prove the kernel compositor or physical GPU path.
