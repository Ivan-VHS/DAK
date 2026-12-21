# DAK GPU Render & Compute Implementation Plan

> For agentic workers: Follow repository C11 and Reaper policy checks. Each task is independently testable.

**Goal:** Implement a DAK-owned capability-gated GPU HAL/RHI boundary for resources, queues, shaders, ray tracing, presentation and recovery.

**Architecture:** C11 provides bounded, host-testable runtime state and callbacks; Reaper .rpr validates OS policy and capability descriptors. Actual vendor drivers remain separate adapters.

**Tech Stack:** C11, Reaper, CMake, CTest.

**Spec:** docs/superpowers/specs/2026-12-10-dak-gpu-render-compute-design.md

## Global Constraints
- C11 only for this DAK native layer.
- Fixed resource and command capacities.
- No implicit allocation or privileged hardware access.
- All hardware features require verified backend capability bits.
- Main is protected; delivery is through a topic branch and PR.

## Review Focus
- ABI structure-size/version mismatch.
- Duplicate or stale fences after submission.
- Resource state mismatch, unknown resource IDs and queue type mismatch.
- Shader/ray/presentation requests when capabilities are absent.
- Device removal during resource/fence operations.

### Task 1: Native GPU HAL/RHI
**Files:** include/dak/graphics/gpu_runtime.h, native/graphics/gpu_runtime.c, native/graphics/tests/test_gpu_runtime.c, CMakeLists.txt.
- [ ] Add regression cases for lifecycle, barriers, queue submission, shader/RT gate, presentation and recovery.
- [ ] Implement C11 runtime and callback boundary.
- [ ] Build and run CTest.

### Task 2: Reaper GPU policy
**Files:** policy/specs/gpu/render_compute.rpr, policy/specs/gpu/render_compute_tests.rpr, .github/workflows/reaper-contracts.yml.
- [ ] Add strict driver-profile, resource, queue, shader, RT, presentation and inference-budget checks.
- [ ] Execute policy tests in tree-walk and VM modes.

### Task 3: Documentation and evidence
**Files:** docs/DAK_GPU_RENDER_COMPUTE_V1.md, docs/engineering/next10/gpu-render-compute.md, .vhs/tasks/gpu-render-compute-v1.json.
- [ ] Record implementation ownership, hardware limitations and verification.

