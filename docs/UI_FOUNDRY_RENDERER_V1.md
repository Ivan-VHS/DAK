# DAK UI Foundry Renderer v1

**Status:** C11 geometry core and host-side Qt Quick scene studio implemented; Qt runtime build still requires a Qt-enabled host.  
**Integration:** desktop-native/ui-foundry/

## Purpose

UI Foundry is a reusable rendering foundation for detailed desktop, workstation, launcher and application surfaces. It separates geometry, materials and host integration so products can use multi-layer scenes without losing their individual palette or content hierarchy.

This v1 is a bounded native scene-rendering foundation, not an unlimited scene graph, a physically based 3D engine, a texture-baking pipeline or a kernel compositor.

## Architecture

\`\`\`text
Application shell / scene authoring
              |
       Qt Quick QML scene
 MaterialSurface / DepthCard
  FoldSurface / PrismButton
              |
    FoundryLayoutEngine (C++)
              |
    dak_ui_foundry_layout (C11)
              |
  logical + physical pixel rectangles
\`\`\`

The renderer is an optional native subdirectory. It does not replace the existing Qt Widgets application, embed HTML/WebView in Mora, or enter freestanding kernel targets. The framebuffer compositor remains a separate low-level presentation contract.

## C11 geometry core

Public API: desktop-native/ui-foundry/include/dak/ui_foundry_layout.h.

- Flat pre-order scene tree; node zero is root and each child references an earlier parent.
- Maximum 256 nodes and 32 columns per grid.
- Stack/overlay, row, column and grid flow.
- Preferred/intrinsic dimensions, minimum/maximum constraints, grow/shrink, spacing, padding, offsets and aspect ratio.
- Stretch/start/center/end alignment and start/center/end/space-between justification.
- Logical viewport dimensions, scale up to 8, safe-area insets and rounded physical-pixel output.
- Validation finishes before output is copied; invalid requests leave output untouched.
- Fixed-size local arrays avoid heap allocation in the geometry pass.
- Logical geometry is capped at 32768; aspect ratios are limited to 1:16 through 16:1.

The core computes geometry. It does not paint, allocate GPU resources, own buffers or grant access to surfaces.

## Native Qt Quick bridge

FoundryLayoutEngine converts QML map objects into the C11 contract and returns logical and physical rectangles. Invalid parent indexes, enum strings, non-finite values and oversized scenes produce a readable lastError.

## Reusable QML primitives

| Component | Responsibility |
|---|---|
| Theme.qml | DAK black/white/yellow visual tokens and geometry constants. |
| MaterialSurface.qml | Layered glass, ceramic, paper, metal and ink gradient surfaces. |
| DepthCard.qml | Reusable panel with layered shadow offsets and a material face. |
| FoldSurface.qml | Vector paper plane with a folded corner and crease geometry. |
| PrismButton.qml | Focusable keyboard-operable action with accessibility name and role. |
| ScenePill.qml | Compact state and specification label. |
| Main.qml | Native multi-panel scene studio with canvas, preview and inspector. |

Materials are vector/gradient and layered-surface effects. Their names do not imply physically accurate refraction or BRDF rendering.

## Build and test

Portable C11 core:

\`\`\`sh
cmake -S desktop-native/ui-foundry -B build/ui-foundry -DDAK_BUILD_UI_FOUNDRY_STUDIO=OFF
cmake --build build/ui-foundry --parallel
ctest --test-dir build/ui-foundry --output-on-failure
\`\`\`

When Qt 6.4+ Quick, QML, Quick Controls and Quick Shapes are available, the optional dak-ui-foundry-studio target is enabled by the native desktop build.

## Integration rules

1. Keep each product's palette and semantic colors in its own theme adapter.
2. Describe layouts as pre-order node maps and use C11 solver rectangles for placement.
3. Let QML own material appearance and interaction; do not calculate layout in animation callbacks.
4. Keep decorative effects optional and subordinate to focus, text and status.
5. Test target resolutions, DPI, safe-area profiles and accessibility modes against captured references.
6. Keep host rendering distinct from framebuffer, kernel surface ownership, IPC and GPU driver contracts.

## Limitations and next gates

- The optional Qt Quick executable and QML bundle must be compiled and smoke-tested on Qt 6.4+ Windows and Linux. A C-core pass does not prove the Qt frontend compiles or runs.
- A layout transaction is limited to 256 nodes; there is no virtualization for huge scenes.
- No realtime shader graph, SDF atlas baker, PBR material engine, texture cache, gesture recorder, haptic/audio compiler, screenshot-diff pipeline or scene exporter is included yet.
- The demo is a host-side visual workbench, not the running Mora desktop and not a kernel graphics session.
- Production adoption requires product-specific adapters, visual fixtures, accessibility review and measured CPU/GPU budgets.
