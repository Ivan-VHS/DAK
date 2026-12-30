# Potreby integration status

- Target repository: `Ivan-VHS/Potreby`
- Intended branch: `codex/release-quality-calibration-20261225`
- Inspected base commit: `ba95ff70437e05be2639970550b89cc53a30b841a770283575ece01f85e95ba4`
- Local package tests: 15 passed (7 archive verifier, 5 ecosystem calibration, 3 installer).
- Calibration validator: passed for all eight peer repositories.
- CI/release workflow YAML: parsed successfully.
- Full Potreby CMake build and X11 runtime test: not run, because no complete checkout was present and outbound GitHub DNS/network access was unavailable.
- GitHub publication: not completed. GitHub API rejected write/read operations with HTTP 403 `API rate limit exceeded`; no remote commit or PR was created.

The integration archive contains repository-relative replacements/additions and a fail-closed installer. The installer will only apply to the exact inspected checkout, branch and baseline file hashes; it creates backups and does not commit or push.
