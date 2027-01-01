# NEXT-10 — Mora Native Shell / OPlague

**Task:** Extend the native Slint desktop into a three-zone read-only hardware inspection workbench.

## Known / Inferred / Unknown

- **Known:** The active Cargo workspace member is `apps/desktop`; its build script compiles `apps/desktop/ui/app.slint`.
- **Known:** The Rust host reads inventory through `oplague_hardware::discover()` and exports a local snapshot.
- **Known:** Device, driver and firmware operations must remain read-only / unavailable.
- **Known:** The Slint interface previously declared fewer properties and callbacks than the Rust host used; this blocked a coherent native interface contract.
- **Inferred:** A fixed-width right inspector is appropriate for the 1440 px native window while the center area remains flexible.
- **Unknown:** Exact UI scaling at uncommon OS text scale factors until captured on native hosts.

## Rolling NEXT-10

| # | Outcome / gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|
| 1 | Verify Cargo workspace member, build.rs, Slint UI and Rust host | Edit only the active apps/desktop UI | High | Verified |
| 2 | Reconcile Slint properties/callbacks with the Rust host | Keep property spelling consistent with generated Rust setters | High | Verified |
| 3 | Retain navigation and central page content | No changes to inventory provider ownership | High | Verified |
| 4 | Add right inspector with device, PCI, USB, status and warning values | Bind only to actual snapshot fields | High | Verified |
| 5 | Wire scan/export actions to existing Rust callbacks | Do not add system write operations | High | Verified |
| 6 | Add a full-width bottom status rail | Keep read-only state explicit | High | In progress |
| 7 | Add Slint/Rust interface regression tests | Compile-time host integration remains primary verification | High | Ready |
| 8 | Run cargo fmt, clippy and workspace tests | Native system discovery may remain platform-dependent | Medium | Ready |
| 9 | Review policy text and local snapshot behavior | Do not expose driver installation or privileged actions | High | Ready |
| 10 | Review diff and open PR | Merge only after CI and review | High | Ready |

## Implementation evidence

The new inspector is populated exclusively by the existing inventory snapshot setters. The UI exposes scan/export callbacks already implemented by the Rust host; no driver, firmware or device mutation path was added.
