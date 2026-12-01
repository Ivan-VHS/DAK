# DAK Reaper + Pytyliki source inventory

**Migration workstream:** `RPR-PYT-MIGRATION-2026` · **Slice:** `MIG-04`  
**Status:** source inventory and target ownership; no full DAK port is claimed.

## Target architecture

Reaper is the canonical source for DAK's declarative OS semantics and user-space behavior: kernel/service policy contracts, process and capability admission, filesystem/network policy, desktop/window/session logic, app manifests, Jora workflows, BAV decisions, system configuration and deterministic contract tests.

Pytyliki is the canonical source for native execution and hardware-facing behavior: boot/memory primitives, page tables, process/scheduler/interrupt implementation, syscall and IPC mechanism, compositor/input/audio backends, storage/network/device primitives, and native ABI enforcement.

Reaper policy must never bypass the Pytyliki/DAK native capability boundary. Pytyliki implements the authorized mechanism; Reaper describes the typed request and admission decision.

## Baseline tree

The 2026-11-29 recursive `main` tree contains 407 entries, including 79 `.rpr`, 53 `.py`, 11 `.c`, 10 `.mjs`, 5 `.js`, 4 `.sh`, 2 `.s`, 2 `.sql`, plus HTML, JSON, YAML, CMake, package metadata, assets and documentation. The tree already has a substantial Reaper policy surface under `duckos/` and tests in `.rpr`, but also retains Python application modules, JS-based tooling, a browser demo and native boot code.

These counts are file-extension inventory only. Each file must be classified by role before removal; generated outputs, vendored toolchain files, data and configuration must not be treated as application source.

## Component ownership and disposition

| Current area | Target owner | Migration requirements |
|---|---|---|
| `duckos/**/*.rpr` kernel/service/security/platform contracts | Reaper | Keep canonical typed policy and explicit effect/capability semantics; expand tests against actual native enforcement |
| Python `duckos` modules and CLI/services | Reaper or Pytyliki | Reaper for decisions/orchestration; Pytyliki for byte-level/native platform operations; no remaining Python runtime |
| Boot, memory maps, allocators, paging, architecture entry | Pytyliki | Native target implementation with x86_64/ARM64/Elbrus profiles, DABI64 layout tests and reproducible boot evidence |
| C and hand-authored assembly | Pytyliki | Port semantics and generate target code through Pytyliki toolchain; retain no independent C/ASM application layer after parity |
| Process, scheduler, interrupts, timers and IPC | Pytyliki + Reaper | Pytyliki implements mechanisms; Reaper owns policy/requests and denial contracts |
| VFS, journal, CRDT, network and service mechanisms | Pytyliki + Reaper | Pytyliki bounded native backends; Reaper API contracts, orchestration and versioning |
| Mora shell, desktop, windows, settings, launcher and apps | Reaper + Pytyliki | Reaper owns app/UI behavior; Pytyliki owns native drawing, input, process/window and OS services |
| Jora and BAV | Reaper + Pytyliki | Reaper owns policy, catalogue and workflows; Pytyliki owns bounded parsing/scanning/crypto primitives |
| `.mjs`, `.js`, HTML demo and browser scripts | Reaper + Pytyliki | Port real application behavior; replace interactive browser shell with native Reaper/Pytyliki desktop surfaces |
| Python/MJS/shell/JavaScript tests and validators | Reaper + Pytyliki | Replace executable validators and test runners with target-native fixtures; keep YAML workflow wiring declarative |
| SQL migrations, JSON schemas, YAML workflows, manifests | Reaper/Pytyliki + declarative data | Convert executable query/trigger logic to owned runtime components; keep only declarative schema/config/data formats where required and explicitly documented |
| Third-party bootloader/toolchain and external utilities | External build inputs | Pin and verify provenance; do not misrepresent vendor tools as DAK runtime code or copy their source into product scope |

## Migration constraints

- DAK runtime and shipped applications must not require Python, Node.js, JavaScript/TypeScript, C/C++, Rust, Go, Java, Lua, PowerShell or shell-script program runtimes.
- Reaper is the only language for policy, service descriptors, desktop/app semantics and orchestration. Pytyliki is the only language/toolchain for native implementation.
- Any architecture-specific machine-code sequence must be emitted or owned by the Pytyliki target backend; do not replace a `.s` file with a renamed pseudo-source file.
- Build workflow configuration may remain declarative YAML, but executable workflow helpers and validation programs must be Reaper/Pytyliki.
- Network, process, filesystem, clock, crypto and device effects remain explicit, bounded and capability-gated. No shell command strings are executed from app manifests.
- Local-first/offline-first behavior remains the default. Network and service integrations are explicit, user-controlled and auditable.
- Boot and kernel changes must be staged. Keep a bootable known-good baseline and rollback path until replacement artifacts boot and pass QEMU/host tests.

## Acceptance gates

1. Every executable file in the repository tree has an owner (`Reaper`, `Pytyliki`, generated artifact, or approved external build input) and a migration disposition.
2. Reaper policy fixtures and Pytyliki native implementations pass the same golden DABI64/IPC/service vectors.
3. Boot, paging, allocator, interrupt, scheduler, VFS, network and compositor changes each have isolated build/test evidence before integration.
4. Reaper/Pytyliki source and test tooling builds from a clean checkout without third-language runtime dependencies.
5. QEMU BIOS/UEFI boot and user-session acceptance tests verify actual execution, not just contract-file parsing.
6. Capability-denial, cross-process isolation, stale handles, path traversal, malformed IPC and resource-exhaustion tests remain mandatory.
7. External toolchain dependencies are pinned and attributed. Their source is not falsely counted as project code.
8. README, project contract, architecture map and release records distinguish native implementation from planned/policy-only behavior.

**Completion statement:** MIG-04 defines DAK's language and source ownership target. It does not claim the existing Python/JS/C/ASM/HTML files have been replaced.