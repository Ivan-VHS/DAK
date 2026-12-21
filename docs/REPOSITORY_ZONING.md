# DAK Repository Zoning and Migration Boundaries

## Critical kernel path

The directly bootable path is deliberately small:

- `boot/`: pinned Limine image construction and bounded QEMU runner.
- `kernel/`: freestanding x86-64 entry, architecture code and linker layout.
- `foundation/` and `kernel/core/`: Boot Info, physical-frame allocation, descriptors and invariants.
- `third_party/limine-protocol/`: protocol header with upstream notice, pinned by `boot/limine-toolchain.lock`.

The Limine protocol is already pinned by an exact upstream revision recorded in the lock file and a vendored header. Adding another submodule for the same input would duplicate the source of truth.

## Host and reference layers

| Existing path | Ownership | Migration decision |
|---|---|---|
| `mora/native/`, `mora/apps.json`, `mora/theme.json` | Optional Qt host desktop and its data | Keep outside the kernel build. CMake consumes these exact paths; move only with all UI tests, path definitions and release packaging updated together. |
| `desktop/demo/` | Browser-only visual reference | Never treat as a kernel compositor. Move with its repository-layout registry and any documentation references in one change. |
| `duckos/**/*.rpr`, `applications/*.rpr` | Reaper policy specifications | Keep source files authoritative in place until import resolution, CI and schema references can be migrated atomically into `policy/specs/`. |
| Root `*.rpr` suites | Reaper integration fixtures | Keep their current locations until Reaper import-root semantics and all callers are verified; `policy/POLICY_STATUS.md` is the status entry point meanwhile. |
| `package.json`, `tests/*.mjs` | Node-based host/integration tests | Keep at root because the current CI invokes `npm test` from the repository root. They are not kernel dependencies. |
| `pyproject.toml`, `duckos/` Python modules | Existing compatibility and host inspection tooling | Keep isolated from the freestanding target; remove only after the Reaper/Pytyliki replacement passes parity. |
| `examples/`, `catalogs/`, `schemas/`, `evidence/` | Fixtures, data contracts and traceability | Preserve as distinct data/verification zones; do not move catalogs into prose documentation. |

## Federation and portal boundary

`portal/`, `supabase/`, `vercel.json` and neural-system profile JSON files are ecosystem/portal integration assets, not kernel sources. The proposed `Ivan-VHS/DAK-Ecosystem` repository was not present when this migration was prepared. These files are therefore retained; deleting them or changing remote ownership would risk losing deployment configuration and provenance.

When the destination repository exists, extraction must be a separate migration with an inventory, license/provenance transfer, updated federation graph, CI handover and a verified rollback point.

## Naming and compatibility

CMake now exposes DAK-native target names and keeps deprecated DuckOS target/option aliases for existing scripts. Source-level function renames must follow the Infernal naming record: inspect the real symbol, callers and tests, select a semantic name, and preserve compatibility where the symbol is public. Do not run blind global search/replace for illustrative names that do not match the current code.

## License decision

The repository has no root project license. Third-party notices remain preserved. A project-wide license and source-header policy require an explicit rights-holder decision; see [LICENSE_DECISION_REQUIRED.md](LICENSE_DECISION_REQUIRED.md).
