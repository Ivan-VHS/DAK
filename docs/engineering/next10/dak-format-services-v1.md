# NEXT-10 — DAK Format Services v1

**Task:** dak-format-services-v1  
**Current state:** C11 broker, tests, task plan and integration docs committed on feature branch; Reaper ABI is a pinned submodule dependency to be updated before CI can build this target.  
**Purpose:** turn Reaper's format primitives into DAK-owned system services and applications without moving compiler ownership into the OS.

## Known / Inferred / Unknown

- **Known:** DAK root CMake conditionally adds `ecosystem/Reaper`; the project has native C11/C17 service targets and a host-side system runtime. The current kernel does not prove full user-process or syscall isolation.
- **Inferred:** DAK should expose structured-data, safe-markup, relational-plan and esoteric-VM services through a trusted host service manager. The kernel should not parse untrusted format inputs inside privileged paths.
- **Unknown:** exact long-term app UX, durable database provider, native process sandbox and when a fully qualified DAK capability broker will exist.

## Ten-stage rolling forecast

| # | Stage / outcome | Reason and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Pin and consume the Reaper Format Fabric ABI | DAK target depends on Reaper-owned C17 target | Submodule gitlink points to reviewed Reaper commit; CMake finds `reaper_format_fabric` | Cross-PR dependency; merge Reaper first, then repin if merge SHA changes | High | In progress |
| 2 | Compile DAK C11 broker against Reaper C17 ABI | Establish language/ABI boundary | Full DAK configure/build compiles `dak_format_services` | Include/ABI mismatch; keep C ABI header stable and compile smoke on GCC/Clang/MSVC | Medium | Ready |
| 3 | Verify capability and budget behavior | DAK owns host policy, not grammar | Broker tests prove grant denial and every budget boundary | Broker is not a kernel security boundary; restrict construction to trusted host | High | In progress |
| 4 | Add structured-data system integration | JSON used by manifests/config snapshots | DAK service can validate and hand to typed consumer without duplicate parser | Duplicate key semantics/schema policy unresolved; validate schema separately | Medium | Predicted |
| 5 | Add safe-markup application integration | Help and app surfaces need safe fragments | Mora/help surface renders only sanitized allowlisted fragments | No complete HTML5/CSS; retain static trusted templates where richer rendering is required | Medium | Predicted |
| 6 | Add relational storage provider contract | SQL planner must not execute queries itself | Adapter receives plan + bound values, enforces schema/auth/transaction/query budgets | No database engine yet; begin with host mock provider | Low | Predicted |
| 7 | Add isolated Malbolge compatibility app | VM is stateful and may consume resources | User-space app applies step/output budgets and explicit IO callbacks | No proven kernel sandbox; keep execution disabled by default and host-only | Low | Predicted |
| 8 | Integrate process isolation and service capability broker | Needed before apps become untrusted tenants | Independent process, memory, syscall, IPC and revocation tests | Kernel roadmap gap; keep service host trusted until all gates pass | Low | Predicted |
| 9 | Qualify boot/runtime packaging and cross-target behavior | Makes services available to actual DAK deployments | DAK x86_64 image and hosted tests include service library without kernel dependency | Current toolchain target incomplete; maintain hosted mode as supported target | Medium | Predicted |
| 10 | Publish app manifests, policies and release evidence | Turns libraries into maintainable OS services | Versioned service manifests, compatibility tests, CI evidence and review | Avoid claiming kernel-native isolation until tested on real kernel | High | Predicted |

## Current milestone and verification

Delivered on this branch: `DakFormatBroker` C11 API and implementation, host capability checks, source/token/nesting/output/step budgets, tests, docs and task plan. Malbolge execution is separately gated from source inspection. SQL remains plan-only; no storage engine is connected.

**Not verified:** root DAK configure/build, tests, application wiring, real kernel isolation and user-process confinement. No local checkout or compiler execution was available in this session. The DAK CMake target is conditional on the Reaper submodule exposing `reaper_format_fabric`; this dependency must be pinned to the feature branch revision before PR validation.

## Changed assumptions

The Reaper integration is a Git submodule, not a copied compiler source tree. The DAK branch should pin one exact Reaper commit. Do not copy Reaper parser, IR or compiler internals into DAK; DAK owns only service brokerage and OS applications.
