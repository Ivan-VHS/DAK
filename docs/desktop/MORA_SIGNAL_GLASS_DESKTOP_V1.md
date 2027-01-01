# Mora Signal Glass Desktop v1

**Purpose:** production-oriented home surface for the existing native Mora desktop.  
**Runtime:** Qt 6 Widgets / C++20.  
**Entry point:** `BlacklineShellWindow` (the default `dak-desktop` launch).  
**Status:** working host-native implementation, not a kernel-owned graphical session.

## Visual direction

Signal Glass keeps Mora's canonical black / white / graphite / yellow identity. It does not add a parallel color theme or recolor application content.

- Deep near-black canvas with a restrained radial light field.
- Translucent graphite panels, dual-tone surface gradients and thin edge highlights.
- Soft native drop shadows to separate overlapping visual planes.
- Signal yellow reserved for active state, focus, status emphasis and primary actions.
- 44 px-class interaction targets, readable body copy and strong focus visibility.
- No remote images, WebView, HTML, CSS or JavaScript application runtime.

The glass effect is deliberately implemented with native Qt surfaces and native effects. It uses translucent material layers, highlights and shadows rather than an expensive backdrop blur that would soften text or increase host rendering cost.

## Home dashboard

The home screen is a scrollable native page with five task-oriented zones:

1. **Identity and commands** — clear welcome heading, full app catalogue and the `Ctrl+K` command palette.
2. **Command deck** — live local time/date and direct routes to the catalogue, Files and Control Center.
3. **Session boundary** — a visible host-native session state and an explicit “kernel-owned desktop not connected” notice.
4. **Pinned tools and Pulse** — quick launch cards are populated from the real app catalogue. Read-only host OS, architecture, logical CPU thread count and root-storage facts are sampled from Qt host APIs; absent kernel CPU/RAM, GPU, network or service providers are named as unavailable.
5. **Workspaces** — the first four stored contexts are one-click switches; “Manage” opens the full workspace editor.

Unavailable or specification-only applications remain disabled in the quick-launch grid. The dashboard never fabricates process, GPU, memory, kernel or service metrics.

## Existing shell integration retained

The implementation reuses the existing Mora subsystems rather than introducing a second desktop stack:

- `ApplicationCatalog`, `NativeApps` and `ApplicationLauncher`
- `MoraWorkspaceStore` and the built-in DAK / DEV / AUDIO / GAMES contexts
- command palette and eleven-page navigation
- notification model and live activity model
- Mora Pulse host snapshot and System Atlas manifest view
- native app/settings/control-center modules

The existing safe terminal remains an allowlisted read-only diagnostic surface. The Files page remains a safe metadata/workbench boundary. Workbench process launch still uses resolved paths and fixed argument lists, never arbitrary shell execution.

## Acceptance and verification

The default shell smoke contract requires:

- all eleven navigation pages and their controls;
- a valid app catalogue and System Atlas;
- home page, live clock, quick-launch panel, session-boundary panel, host snapshot panel and workspace panel.

Run the native desktop checks from the repository root:

```sh
cmake -S desktop-native -B build/desktop -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/desktop --parallel 2
QT_QPA_PLATFORM=offscreen ctest --test-dir build/desktop --output-on-failure
QT_QPA_PLATFORM=offscreen build/desktop/dak-desktop --smoke-test --root "$PWD"
```

A passing host smoke test verifies the Qt shell contract only. It does not prove that Duck's kernel can start this UI, route native input, create ring-3 processes, or provide DRM/KMS/GPU acceleration.
