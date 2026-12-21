# DAK cross-platform desktop and mobile shell policy v1

**Owner:** Ivan-VHS/DAK  
**Policy language:** Reaper (.rpr)  
**Platforms:** DAK Desktop and DAK Mobile  
**Visual system:** MORA Light / MORA Dark  
**Status:** Reaper reference-runtime and VM policy contracts; native rendering and device enforcement remain separate implementation gates.

## Ownership

DAK owns the operating system and every OS-specific source, specification, test, subsystem and integration. Reaper is a programming language and toolchain used to express and validate DAK policy; the Reaper repository owns the language, compiler, runtime, standard library and developer tools only. The presence of Reaper source in this repository does not transfer OS ownership to Reaper.

The native DAK kernel and trusted providers own process identity, address spaces, memory, syscalls, driver access, device state, quotas, IPC, rendering, physical input, sensor access and capability enforcement. The Reaper contracts in this document make bounded policy decisions only. A positive policy result never grants a privilege or proves a native provider exists.

## Scope

This increment adds a shared UI policy for DAK Desktop and DAK Mobile while reusing existing DAK desktop contracts. It deliberately does not create a parallel window manager or replace the existing session/window/native-bridge modules.

| DAK source | Responsibility |
|---|---|
| `policy/specs/ui/cross_platform_contract_v1.rpr` | MORA theme/motion validation, bounded surfaces, sequential input events, scoped portal consent and revocation/expiry checks |
| `policy/specs/ui/desktop_platform_v1.rpr` | Desktop profile admission, integration with the canonical DAK session/window manager/native bridge, surface ownership and event capability routing |
| `policy/specs/ui/mobile_platform_v1.rpr` | Mobile profile and viewport, app lifecycle and resource metadata, owner-bound surfaces and foreground-only touch routing |
| `policy/specs/ui/mora_adaptive_layout_v1.rpr` | Responsive desktop/phone/tablet layout, navigation mode, density, accessibility scale, motion and safe-area decisions |
| `policy/tests/cross_platform_shell_v1.rpr` | Executable cross-platform policy fixture |
| `tests/test_cross_platform_shell_policy.py` | Syntax, tree-walk and VM test harness using the pinned Reaper language checkout |

## Desktop integration

The desktop module delegates existing behavior to DAK's canonical modules:

- `window_manager.rpr` remains the source of truth for window descriptors, geometry, modal focus, stacking and tiling.
- `session.rpr` remains the source of truth for session lifecycle, active workspace, lock state and restore policy.
- `shell_policy.rpr` remains the source of truth for DAK workspace and density identifiers.
- `native_bridge.rpr` remains the source of truth for the versioned event envelope, monotonic sequence and required capabilities.

The new desktop adapter adds DAK platform-profile admission, caller/window-owner consistency, surface ownership and cross-platform policy composition. It does not create windows, move focus, dispatch native input or allocate compositor memory.

## Mobile integration

The mobile policy validates a bounded platform profile and viewport, declares application lifecycle transitions, records owner identity and resource budgets, validates per-app surface metadata and rejects touch input for background apps. Every touch event must be strictly sequential and targeted at the owning process.

These checks do not schedule or launch processes and do not enforce the CPU/memory quotas. The DAK native app supervisor, process broker, input stack and capability manager remain authoritative.

## Shared MORA policy

The MORA module produces deterministic responsive-layout descriptors:
- desktop compact/medium/wide layout and sidebar/rail navigation;
- mobile compact/medium/expanded layout and gesture/button navigation;
- bounded content width, display density and accessibility scale;
- reduced-motion selection and safe-area validation.

It computes layout decisions only. The DAK compositor and native MORA renderer remain responsible for pixels, display scaling, font metrics, GPU surfaces, frame timing, multi-display hotplug and real assistive-technology integration.

## Consent and security invariants

- Unknown schema versions, malformed descriptors, invalid enums and excessive surface sizes are rejected.
- Surface metadata is bound to its process/window owner and explicit byte budget.
- Input events require a strictly increasing sequence and a valid target identity.
- Desktop actions must pass the existing native-bridge capability route.
- Portal decisions require exact caller, target and scope matches, explicit allow, a non-revoked grant and an unexpired deadline.
- Reaper policy never grants capabilities. DAK native providers independently validate the caller and all handles/ranges before performing an effect.

## Verification

Run with the repository's pinned Reaper submodule initialized:

```sh
python -m unittest tests.test_cross_platform_shell_policy -v
```

The test harness checks syntax for each added policy module and the integration fixture, then runs identical policy cases on the Reaper tree-walk reference engine and bytecode VM. CI uses `ecosystem/Reaper` or `federation/Reaper` from the pinned DAK submodule graph, with `REAPER_SOURCE_DIR` available as an explicit override.

A passing policy test proves only the tested Reaper semantics. It does not prove that DAK has a native desktop compositor, a mobile OS image, working input hardware, GPU rendering or privileged process/surface enforcement.

## Remaining native gates

1. Connect desktop policy to the DAK session manager, native bridge and trusted process identity.
2. Implement compositor-owned surface handles, configure/ack lifecycle, damage tracking and GPU presentation.
3. Implement mobile process supervision, app sandboxing, touch-device routing, pause/resume and resource enforcement.
4. Connect portal decisions to a persistent native consent broker with explicit user prompts and revocation.
5. Validate MORA rendering and accessibility on real desktop, tablet and phone viewport/device matrices.
6. Build target-qualified DAK Desktop and Mobile images; test boot, install, updates and recovery independently.
7. Add native IPC/ABI conformance, fuzzing, capability-revocation tests and performance evidence.

Do not mark these native gates implemented because the Reaper policy source or its reference-runtime tests pass.
