# Native UI migration — DAK

**Branch:** `native-ui/migration-20261228`  
**Inventory:** 35 HTML, 53 CSS, 156 JavaScript files.

## HTML entry points

```text
PROJECT_ATLAS.html
apps/potreby/preview/index.html
control-center/index.html
design-system/type-foundry/preview.html
desktop/affect-studio/index.html
desktop/demo/index.html
desktop/index.html
desktop/mora-spatial/index.html
desktop/newsroom/index.html
desktop/pomni/index.html
docs/screenshot-atlas/index.html
ecosystem/desktop-demo/index.html
ecosystem/desktop-demo/mora-home.html
ecosystem/mora/aether-win03.html
ecosystem/mora/index.html
ecosystem/portal/site/index.html
index.html
mini-apps/index.html
mobile-dak/blackline.html
mobile-dak/downloads.html
mobile-dak/index.html
mora/apps/kontexa/kontexa/web/index.html
mora/hardware/index.html
mora/index.html
portal/index.html
projects/duck-everyday/index.html
projects/oplague/docs/resource-allocation-500-uah.html
projects/pytyliki/docs/resource-allocation-500-uah.html
projects/reaper/docs/resource-allocation-500-uah.html
projects/ventusample/docs/resource-allocation-500-uah.html
projects/vertical-wardrobe/index.html
prototype/mora-home.html
site/index.html
tools/mora-art/index.html
tools/ui-foundry/index.html
```

## Native destination

- **C++20 + Qt 6:** `desktop-native/` is the primary native desktop implementation. Extend its existing application services, catalog, launcher, preferences and device-policy boundaries.
- **Duck / Mora:** the OS desktop is named **Duck**; Mora is its desktop-shell experience. Preserve this naming and keep shell state, app lifecycle, windowing, permissions and persistence in native services.
- **Mobile:** use the existing native Android/C++ bridge and platform-specific mobile modules; do not substitute a desktop WebView.
- **Federation:** DAK contains tracked copies of eight source repositories under `source-portfolio/`. Source-of-truth changes must be made in the owning repositories and then synchronized with the federation tool; do not hand-edit mirrored copies.

## Acceptance criteria

Native desktop builds must pass CMake/Qt tests, keep hardware and capability operations behind existing policy interfaces, and persist state atomically. HTML mockups and screenshot atlases are not production runtime dependencies. Retire each page only after a named native view or a Markdown/vector documentation replacement is verified.

**Status:** native Qt desktop target verified; this repository has the largest migration surface and requires staged screen-by-screen parity work.
