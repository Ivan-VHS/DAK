# Mora desktop integration — OPlague

OPlague joins the Mora workspace as the device-inventory, driver-package inspection and controlled lifecycle-planning workbench. Mora supplies the common desktop catalogue and launch contract; OPlague owns its five-color product theme and inspection surfaces.

## Workspace contract

- Manifest: mora-app.json, version 1.
- Launch entry point: oplague_app.py.
- Window model: a separate native Tk window.
- Theme hand-off: legacy \`MORA_THEME_MODE=dark\` or \`light\` values are accepted as compatibility aliases; the Workbench normalizes them to its fixed OPlague palette.
- The application remains local; no remote device-management service is introduced.

## Shared appearance

The palette is the same in all legacy appearance modes. The saved \`dak\` key is retained for compatibility, not because the old black/yellow palette remains active.

| Role | Value |
|---|---|
| Workspace / shell | #0A2463 — Imperial Blue |
| Panels / editor | #605F5E — Charcoal |
| Primary / supporting text | #E2E2E2 — Alabaster Grey |
| Status / fault marker | #FB3640 — Strawberry Red, non-text only |
| Graphic edge signal | #247BA0 — Cerulean, non-text only |

Glass is limited to shell chrome and transient surfaces. Dense inventory and evidence views remain opaque. Unsupported hosts use Charcoal without blur. Focus uses a visible Alabaster outline.

## Safety and product boundaries

Mora does not elevate OPlague, grant new privileges or request driver installation. Device inventory stays read-only; INF and ZIP parsing remains bounded; package contents are not extracted or executed. Exact hardware-ID matches remain candidate evidence, not a compatibility or safety verdict.

Live Plug and Play collection remains Windows-only. Saved-file inspection and report viewing retain the platforms supported by the application itself.

## Verification

    python -m compileall -q oplague_app.py oplage_app.py tests
    python -m unittest discover -s tests -v

The integration does not replace UI_UX_SYSTEM.md, UI_MOTION.md or the controlled lifecycle contract.
