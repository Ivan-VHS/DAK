---
applyTo: "**/*.c,**/*.h,**/*.py,**/*.rpr,**/*.swift,**/*.ts,**/*.rs,**/*.s,**/*.S,**/*.mjs,**/*.js,**/*.sh,**/*.html,**/*.css,**/*.qss"
---

# Pytyliki — language-aware engineering harness

Read the root `AGENTS.md`, the existing `.github/copilot-instructions.md`, the local `.vhs/workstream-map.v1.json`, and the nearest module contract before editing. These rules are path-scoped complements, not replacements for the repository contracts.

## Language ownership

- **C11 (`.c`, `.h`)** owns bounded native mechanisms and the stable public ABI. Preserve structure layout, calling convention, ownership, integer width, alignment, error behavior and feature-detection fallbacks. Check overflow before every size/range calculation. Keep hardware discovery read-only; never add implicit MMIO, DMA, firmware, clock, voltage or host configuration writes.
- **Python (`.py`)** owns host-side orchestration, evidence processing and validation tools. Validate external data at the boundary, preserve deterministic output, and keep hardware claims separate from mocks and estimates.
- **Reaper (`.rpr`)** owns language/compiler semantics and general policy; follow the Reaper specification and versioned Pytyliki integration contracts. Do not implement a second, competing semantic authority here.
- **Rust (`.rs`)** is limited to the existing adapters. Preserve their documented ABI and error mapping; do not move canonical C11 ownership into an adapter.
- **Swift (`.swift`)** and **TypeScript/JavaScript (`.ts`, `.mjs`, `.js`)** are evidence/UI adapters. Keep serialization explicit and validate all untrusted fields before displaying or persisting them.
- **Shell (`.sh`)** is build/automation glue only. Quote paths, use strict error handling where compatible, avoid eval and never print secrets.
- **Assembly (`.s`, `.S`)** must follow the target ABI and calling convention; document register, stack and clobber assumptions and keep architecture-specific code behind feature detection.

## Verification discipline

- For C/C++, run the relevant CMake build and CTest targets; use the repository sanitizer configuration for memory/undefined-behavior changes.
- For Python, run the focused unittest module and compile the touched files.
- For Rust, run formatter, Clippy and the relevant Cargo tests in the adapter workspace.
- For Swift/TypeScript, use the existing package scripts and contract fixtures; do not invent a build command where no package manifest exists.
- For shell and assembly, run the existing static checks and the native conformance workflow.
- Every behavior change needs malformed-input, boundary and failure-path coverage where applicable. Report exact commands and observed outcomes; never infer test success from a workflow being queued.

Do not add cross-language duplicate implementations merely to increase language coverage. Share data through versioned contracts and prove parity at the boundary.