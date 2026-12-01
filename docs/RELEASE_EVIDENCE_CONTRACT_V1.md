# Release evidence contract v1 — DAK / Reaper integration

**Status:** normative engineering policy; this document does not itself certify a release.  
**Applies to:** DAK, Reaper and their versioned language, runtime, compiler, kernel and boot contracts.

## 1. Trust model

A claim is accepted only when its evidence is inspectable and tied to a commit, target profile, toolchain and test result. A green badge, roadmap entry, source file, demo, generated report or passing host unit test is not interchangeable with proof of boot, hardware, ABI or runtime behavior.

The repository's requirement registry is the machine-readable source of traceability. Every in-scope normative requirement MUST have a stable ID and links to its specification text, implementation, positive test, negative test where failure is meaningful, and verification command/workflow. A test without a requirement link is an orphan and blocks the traceability gate. A requirement with no test link is uncovered and blocks the gate.

This policy intentionally scopes coverage to an explicitly frozen release profile. It does not treat every explanatory paragraph, proposal or future feature as a normative requirement. Normative requirements are atomic, testable statements, not arbitrary documentation lines.

## 2. Evidence states

Use these states precisely:

- `planned`: specification or work item exists; implementation/tests are not complete.
- `mapped`: implementation and tests are linked in the registry; no claim is made that the current CI revision passed.
- `partial`: some behavior is tested, but a documented semantic, target or implementation gap remains.
- `verified`: the registered tests passed for the stated commit, toolchain and target; the registry contains the immutable workflow run URL and full commit SHA.
- `blocked`: known defect, missing evidence or failed required gate.

The traceability validator checks linkage and repository integrity. It does not turn `mapped` into `verified`, infer successful runs, or declare a release candidate. The CI result and immutable run evidence are separate facts.

## 3. Required verification layers

For each release profile, choose applicable layers and state exclusions explicitly:

1. **Unit:** algorithms and pure contracts on the host; use the production types and boundaries where possible.
2. **Integration:** components interacting under their real ABI and resource contracts.
3. **Emulator:** boot, exceptions, interrupt delivery, device behavior and failure injection in a pinned QEMU profile.
4. **Hardware:** only claims that require real hardware; collect device/firmware identity, test procedure and read-only evidence where applicable. Hardware access must be explicitly scoped and must not silently install drivers, flash firmware or modify devices.

Host tests cannot certify physical devices. A boot marker cannot certify desktop operation or all hardware. A deliberately invalid raw pointer dereference is undefined behavior in C and is not a valid negative-test oracle: test validated null/invalid arguments at the API boundary. Fatal CPU faults belong in an isolated emulator test with an explicit expected exception/reset outcome.

## 4. Positive and negative conformance

Every supported behavior MUST have positive coverage. Every specified rejection or failure boundary MUST have a negative case that asserts the expected result, not merely a non-zero exit.

For compiler and language diagnostics, assert the stable diagnostic code, severity, source identity, primary span and semantic message identifier. Human-readable wording may be localized or improved without changing the diagnostic identity. An internal compiler error, crash, unrelated parser error or process timeout never satisfies an expected user diagnostic.

For kernel contracts, assert the documented status/result code and postcondition. Panic, memory corruption and triple fault are not substitutes for a specified error return unless the requirement explicitly defines a fatal architectural event.

## 5. Determinism and reproducibility

Determinism is checked with independent clean builds of the same source revision, target profile, dependencies and pinned toolchain. Compare normalized tokens/AST, HIR/MIR/IR, machine-level output and final binaries where those stages exist.

Do not compare a new build's hash to the previous release as a correctness test: legitimate source changes necessarily change the artifact. Instead, compare two or more clean builds of the same inputs. Pin or record `SOURCE_DATE_EPOCH`, locale, timezone, random seeds, file ordering, linker version, environment and dependency digests. Use `diffoscope` to explain byte differences.

Minimum cadence: two independent clean builds in PR CI where practical; 100 repeats in scheduled determinism CI; 1,000 repeats before a release candidate for artifacts whose build cost permits it. Any exception requires a documented, scoped justification and an explicit nondeterministic field allowlist.

## 6. Independent binary and ABI audit

Validate each artifact against its actual target ABI using tools independent of the producer: `readelf`, `llvm-readobj`, `objdump`, `nm` and format-specific tooling. Verify class, machine, endianness, entry point, program/section headers, segments, symbols, relocations, alignment, permissions and size budgets.

Do not blindly apply userspace `checksec` expectations to a freestanding kernel, EFI PE image or relocatable object. PIE, NX stack, stack canaries, dynamic relocations and symbol visibility are profile-specific properties. The target profile defines which are required, forbidden or not applicable. A checker must fail on unknown or contradictory profile data, not silently waive it.

## 7. Golden Path and dependencies

A clean-room build starts from a fresh checkout and declared toolchain image/digests, without relying on a developer's global packages, cache, generated files or untracked source. The procedure is documented as clone → configure/build → run → test and is exercised in CI.

Claim Linux, Windows, Fedora or Arch support only when that environment is part of the tested matrix. A container on Ubuntu does not prove native Windows or Arch portability. Cross-compilers and sysroots are explicit, versioned inputs. Python may remain a temporary bootstrap dependency where the current migration contract says so; it must not be described as absent until the self-hosted/native path proves a clean bootstrap.

## 8. Specification, diagnostics and documentation

Every user-visible language or ABI construct must be in the versioned specification and have syntax/semantic fixtures. Reserved catalog tokens are not executable grammar unless the parser and normative grammar accept them. Resolve ambiguity with a deterministic rule or record it in `AMBIGUITIES.md`; no unresolved release-scope ambiguity may remain at RC.

Diagnostic codes are stable public identifiers and are never reassigned. The registry records severity, semantics and source-span behavior. Human wording is not the ABI. Documentation is versioned with the implementation, includes architecture, build/run instructions, supported targets, known limits, error catalog, changelog, contribution and license information. License checks cover tracked source files and declared exceptions.

## 9. Mandatory CI and governance

The PR gate must include all applicable jobs: formatting/static checks, schema and requirement traceability, host unit tests, integration tests, conformance, QEMU/emulator tests, clean Golden Path, determinism, independent binary audit, documentation and license checks. A non-applicable gate requires a machine-readable reason tied to the target profile.

Git-tracked workflow files do not activate GitHub branch protection. The repository's remote ruleset must separately require pull requests and the exact status-check contexts observed from real runs, and prohibit bypass except through a documented emergency path. Required approvals, CODEOWNERS, signed commits and auto-merge settings are verified remotely; repository files alone are not evidence that the settings are active. Auto-approval/auto-merge may operate only after policy gates pass and may never bypass them.

## 10. Release candidate decision

A release candidate is permitted only when the release scope is frozen and all in-scope requirements are `verified`; positive and specified negative tests pass; determinism and independent binary audits pass; the clean Golden Path is reproducible; emulator and hardware claims carry the appropriate evidence; normative ambiguity count is zero; the docs, error catalog and changelog are versioned; and language/spec/compiler/runtime/conformance versions are mutually pinned.

The release snapshot includes the source commit, specification revision, compiler/runtime versions, conformance suite version, target profile, dependency/toolchain digests, test reports, binary audit, reproducibility report and artifact hashes. The final artifact hash is a release identity, not a substitute for repeatability evidence.

**Current adoption boundary:** `evidence/requirements.v1.json` maps five DAK C11 kernel/boot requirements. The matrix is intentionally marked `mapped`, not `verified`; this PR does not assert that DAK or Reaper is a release candidate.
