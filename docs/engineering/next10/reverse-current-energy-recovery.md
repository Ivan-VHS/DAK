# NEXT-10: Reverse-Flow Energy Recovery v1

**Task:** reverse-current-energy-recovery-v1  
**Repository:** Ivan-VHS/DAK  
**Outcome:** Host-testable supervisory logic and an explicit hardware integration contract for regenerative capacitor charging. No claim of doubled energy or live power-stage control.

## Known / Inferred / Unknown

- **Known:** Ideal capacitor energy is 0.5 × C × V²; DAK requires meaningful C11 implementation anchors and regression tests for executable changes. Repository hardware policy is read-only by default and separates DAK integration from the platform driver boundary.
- **Inferred:** A regenerative DC link plus bidirectional buck/boost converter is the most plausible interpretation of the requested reverse-current cycle.
- **Unknown:** Capacitor chemistry, bank voltage, capacitance, ESR, ripple-current rating, regenerative source, converter topology, gate driver, sensing chain, thermal envelope and target board are not specified. No live hardware actuation can be safely enabled without them.

## Forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect DAK ownership, C11 rules, build and test conventions | AGENTS.md, language profile, CMake and target ownership reviewed | If ownership is unclear, keep the first cut host-only | High | Verified |
| 2 | Correct the physical model and define scope | Document E = 0.5CV²; reverse flow is recovery, not energy multiplication | Avoid a perpetual-energy interpretation; constrain claims to energy recovery | High | Verified |
| 3 | Define telemetry and controller contract | Bounded config/sample/output structures; explicit sign convention and safe defaults | Missing real board data; use no hardware-specific constants | High | Verified |
| 4 | Implement C11 supervisory core | Init/step/fault/ack functions compile with strict warnings | Floating-point edge cases; reject non-finite and stale inputs | High | Verified |
| 5 | Add regression coverage | C tests cover clamps, taper, ramp, idle, faults and recovery acknowledgement | Host tests cannot validate electrical behavior | High | Verified |
| 6 | Integrate library and tests with root CMake | dak_energy_recovery and dak-energy-recovery-contracts build/test targets | Preserve existing targets and standards | High | In progress |
| 7 | Publish system architecture and hardware integration gates | Document topology, formula, protections, driver boundary and non-goals | Do not infer bill of materials or electrical ratings | High | Verified |
| 8 | Add task provenance and refresh NEXT-10 | Task manifest lists selected language and rationale; forecast reflects evidence | Keep forecast statuses evidence-backed | High | Verified |
| 9 | Run repository-side focused tests and inspect diff/CI result | Standalone strict C11 + ASan/UBSan tests pass; GitHub Actions checks have started but are still queued | Root CMake/CTest and Actions results remain unverified | Medium | In progress |
| 10 | Open reviewable delivery and define hardware proof backlog | Draft PR #515 opened from the feature branch; hardware proof gates remain documented | Do not merge or claim production readiness without review and hardware evidence | Medium | Verified |

## Implementation record

- Standalone C11 implementation and regression executable compile with -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror and AddressSanitizer/UndefinedBehaviorSanitizer; the focused executable reports all contract tests passed.
- The library emits only supervisory setpoints. It performs no I/O and does not drive power switches.
- Root CMake integration is uploaded and its target/test registrations are present in the branch. A full repository configure/CTest run has not been executed locally.
- Draft PR #515 is open. GitHub Actions reported queued checks at the time of inspection; no CI conclusion is claimed.
