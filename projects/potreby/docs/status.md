# Potreby status — 0.3.0

- Canonical project: `projects/potreby/` in `Ivan-VHS/DAK`.
- Approved roster: Ivan and Mora only.
- Nine canonical arenas are in the versioned content data.
- Complete 28-file source bundle is committed at `projects/potreby/source-package-v0.3.0.tar.xz` and archived in ChatGPT Library at `/Potreby/Source 0.3.0`.
- Clean archive extraction + native CMake build: PASS.
- CTest: 3/3 PASS.
- Native self-test: PASS; two fighters, nine arenas, signature/comeback routes, fighter passives, Fake-Out, Just Guard, Wall-Splat and anti-spam checks.
- Native GUI smoke launched under Xvfb and inspected; this is not a Duck desktop release certification.
- DAK Mora catalog and QProcess launcher registration are integrated in this branch; the full DAK desktop build/test has not yet been run for this PR.
- Reaper 60 Hz simulation modules and acceptance tests are present. Reaper runtime was unavailable during this validation, so the tests are authored but not executed.
- Reaper simulation is not yet bound to native rendering/input.
- Final pixel-art atlases and automated visual-regression baselines remain open.
- Online rollback and arcade/campaign persistence are not claimed.

## Build
See `README.md` and `BOOTSTRAP.md`. CI expands the committed archive and runs native configure, build, CTest and self-test. Reaper runtime tests remain a separate gate until the reference runtime is available.
