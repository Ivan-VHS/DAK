# Mora desktop · OPlague Imperial Blue & Glass

OPlague uses a product-local five-color identity. This theme applies to OPlague's native Workbench and its Mora registration only; it does not change the shared IVHS Triad 22 or any other product. The Workbench is not globally read-only: inspection stays non-mutating, while local evidence/report writes and typed lifecycle change plans are supported. The Workbench is not globally read-only: inspection stays non-mutating, while local evidence/report writes and typed lifecycle change plans are supported.

## Semantic palette

| Token | Value | Role |
|---|---|---|
| Imperial Blue | #0A2463 | Workspace canvas and shell |
| Strawberry Red | #FB3640 | Fault/error glyph or boundary only; never a text-bearing fill |
| Destructive action surface | #605F5E | Keeps Alabaster action text readable; Strawberry Red remains a separate marker |
| Charcoal | #605F5E | Navigation, cards, editors and opaque fallback surface |
| Cerulean | #247BA0 | Restrained graphic signal on Imperial Blue; not small text on Charcoal |
| Alabaster Grey | #E2E2E2 | All normal text, primary action surface, readable borders and focus |

Text contrast is approximately 11.2:1 for Alabaster on Imperial Blue and 4.9:1 on Charcoal. Strawberry Red on Charcoal is approximately 1.7:1, and Cerulean on Charcoal approximately 1.3:1. Red and Cerulean must not be used for small text on Charcoal. Alabaster text on red is also below AA, so do not create red-filled buttons.

## Composition and material

- Keep the workspace canvas solid Imperial Blue.
- Use Charcoal for stable navigation, cards and panels.
- Enable blur only for the shell/header and ephemeral overlays where the host can render it efficiently.
- Keep inventory tables, hashes, diagnostic logs, package metadata and evidence panes fully opaque.
- Unsupported hosts use a solid Charcoal panel; glass is progressive enhancement, never a dependency.
- Preserve the 8px grid, 44px target baseline, 12px card and 6px control radii.

## Interaction and motion

Primary actions use Alabaster fill and Imperial Blue text. Secondary actions use Charcoal with Alabaster text. Focus is a 2px Alabaster outline. Strawberry Red and Cerulean remain non-text signals and never replace the explicit status label.

Reuse the existing bounded motion preferences. Reduce Motion removes spatial movement; Eco mode suppresses optional visual work. Do not animate inspection data, hashes, evidence order or hardware state.

## Product boundary

This theme changes appearance only. Device inventory and package inspection remain non-mutating; local evidence/report writes and typed lifecycle plans are separate application workflows. Driver/device mutation remains unavailable until a qualified host broker, approvals, recovery and post-change verification are implemented. Package contents are not executed.
