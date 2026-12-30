# Pulse native contract v1 — Pytyliki

**Contract:** `vhs.pulse-contract.v1` / `pytyliki.pulse-plan.v1`  
**Owner:** Pytyliki native C11 mechanism layer  
**Status:** C11 descriptor validator implemented; no Pulse text parser, executor or physical driver backend.

## Scope

Pytyliki validates an already constructed, bounded Pulse plan. Reaper owns source syntax, semantic analysis, effect inference and plan lowering. This module performs no allocation, scheduling, device I/O, DSP work or plan execution, and retains no caller-owned pointer.

The API is intentionally narrower than a general driver framework:

- operation and target identity are explicit numeric fields;
- grants match exact operation, target, parameter, access mode and value range;
- unknown effect bits and ABI versions fail closed;
- all arrays and diagnostics are caller-owned;
- descriptor validation is not authorization to perform the described action.

## Execution contexts

| Context | Allowed responsibility |
|---|---|
| `control` | host-side orchestration and state transitions |
| `worker` | bounded non-callback computation |
| `audio_rt` | prevalidated DSP operations, fixed buffers and bounded queues only |
| `driver` | explicit read-only inspection or virtual-target operations |
| `inspection` | read-only package and device evidence |

The v1 validator rejects physical device read/write access. Virtual writes require an exact, explicit grant. This is not a physical MMIO, DMA, IRQ, firmware or driver-control implementation.

## Audio real-time admission

The `audio_rt` context must target offline/prepared resources, declare no allocation budget, and use only the RT-safe effect set:

- fixed audio-buffer reads/writes;
- reviewed DSP kernels;
- atomic state access;
- bounded queue operations.

File, network, process, clock, device, allocation, lock, blocking, syscall, logging and random effects are excluded. The validator checks declarations and bounds; it does not prove callback WCET, lock-freedom of a particular target, or that an arbitrary native function is actually allocation-free.

## Native API

- `src/pulse_contract.h` — versioned caller-owned descriptors.
- `src/pulse_contract.c` — bounded validation and stable diagnostics.
- `tests/test_pulse_contract.c` — read-only scope, virtual grants, physical-access denial, RT effects, ABI and budget cases.

Build with the existing CMake and CTest workflow. This adds a validator only; execution remains outside v1.
