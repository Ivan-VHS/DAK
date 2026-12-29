# NEXT-10 — OPlague responsive native inspection shell

**Task:** Bring the real Slint desktop surface closer to the OPlague concept while preserving the read-only inspection boundary and the separate reviewed driver-store path.  
**Primary workstream:** Domain & Integration Engineering  
**Branch:** `feat/oplague-responsive-inspection-shell`

| # | Stage / outcome | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect Slint application entry, UI ownership, inventory binding and safety policy. | Confirmed the Rust desktop uses `apps/desktop/ui/app.slint`; `main.rs` binds inventory and status callbacks. | Python workbench and Rust Slint shell are separate products. | High | Verified |
| 2 | Define responsive breakpoint and navigation hierarchy. | Duplicated top command row is omitted at compact widths; all workspace destinations remain in the side rail. | Keep a bounded minimum window width for readable text. | High | In progress |
| 3 | Extract repeated hardware summary tiles into one Slint component. | Same label/value sources at both layout sizes; no fabricated values. | Preserve capability maturity wording. | High | Ready |
| 4 | Implement compact single-column metrics and adaptive sidebar/workspace spacing. | Metrics remain readable below the desktop breakpoint without squeezing three columns. | Verify exact fit on real Windows/Linux hosts. | High | Ready |
| 5 | Make the primary work surface vertically scrollable. | Short window can reach inventory actions, safety copy and footer. | Slint ScrollView runtime behavior needs native build evidence. | Medium | Ready |
| 6 | Correct product identity and Time DAK terminology. | Window title/footer identify OPlague correctly; Time DAK string is consistent. | Do not alter persistent identifiers or APIs. | High | Ready |
| 7 | Build Slint desktop and run workspace checks. | CI runs fmt, tests, Clippy and `cargo build -p oplague-desktop`. | Local native toolchain/GUI dependencies not attached to this session. | High | Pending |
| 8 | Qualify live window at 100%, 150%, 200% scaling and short height. | Actual-window screenshots show no clipped navigation, cards or safety notice. | Requires visible desktop runner. | Medium | Predicted |
| 9 | Verify read-only status and inventory callbacks remain truthful. | Only device discovery and local snapshot export are connected in this Slint surface. | Rust UI remains a subset of Python workbench capabilities. | High | Predicted |
| 10 | Capture built runtime screenshot and add it to product UI atlas. | Screenshot tied to build and commit evidence, not a static source preview. | No capture until a real Slint window is built. | Medium | Predicted |

## Known / Inferred / Unknown

- **Known:** Rust desktop is a Slint inventory front end. It calls `oplague_hardware::discover()` and exposes scan/export actions.
- **Known:** Top command row duplicates most of the permanent workspace navigation rail.
- **Known:** Inventory discovery is non-mutating; the independent Python workbench contains a separately reviewed driver-store path.
- **Inferred:** 1180 logical pixels is a practical breakpoint for the nine-item command row.
- **Unknown:** Exact live layout at target display scaling until a built native window is captured.

## Boundary

This is a presentation-only change to the Rust/Slint shell. It does not install, remove, enable, disable, load or unload drivers; it does not flash firmware or alter host configuration; it does not add package or device capabilities.
