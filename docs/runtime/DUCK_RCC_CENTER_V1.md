# Duck RCC Center v1 — behavior-driven capability completion

**Date:** 2026-12-26  
**Repository:** Ivan-VHS/DAK  
**Implementation branch:** feat/rcc-runtime-headphones  
**Pull request:** #997  
**Surface:** Mora → Центр автодостройки

## Purpose

The Runtime Capability Completion Center (RCC Center) is a standalone Mora application. It is intentionally not embedded in the audio panel, Settings Center or a normal application action. Audio remains an audio application; RCC is a system workbench that watches for missing or incomplete capabilities, explains why a completion may help, selects the language ownership profile for the affected Duck layer, discovers the real toolchains and prepares an evidence-backed plan.

RCC Center is a recommendation and controlled-build surface, not an autonomous privilege escalation path. It may automatically collect bounded local application-surface events and refresh recommendations. It does not silently rewrite the kernel, install drivers, change firmware or invoke arbitrary code because a user opened an application.

## Audio UI restoration

The native Mora `buildAudio()` function is restored to its original pre-RCC waveform/session panel. The headphone auto-completion button is no longer rendered from `buildAudio()`. The previous user-facing distinction is kept:

- **Cockos** remains the audio application and keeps its existing audio/recording labels in the browser shell.
- **VentuSample** remains the audio/DSP workbench.
- **RCC Center** is a separate system application, with its own window and action labels.
- The existing native audio demonstration still says that the engine and device routing are not connected in that build. This is intentional: restoring a familiar panel must not be mistaken for adding an audio driver.

The existing browser Cockos surface remains unchanged by this restoration. It continues to mark its slider/record controls as demonstration-only. The separate native Audio Routing host app is listed by the catalogue, but it is not falsely wired to an unimplemented Mora control path by this change.

## User-facing placement

RCC Center is registered in `mora/apps.json` as `rcc-center`, added as its own tile in `mora/index.html`, and has a distinct AppWindow dispatch in `mora/native/main.cpp`. Its tabs are:

1. **Поведение и рекомендации** — ranked candidates, evidence counts, target layer, explanation, toolchain state, explicit plan creation, privacy switch and local-history clear action.
2. **Языки и слои** — all system layers plus all graphics/UI subsystems, with primary/additional languages and activation boundary, followed by detected toolchain state.
3. **Шаблон наушников** — the earlier reviewed six-setting preference module. It compiles and attaches to the current Mora process; it does not alter physical device state until a matching audio service/driver exists.

The browser-based Mora shell has a separate local-only summary page with an explicit note that browser JavaScript cannot compile modules or load shared libraries into the operating system. Actual native toolchain discovery and module attachment remain in the native RCC Center.

## Behavior collection

The native `RccUsageJournal` stores a fixed, bounded event schema in the current user's QSettings profile:

| Field | Meaning |
|---|---|
| `timestamp_ms` | Local event timestamp |
| `surface_id` | Catalog application ID, not a title typed by the user |
| `event_id` | One of the fixed event names below |

Allowed native event IDs:

- `window.open` — the user opened an application window.
- `surface.missing` — the requested surface fell back to the generic catalogue panel.
- `surface.partial` — a registered surface is known to be partial, where explicitly instrumented.
- `action.failed` — a registered workbench launch failed.
- `action.completed` — a registered workbench launch completed.

Storage bounds: **512 events maximum** and **30-day retention**. The RCC Center window itself is excluded from the open-event stream so it cannot recommend its own completion. Collection is **opt-in and off by default**. The UI has an explicit consent checkbox and a clear-history action. When collection is disabled, no new native events are appended; retained events remain local until the user clears them.

The web Mora fallback uses an independent browser-local collection in `localStorage`, limited to 256 entries and 30 days. Its consent checkbox is also **off by default**. It records the catalog surface ID and a fixed event type only. It does not send data to a native process, network, cloud or account. Browser and native journals are separate storage domains in this slice and are not automatically merged.

### Data never collected

- typed text, form values, search queries or clipboard contents;
- keystrokes, key combinations, pointer coordinates or screen recordings;
- document contents, file names, directory paths or media metadata;
- microphone input, audio samples, playback content or Bluetooth payloads;
- passwords, credentials, authentication tokens or environment variables.

The event schema deliberately does not have fields for those data. It is not a general behavior tracker and does not attempt to reconstruct the user's activities outside Mora's known application windows.

## Candidate analysis

For each surface with at least one recorded open, the first heuristic proposes a candidate only when either:

- it was opened repeatedly (at least two times), or
- the journal contains a missing/partial-surface signal or a failed action.

The current priority score is a transparent, bounded heuristic:

`score = min(99, 22 + opens*7 + missing*17 + partial*10 + failures*16)`

The score is a triage priority, not a machine-learning probability or a claim that code is required. Candidates are grouped by capability area where appropriate. The audio candidate specifically calls out existing catalogued Audio Routing and asks for a review of the Mora → audio service → platform audio backend boundary.

The current source instruments only a subset of outcomes: opening any native Mora app, falling back to a generic catalogue panel, and success/failure of the four existing ecosystem workbench launches. More granular providers (for example, service health, app error contracts and capability-provider discovery) are future integrations, not implied by the current heuristic.

## Language ownership matrix

The machine-readable source of truth is `mora/rcc/language_matrix.v1.json`. It contains:

- **18 system layers**, including bootloader, CPU/context switching, HAL, kernel, scheduling, memory, syscalls, storage/bus drivers, network, services, compositor/Mora, utilities, game runtime and AI infrastructure;
- **25 graphics and GUI subsystems**, including GPU abstraction, display manager, renderer, 2D/3D engines, compositor, window manager, Mora shell/widgets, animation, theme/font/input/touch, accessibility, notifications, settings, file manager, monitor, launcher, SDK, GUI scripting, automation, effects and 3D desktop;
- primary and additional languages for every row;
- a toolchain-discovery list for Assembly, C, C11, C++, Reaper, Rust, Pytyliki, Python, Zig, Odin, GLSL, TypeScript, QML, Dart, C# and Lua;
- layer-specific activation classes for user-space, services, signed driver packages and kernel releases.

The native UI does not assume that a matrix entry means a compiler exists. It looks for configured C/C++ compilers or executable names on PATH and reports each language as found/not found. A missing Reaper/Pytyliki compiler stays missing. It does not install compilers, download SDKs or fabricate a successful compile.

The matrix is a language ownership contract, not a claim that all 18+25 layers are implemented, buildable or compatible on every architecture. Toolchain discovery alone does not prove that target headers, linker scripts, runtime libraries, ABI adapters, cross-compilers or hardware backends are present.

The matrix is checked by `tools/validate_rcc_language_matrix.py` and its unit tests. CTest registers both the direct matrix contract and the unit suite when Python is available.

## Plan generation and language selection

When the user selects a recommendation and presses **Сформировать план достройки**, RCC Center:

1. resolves the surface against the current Mora application catalogue;
2. maps the affected area to the closest owned Duck layer;
3. looks up primary and additional languages in the language matrix;
4. inspects the corresponding compiler/tool names without executing a build;
5. records the aggregate evidence that caused the recommendation;
6. writes a versioned `duck.rcc.plan.v1` JSON document atomically under the current user's application data directory.

The plan is marked `proposal-only`. It contains an explicit trust boundary: no user text, no key capture, no audio capture, no network upload, no authorization of generated code, no kernel/driver hot patch. Plan creation does not automatically run a compiler. The user can inspect the target layer, languages, detected tools and next steps first.

## Build and activation boundaries

| Target layer | Current RCC Center behavior | Required activation path |
|---|---|---|
| Mora shell / app / game / SDK | Behavior analysis and plan generation; the reviewed headphone preference extension is the only native compile/load example | Bounded user-space build, ABI/capability validation, sandboxing, health check, generation switch and rollback |
| Service | Plan only; no new general service lifecycle adapter | Signed/pinned service artifact, service supervisor admission, permissions, health check and endpoint swap |
| Driver | Plan only | Cross-target compile, static analysis, ABI test, signing, device-ID match, owner approval and recovery path |
| Kernel / boot / syscall / firmware | Plan only | Freestanding build, ABI and security checks, signature, staged boot slot, QEMU qualification and controlled release/reboot |

RCC Center cannot claim universal live support. Generated user-space code is never loaded into kernel or driver space through Mora. Kernel, boot and driver modifications remain normal reviewed, signed and recoverable release work. A language matrix does not waive this boundary.

## First executable template: headphones

The existing `duck.rcc.headphones.advanced` template exposes six preferences: equalizer preset, spatial-audio preference, ANC preference, microphone sidetone preference, preferred output ceiling and sample-rate preference. The module is compiled with the configured C compiler, validated against RCC ABI v1 and attached to the current Mora process without a reboot.

The current audio driver/service stack does not advertise or implement the matching provider capabilities. The values are saved as user preferences. They do not turn ANC, EQ, spatial processing, sidetone, hardware volume limiting or sample-rate negotiation on. The UI states this explicitly.

## Verification and maturity

Implemented in source:

- standalone native Mora RCC Center and catalogue tile;
- native bounded journal and explicit opt-out/clear controls;
- basic transparent candidate ranking and layer mapping;
- language matrix for 18 system + 25 graphics/GUI rows;
- runtime toolchain discovery for the language list;
- plan-only JSON output;
- browser-local behavior summary that does not invoke the native compiler;
- reviewed headphone user-space template retained as a separate RCC example;
- CTest language-matrix checks and native usage-journal test target.

Not yet verified or not implemented:

- native Qt build/interactive execution on a Qt-enabled CI host;
- full cross-process service/device capability discovery and kernel-enforced telemetry permissions;
- merging browser and native journals;
- behavior providers for every app/service and error instrumentation for every action;
- arbitrary AI-generated source in a hardened build sandbox;
- provenance signing, general module registry generations, health checks and atomic rollback for arbitrary extensions;
- full implementations and toolchains for all 43 layer/subsystem rows;
- hardware-backed headphone effects or universal Audio Routing behavior on all targets.

The local environment used for this change did not have Qt6Widgets, so the native Mora target could not be compiled or launched locally. The repository's Qt-enabled CI is the next evidence gate. A green matrix-validator test or C11 test is not a substitute for a Qt build, booted Duck session or real device verification.

## Acceptance criteria

- [ ] Mora audio surfaces keep their ordinary titles, controls and actions; RCC does not replace their main window.
- [ ] RCC Center opens as a separate Mora application window.
- [ ] The behavior journal stores only a fixed event ID, catalog surface ID and timestamp.
- [ ] Collection can be disabled and stored events can be cleared.
- [ ] No text, keystrokes, document contents, file paths or audio content is captured.
- [ ] Repeated opens and partial/failed surfaces create ranked, inspectable candidates.
- [ ] The user can inspect why a candidate was suggested.
- [ ] The correct primary/additional languages are shown for the selected layer.
- [ ] Actual toolchain presence is checked and missing tools are reported honestly.
- [ ] Creating a plan is local, atomic and proposal-only; it does not compile or activate code automatically.
- [ ] User-space activation follows ABI/capability verification and rollback policy.
- [ ] Kernel/driver/boot changes never use the Mora user-space hot-load path.
- [ ] Native Qt build, usage-journal tests, matrix tests and browser shell checks pass in CI.
