# Production auto-audit

The production auto-audit is a read-only, deterministic repository gate for Duck OS. It complements the existing C11 realization gate and the 222-item readiness catalog; it does not replace native builds, Reaper contract tests, ISO assembly, QEMU boot checks, security review or hardware qualification.

## Run

From the repository root:

~~~sh
python3 tools/production_audit.py
python3 tools/production_audit.py --format markdown
python3 tools/production_audit.py --format json --output build/production-audit.json
~~~

The default development profile reports structural and evidence gaps without failing solely because a release evidence ledger has not yet been supplied.

For an actual release candidate, provide the populated evidence ledger and use the strict release profile:

~~~sh
python3 tools/production_audit.py --profile release --evidence native/production_readiness/data/evidence.tsv --format markdown --strict
~~~

The release profile fails closed unless every catalog requirement is covered by a VERIFIED record for each applicable OS/APP profile. The current catalog contains 78 OS-only, 74 APP-only and 70 BOTH items, so it requires 292 evidence records; the tool recomputes this count from the catalog on every run. Each record must include the command, artifact reference, target and source revision. Duplicate and out-of-scope entries are rejected.

## Coverage

The audit checks required repository artifacts, C11/CTest and CMake preset contracts, unified Make targets, Limine version and checksum pins, release ISO script safety, BIOS/UEFI QEMU assertions, submodule declarations and federation registry, the 222-item catalog and C header agreement, evidence-ledger coverage, the existing realization gate, GitHub Actions permission/pinning posture, actionlint and Gitleaks presence, and the explicit experimental-maturity disclosure.

Findings use stable machine-readable codes and one of three severities: error, warning or info. The JSON report schema is duck.production-audit.report.v1. Exit status is 1 for errors and 2 for warnings when --strict is enabled.

## Safety and evidence limits

The audit does not execute repository code, install dependencies, access the network or change host configuration. By default it writes the report to stdout; when --output is supplied, it writes only to that explicit report destination. It does not modify source files or build inputs. It is suitable for CI as a static audit stage.

A VERIFIED ledger row is still a recorded claim. The audit checks its structure and coverage but does not authenticate the referenced artifact or prove that a named command ran. Release review must independently bind evidence to CI run identities, immutable artifact hashes/signatures, exact source revisions and target-hardware logs. A passing repository audit is not an OS security certification and does not change Duck OS's experimental Stage 1 status.
