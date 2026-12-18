# NEXT-10 — Arcade DX Triple Pack

**Task:** `arcade-dx-triple-pack`  
**Repository:** `Ivan-VHS/DAK`  
**Outcome:** three finished host-side C# one-button games plus a bounded DAK-owned C17 frame-buffer integration boundary.  
**Execution limit:** this increment does not add or claim a .NET CLR runtime inside Duck.

## Known / Inferred / Unknown

**Known**
- DAK's language profile routes new OS policy to Reaper and native mechanisms to Pytyliki; unknown foreign runtimes are denied execution.
- DAK has a partial C17 user-space game engine core and CMake/CTest integration.
- The root CMake project uses C17 for `dak_game_engine`; the new bridge follows C17.
- No .NET SDK is installed in the editing environment.
- .NET 8 and .NET 9 reached end of support on 10 November 2026; .NET 10 remains supported. The package keeps 8/9 TFMs because the request explicitly includes them, but recommends .NET 10 for new deployments.

**Inferred**
- The three requested simulations can remain compact and engine-independent in a managed host library.
- A caller-owned, bounded pixel surface is the narrowest honest native seam until a qualified CLR and input/render providers exist.

**Unknown**
- Actual compile/runtime behavior across .NET 8, 9 and 10 until CI executes.
- Whether a compatible CLR can be ported and sandboxed for a declared Duck architecture.
- Native input, compositor presentation, GPU acceleration and hardware frame pacing on Duck targets.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Audit DAK language profile, Game Runtime contracts and current native core | None | Existing ownership, runtime status and C standard inspected | Stop any unsupported in-OS language claim | High | Verified |
| 2 | Define host-only C# scope and versioned framebuffer ABI | Stage 1 | Contract says external-host-only; frame ABI has dimensions, stride, capacity and format bounds | Do not register CLR in OS catalog | High | Implemented |
| 3 | Implement bounded C17 framebuffer copy/digest bridge | Stage 2 | ASan/UBSan test covers copy, stride, digest, ABI and invalid sizes | Reject malformed frame views | High | Verified locally |
| 4 | Implement shared C# contracts, fixed pixel renderer and phase director | Stage 2 | 320×240 render target; bounded dt; LoopA→Fever→LoopB transitions | Keep host APIs out of simulation library | Medium | Implemented; SDK check pending |
| 5 | Implement Pendulum Latch DX mechanics | Stage 4 | Inertia, brake heat/fuel risk, JUST/normal windows and LoopB reverse behavior present | Balance tuning requires playtest | Medium | Implemented; playtest pending |
| 6 | Implement Phase Shift DX and Pulse Vault DX | Stage 4 | Solid/Echo resonance and inversion; timed bolt sequence, jam and Master Lock | Timing-window tuning requires playtest | Medium | Implemented; playtest pending |
| 7 | Add Windows and terminal/headless hosts plus atomic high-score persistence | Stages 4–6 | Correct input edges on WinForms, PPM output, bounded versioned save file | Terminal hold timing is host-dependent | Medium | Implemented; SDK check pending |
| 8 | Add deterministic managed regression runner and multi-SDK CI | Stages 4–7 | CI builds/runs net8.0, net9.0, net10.0 and compiles WinForms targets | .NET 8/9 are EOL; deploy on supported .NET 10 unless compatibility requires otherwise | Medium | Added; run pending |
| 9 | Integrate native frame ABI in an actual Duck compositor/input host | Stages 2–8 | A DAK service invokes the ABI and presents real frames with input provider evidence | Current compositor/CLR providers not qualified | Low | Blocked by runtime/provider gate |
| 10 | Qualify, package and expose in Mora/Illidia catalog | Stage 9 | Target matrix, sandbox, capability policy, source-map diagnostics, replay and recovery tests | No catalog registration before launch proof | Low | Planned |

## Execution record

- Implemented three C# simulations and shared pixel renderer under `C#/Arcade.DX`.
- Implemented WinForms and cross-platform terminal/headless hosts.
- Implemented versioned host scope contract and task-language record.
- Added DAK C17 framebuffer ABI bridge and focused native regression test.
- Local native bridge test passed with GCC, `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`, AddressSanitizer and UndefinedBehaviorSanitizer.
- Managed build and execution were not run locally because `dotnet` is unavailable; the new CI workflow is the required verification path. The workflow covers source tests on all three requested TFMs, Windows WinForms builds, and the native C17 bridge.
- Duck CLR execution, GPU presentation and native input routing remain unimplemented and are not claimed.
