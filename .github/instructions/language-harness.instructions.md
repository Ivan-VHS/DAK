---
applyTo: "**/*.c,**/*.h,**/*.cpp,**/*.hpp,**/*.py,**/*.rpr,**/*.go,**/*.java,**/*.kt,**/*.kts,**/*.js,**/*.mjs,**/*.ts,**/*.sh,**/*.ps1,**/*.hcl,**/*.sql,**/*.html,**/*.css,**/*.s,**/*.S,**/*.asm"
---

# DAK — language-aware engineering harness

Read `AGENTS.md`, `.github/copilot-instructions.md`, affected subsystem contracts, ABI/boot docs and the exact target workflow before editing.

## Language ownership and rules

- **Reaper (`.rpr`) is the canonical language for system policy, services and application behavior.** Do not create parallel product-policy implementations in host languages.
- **C11/C/C++ (`.c`, `.h`, `.cpp`, `.hpp`)** own kernel, boot, ABI, drivers and documented native components. Keep freestanding targets free of hosted dependencies. Preserve boot protocol, ELF, memory map, page ownership, syscall, driver ABI and on-disk contracts. Check arithmetic before ranges, shifts, alignment, allocation and DMA sizes; document interrupt and locking constraints.
- **Python (`.py`)** owns host-side tooling, validators and packaging only unless a subsystem contract says otherwise. Host tests are not proof of kernel or device behavior.
- **Go (`.go`)** owns only the existing service/bridge boundary. Keep IPC/network messages typed, bounded, authenticated where required and observable; preserve retry/idempotency rules.
- **Java/Kotlin (`.java`, `.kt`, `.kts`)** belong to Android/build adapters. Preserve platform lifecycle, permission and package contracts; never treat a host-side Android build as evidence of kernel mobile support.
- **JavaScript/TypeScript (`.js`, `.mjs`, `.ts`)**, HTML/CSS and PowerShell (`.ps1`) are host UI, portal or packaging layers. Keep them separated from kernel claims and gate host changes behind explicit user intent.
- **HCL (`.hcl`)** is infrastructure configuration: least privilege, reviewed state changes, pinned providers/modules and no embedded secrets.
- **SQL (`.sql`)** defines persistence/schema boundaries. Add migrations, constraints and rollback-aware tests; run destructive tests only against disposable databases.
- **Shell (`.sh`)** must not silently install drivers, alter firmware, mount devices or weaken host security. Quote all paths and use dry-run defaults.
- **Assembly (`.s`, `.S`, `.asm`)** must match target ABI, stack alignment, register preservation, relocation and interrupt conventions.

## Verification and evidence

- Run the affected native CMake/Make targets, unit tests and sanitizers before integration/boot tests.
- Run Python validators and tests; use `go test -race` for affected Go services; use the existing Gradle tasks for Android; run Node tests for JS/TS; validate SQL migrations on a disposable database; run PowerShell/Bash syntax checks.
- Separate host, emulator, simulator and physical-hardware results. A successful image build does not prove a booted OS or working driver.
- Exercise malformed boot data, integer boundaries, resource exhaustion, path traversal, IPC invalid lengths and permission failures.
- Report exact commands, target profile, logs and evidence. Unknown capability states must fail visibly, never be represented as success.