# Integrating the release-quality changes into Potreby

Copy the files in this integration bundle to the root of `Ivan-VHS/Potreby` on a dedicated branch. The bundle is a path-preserving overlay:

- `tools/verify_release.py` — release artifact verifier.
- `tools/tests/test_verify_release.py` — focused verifier contract tests.
- `.github/workflows/release.yml` — tagged release build with native tests, Xvfb smoke test, CPack verification, checksums and manifest publication.
- `.github/workflows/release-quality.yml` — PR/push contract workflow for the verifier.
- `docs/RELEASE_QUALITY_V1.md` — release acceptance contract.
- `docs/ECOSYSTEM_CALIBRATION_V1.md` — capability adoption map across the other eight accessible projects.
- `docs/README_RELEASE_QUALITY_FRAGMENT.md` — section to append to the existing repository README.

The bundle intentionally does not overwrite `README.md`, modify the active combat implementation, add audio modules, change CMake targets, move the pinned Reaper runtime, or replace DAK ABI files. Review any current `release.yml` changes on the target branch before applying the replacement.

## Verification completed for this bundle

- `python -m unittest discover -s tools/tests -v` — 13 tests passed.
- `python -m py_compile tools/verify_release.py tools/tests/test_verify_release.py` — passed.
- Both workflow files parse as YAML.
- A locally generated CPack TGZ was inspected; its `Potreby-<version>-Linux-x86_64/` wrapper and seven expected entries passed the verifier's archive inspection.

## Still required in GitHub

The native game CMake build, CTest, the Xvfb application smoke test, and a tagged release run must complete in GitHub Actions. This bundle does not claim an actual Potreby release was built or published.
