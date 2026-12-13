# DAK — Ivan-VHS repository architecture profile

**Portfolio:** Ivan-VHS  
**Product:** DAK  
**Primary domain:** x86_64 boot, kernel, memory, ABI and operating-system services  
**Architecture mode:** operating_system  
**Local centre:** DAK Kernel Core / DABI64

This profile adapts the [Ivan-VHS System Architecture v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md) to this repository. It is an ownership and path map, not a completion claim. The machine-readable record is [.vhs/repository-architecture.v1.json](../.vhs/repository-architecture.v1.json). Naming follows the [Ivan-VHS Naming Standard v1](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_NAMING_STANDARD_V1.md).

## Local centre

Own boot handoff, privileged kernel mechanisms, process/memory contracts, syscall dispatch and native service boundaries.

This repository remains authoritative for its domain. Peer contributions are reviewed and adapted; they do not create hidden runtime dependencies or transfer domain ownership.

## Layer map

| Layer | Fit / state | Existing path anchors | Responsibility |
|---|---|---|---|
| foundation | native / mapped | boot/, kernel/, native/, runtime/ | Early boot, checked memory operations and freestanding primitives. |
| contracts | native / mapped | contracts/, include/, schemas/ | Boot metadata, DABI64, syscall, IPC and driver ABI contracts. |
| systems | native / mapped | kernel/, boot/, services/ | Kernel, process, scheduler, memory, devices and system services. |
| frameworks | adapted / mapped | runtime/, services/, foundation/ | User-space lifecycle and native session composition. |
| subroutines | native / mapped | native/, ops/, agent/ | Boot utilities, bounded host diagnostics and service helpers. |
| applications | native / mapped | apps/, desktop/, mobile/ | Native applications and session tools. |
| tools | native / mapped | tools/, scripts/, packaging/ | Image, boot, ABI, diagnostics and developer tools. |
| design | adapted / mapped | design-system/, assets/, mora/ | Mora tokens, native session visuals and asset pipeline. |
| coordination | native / mapped | agent/, services/, mora/ | Service registration, process coordination and native session lifecycle. |
| flagship | adapted / mapped | desktop/, mora/ | Native session composition when kernel, graphics, input and service contracts exist. |
| delivery | native / mapped | CMakeLists.txt, CMakePresets.json, .github/, tests/ | Cross-build, image verification, ABI tests and QEMU evidence. |

**Mapping semantics:** “mapped” means the listed path anchor exists in the repository tree. It does not certify implementation completeness, coverage or runtime behavior. “planned” and “not applicable” are deliberate decisions. No placeholder folders are created merely to imitate another repository.

## Peer contribution routes

- **Pytyliki — incoming, candidate:** Bounded native mechanisms, processor facts and target primitives
- **Reaper — incoming, candidate:** DABI64 target code-generation and application/service policy contracts
- **Reaper — outgoing, candidate:** DABI64 and OS service contracts for compiler target integration
- **OPlague — incoming, candidate:** Read-only device/package evidence for compatibility triage
- **Kaskad — incoming, candidate:** Exact arithmetic fixtures for bounded kernel calculations
- **Ynifed — outgoing, candidate:** Boot, ABI and test-evidence decision records
- **MEMENTO — incoming, candidate:** Notification/service lifecycle patterns where natively supported
- **SAM — incoming, candidate:** Build, QEMU and release-evidence gate patterns
- **VentuSample — incoming, not_applicable:** No direct audio-production or DSP dependency; platform-facing audio integration remains subject to a future DAK device/driver contract.
- **Kungen — incoming, not_applicable:** No curriculum/OS runtime overlap; Kungen remains an educational knowledge system.
## Local guardrails

- The exact OS/product name is DAK.
- Kernel and freestanding code stay separate from host tools and user-space services.
- Every privileged operation requires explicit capability and bounded contract.
- A host mock or QEMU smoke test proves only the tested path.

## Next implementation gate

1. Audit mapped paths against source, tests, workflows and current feature evidence.
2. Select one end-to-end domain vertical slice and make its canonical service/record the source of truth.
3. Validate contracts and dependency direction in CI.
4. Connect applications and tools to canonical services without duplicating domain behavior.
5. Accept peer contributions individually with provenance and conformance evidence.

“100%” is reserved for acceptance criteria verified against implementation, tests, build, packaging and supported-environment evidence.
