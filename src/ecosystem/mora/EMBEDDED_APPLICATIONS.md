# Mora embedded application surfaces

Mora is the in-repository application shell for these HTML experiences. They are opened as managed Mora application windows and remain inside the workspace; users do not need to navigate to separate browser tabs.

## Application routing

| Mora application | Embedded page | Role |
|---|---|---|
| Ka-bon | `projects/pytyliki/docs/resource-allocation-500-uah.html` | Interactive budget allocation simulator |
| Вечерний курьер | `desktop/newsroom/index.html` | RSS/Atom newsroom surface |
| Hardware Suite | `mora/hardware/index.html` | Hardware performance and diagnostics UI |
| DAK Mobile | `mobile-dak/index.html` | Touch-first companion shell |
| HTML Library | Multiple local pages | Workspace, desktop preview, newsroom, concepts, portals, hardware, mobile companion, budget planner and System Control Center |

## Page library sources

The HTML Library uses a fixed allow-list of repository-relative paths:

- `index.html` — Mora workspace overview.
- `desktop/index.html` — DAK Desktop preview.
- `desktop/newsroom/index.html` — newsroom.
- `ecosystem/desktop-demo/index.html` and `ecosystem/desktop-demo/mora-home.html` — desktop concepts.
- `ecosystem/portal/site/index.html` and `portal/index.html` — ecosystem portals.
- `mobile-dak/index.html` and `mobile-dak/blackline.html` — mobile companion and Anthem surface.
- `mora/hardware/index.html` — hardware performance suite.
- `projects/pytyliki/docs/resource-allocation-500-uah.html` — canonical copy of the shared budget simulator.
- `control-center/index.html` — system component catalogue.

The DAK Mora page (`ecosystem/mora/index.html`) is the host and is not embedded into itself. The repeated budget simulator copies in project subfolders are not separately exposed; the Ka-bon route uses one canonical copy.

## Runtime and trust boundary

- Paths come only from the in-code allow-list. The selector cannot load an arbitrary URL.
- Pages run in an iframe sandbox with scripts and forms enabled for their existing interactions.
- External popups may open when a page explicitly provides an external link.
- The shell does not claim that a preview card is native hardware telemetry or that a page's prototype actions operate privileged host services.
- Existing source HTML files are kept in their original locations; this change embeds them into application windows rather than deleting or rewriting the source documents.

## Verification

The routing table is checked against the repository's current file layout. Runtime behavior still depends on opening the Mora shell in a browser/WebView-capable host. The native Duck OS target remains a separate native implementation surface.
