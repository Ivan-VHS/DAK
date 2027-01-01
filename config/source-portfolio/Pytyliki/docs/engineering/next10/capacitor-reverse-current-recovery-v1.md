# NEXT-10 — Capacitor Reverse-Current Recovery v1

**Repository / workstream:** Ivan-VHS/Pytyliki / hardware-native-engineering  
**Canonical language:** Pytyliki  
**Bootstrap anchor:** bounded C11 native library  
**Branch:** feat/capacitor-reverse-current-recovery-v1

## Outcome and boundaries

Deliver a deterministic model for source charging, load discharge and regenerative reverse-current capture. Enforce configured current and voltage bounds, ESR, converter efficiency, reverse-current hysteresis and transactional updates. Do not claim energy creation, a complete analog solver or physical inverter control.

## Rolling ten-stage horizon

| # | Outcome / dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Identify native ownership and integration points | Root instructions, local map/schema, router, feature matrix, CMake and MOS model inspected | Compiler remains partial; use C11 bootstrap honestly | High | Verified |
| 2 | Define equations, units, modes and non-goals | Contract specifies 1/2 C V^2, ESR, efficiency and three flow modes | “2x” could imply energy creation; require external energy | High | Verified |
| 3 | Define bounded API and hysteresis | Header defines typed records, caller-owned state, limits and thresholds | Noisy current samples; use deadband | High | Verified |
| 4 | Implement native energy accounting | Allocation-free implementation checks values and commits transactionally | Floating-point extremes; check intermediates | High | Implemented |
| 5 | Integrate CMake library, install header and CTest | Public library, core link, install rule and test target resolve | UNIX math linkage; declare on leaf module | High | Pending integration |
| 6 | Add conservation and boundary tests | 2x-with-input, hysteresis, voltage/current, ESR, discharge and errors | Constant-current intervals are approximate | High | Standalone test passed |
| 7 | Add Pytyliki physical-model fixture | Example is stored under existing hardware constructs | Structural parser does not imply execution | High | Implemented |
| 8 | Reconcile documentation and math references | Feature matrix and indexes state maturity and limits | Avoid analog/hardware-control overclaims | High | Pending integration |
| 9 | Run project build, CTest and sanitizers | Focused test, CMake and sanitizer outcomes recorded | Full build may reveal unrelated baseline issues | Medium | Sanitizer and standalone test passed; CMake pending |
| 10 | Submit isolated PR and review candidate diff | One branch, commit, manifest and reviewable PR; no merge before checks | Keep PR open until CI and independent review | High | Ready |

## Known / Inferred / Unknown

**Known:** Pytyliki owns generic native mechanisms. The repository ships C11 core and partial hardware-language surfaces, not a complete source compiler. Existing MOS model is an ideal switch resolver, not an analog solver. Capacitor energy is 1/2 C V^2; conversion and ESR losses reduce recovered energy.

**Inferred:** A bounded interval model is a useful software foundation before transistor-level simulation or physical design. Explicit flow modes and hysteresis are safer than unchecked signed-current interpretation.

**Unknown:** Target component ratings, topology, sensor accuracy, thermal environment and load are unspecified. Physical switching loss, parasitics and protection margins require a schematic, component data and instrumented validation. Pytyliki compiler execution of this declarative example is not established.

## Retirement and promotion gates

C11 remains bootstrap compatibility until compiled Pytyliki passes numerical, boundary, failure and ABI parity tests. Physical control is out of scope until separate reviewed hardware design, safety case and instrumented validation exist.
