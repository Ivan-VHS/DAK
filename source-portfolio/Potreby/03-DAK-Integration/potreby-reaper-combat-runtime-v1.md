# NEXT-10 — Potreby combat integration into Duck OS

**Task:** `potreby-reaper-combat-runtime-v1`  
**Repository:** `Ivan-VHS/DAK`  
**Branch:** `feat/potreby-reaper-combat-runtime-v1`  
**Outcome:** Add a bounded Potreby fighting application slice over the existing DAK Game Engine, with Reaper policy and honest Mora maturity.

## Known / Inferred / Unknown

### Known
- DAK has a C17 user-space game engine core with Q16.16 transforms, generation-safe entities, fixed-step tick advancement and render/audio intent interfaces.
- Reaper game-command policy helpers and DAK gaming experience/session policies already exist.
- Mora's application catalogue exposes a browser-panel surface; native process launch remains marked not implemented.
- DAK language ownership requires Reaper for policy/application logic, C17 for a meaningful native implementation anchor, and Pytyliki for privileged/device mechanisms.

### Inferred
- The smallest safe vertical slice is a combat domain library consuming existing DAK entities and transforms, rather than a second ECS or a kernel module.
- Reaper should own action admission and CPU intent; DAK's native runtime should independently revalidate and resolve combat state.

### Unknown
- Whether the pinned Reaper reference runtime and all native DABI64 integration jobs pass on the current PR head.
- Whether a DAK game-session broker already exists beyond the current partial game-runtime contract.
- Which renderer/audio/input service implementation will be qualified first.

## Rolling horizon

| # | Stage / outcome | Dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Freeze the ownership and maturity contract | Repository architecture | Integration doc distinguishes Reaper policy, DAK C17 combat, shared engine and Pytyliki devices | Existing docs may conflict; preserve existing generic engine | High | In progress |
| 2 | Add original fighter/archetype catalogue and C17 combat API | Stage 1 | Eight unique records; strict ABI and input validation | Avoid inventing third-party lore/art; use new names/roles only | High | In progress |
| 3 | Integrate fixed-step combat resolution with DAK transforms | Stage 2 | Range, startup/active/recovery, guard, stamina, combo, round tests | No renderer/session host yet; core stays headless | Medium | Ready |
| 4 | Add Reaper action/CPU policy and conformance tests | Stage 1 | Positive/negative `.rpr` tests under pinned Reaper runtime | Reference/native compiler parity may be partial; use pinned reference CI | Medium | Ready |
| 5 | Add Mora catalogue and honest Potreby information panel | Stages 1–4 | App opens, metadata matches manifest, native launch stays denied until broker | Browser panel is not a native game process | Medium | Ready |
| 6 | Add CMake/CTest, sanitizer and manifest validation | Stages 2–5 | Existing DAK core tests and Potreby tests pass with warnings-as-errors | Cross-platform toolchain differences; keep standard C17 | High | Ready |
| 7 | Add session broker contract and Reaper typed-command adapter | Stages 3–6 | Bounded lifecycle, capability grant, monotonic sequence, rollback/cleanup tests | Native launch service may be absent; do not fake it | Low | Predicted |
| 8 | Add replay journal and deterministic CPU-vs-human regression suite | Stage 7 | Same inputs produce same canonical state digest and replay result | Need stable serialization version | Medium | Predicted |
| 9 | Add renderer, asset pipeline, input and audio provider contracts | Stage 7 | Asset provenance, bounded decode, device-provider conformance | GPU/audio/HID provider availability unknown | Low | Predicted |
| 10 | Qualify installable Potreby release | Stages 7–9 | Platform builds, real input/render/audio, security and originality review | Do not declare release without target evidence | Low | Predicted |

## Implementation guardrails

- Do not add game-specific scheduling, GPU/audio/DMA access or device privileges to the kernel.
- Do not launch a native process from Mora until a capability broker and user-consent path are implemented and qualified.
- Every command is checked in Reaper and rechecked at the DAK C17 boundary.
- Preserve DAK's fixed-point and bounded-resource invariants.
- Do not add third-party game assets or derivative character/arena/animation/UX work.
- No performance, netcode, anti-cheat or release-quality claims without reproducible evidence.
