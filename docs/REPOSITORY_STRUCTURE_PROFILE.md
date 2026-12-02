# Repository Structure Profile — DAK

**Normative reference:** [Ivan-VHS Repository Structure Standard](REPOSITORY_STRUCTURE_STANDARD.md).  
**Machine-readable map:** [`repository-layout.v1.json`](../.architecture/repository-layout.v1.json).  
**Repository identity:** `Ivan-VHS/DAK`; product/system identity: DAK.

This profile maps the shared logical architecture to the paths that exist in this repository. It is not a list of future directories and does not claim that every planned subsystem has shipped.

## Canonical physical layout

| Concern | Canonical location | Responsibility and maturity |
|---|---|---|
| Project identity | `README*.md`, `CONTRIBUTING.md`, `SECURITY.md`, `DEPENDENCIES.md` | Product boundary, engineering rules, private disclosure and reproducible inputs |
| GitHub governance | `.github/CODEOWNERS`, `.github/PULL_REQUEST_TEMPLATE.md`, `.github/ISSUE_TEMPLATE/`, `.github/workflows/` | Review ownership, structured intake, CI and release workflows |
| Architecture and status | `docs/README.md`, `docs/ARCHITECTURE.md`, `docs/FOUNDATION_ARCHITECTURE.md`, `docs/IMPLEMENTATION_STATUS.md`, `docs/IMPLEMENTATION_ROADMAP.md` | Layer ownership, maturity evidence, constraints and sequencing |
| Reaper-native OS policy | `policy/`, `duckos/**/*.rpr`, `applications/*.rpr`, root Reaper suites | Policy maturity index plus authoritative domain specifications and reference contract tests |
| Native kernel boundary | `kernel/boot/`, `kernel/arch/x86_64/`, `kernel/linker.ld` | Freestanding x86_64 entry, GDT/IDT/exception setup and ELF layout; experimental Stage 1 |
| Native foundation | `foundation/`, `kernel/core/` | Boot Info v1, early frame allocator, descriptor helpers and freestanding invariants |
| Host desktop and user-facing prototypes | `mora/native/`, `mora/apps.json`, `mora/theme.json`, `desktop/demo/` | Qt host-native shell, local application catalogue and browser reference |
| Peer repositories | `projects/`, `.gitmodules`, `federation/` | Exact independent Git submodules, license/provenance records and interface graph |
| Build and release | `CMakeLists.txt`, `CMakePresets.json`, `boot/`, `tools/`, `package.json` | DAK Stage 1 presets, host contracts, pinned Limine image build, QEMU checks, federation and packaging |
| Software taxonomy | `.architecture/software-taxonomy.v1.json`, `schemas/software-taxonomy.v1.schema.json`, `duckos/system/software_taxonomy.rpr` | Versioned 32-type ownership/maturity registry, schema and Reaper reference classifier | Classification and policy conformance only; no new kernel capability is implied |
| Verification and contracts | `tests/`, `schemas/`, `.architecture/`, `engineering-evolution.v1.json` | C/Node/Reaper fixtures, JSON schemas and maturity/capability registries |
| Third-party boot input | `third_party/limine-protocol/` | Pinned Limine protocol declaration with its upstream notice |

## Runtime and language boundaries

- Reaper `.rpr` sources under `duckos/` are the canonical policy and system-contract lane.
- Freestanding C11 and x86_64 assembly are restricted to the current firmware/CPU/linker boundary. They do not represent a second general-purpose application runtime.
- Node, CMake, shell and other host tools are build/verification infrastructure; they do not become DuckOS kernel services.
- Mora's Qt windows belong to the host OS. The browser preview is illustrative. Neither is a kernel-owned compositor or a DuckOS user session.
- `projects/*` are independently versioned submodules. A checked-out peer tool is not automatically executable by the kernel and is not a driver module.

## Deliberate non-directories

The repository does not currently need duplicate `src/`, `include/`, `lib/`, `src/arch/`, `src/drivers/` or POSIX `libc/` trees. Their logical concerns are mapped to the canonical paths above or remain planned until an implementation and owner exist. Do not create empty folders to satisfy a generic taxonomy.

## Planned capabilities

The page map in [`REPOSITORY_LAYOUT_AND_GOVERNANCE_V1.md`](REPOSITORY_LAYOUT_AND_GOVERNANCE_V1.md) and the machine registry list planned virtual memory, process/syscall runtime, scheduler execution, VFS/storage, driver runtime, networking and user session separately from current physical paths. Their acceptance evidence is part of the registry.

## Policy status

The current contract/enforcement ledger lives in [`policy/POLICY_STATUS.md`](../policy/POLICY_STATUS.md). The root `policy/` directory is the stable index; domain contracts remain in their existing locations until import resolution, callers and CI paths can be migrated together.

## Known repository-level gaps

- No root `LICENSE` file currently exists. Third-party licenses remain preserved; the DAK project license requires a rights-holder decision before external redistribution. See [`LICENSE_DECISION_REQUIRED.md`](LICENSE_DECISION_REQUIRED.md).
- Branch protection, required approvals, signed-commit enforcement and required status checks are remote GitHub settings. The tracked `CODEOWNERS` file alone does not prove those settings are active; see [GitHub governance](GITHUB_GOVERNANCE.md).

## Change rule

A path move or ownership change must update Reaper module/source references, CMake targets, boot/image assembly, federation records, schemas, test registration, CI filters, localized documentation and downstream integration references in the same reviewed change. The repository-layout validator must pass on the resulting tree.
