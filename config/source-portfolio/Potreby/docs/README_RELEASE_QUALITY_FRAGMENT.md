## Release qualification

Tagged Linux x86_64 releases are built and tested before publication. The release gate checks the executable's version and ELF architecture, the exact CPack package layout and executable bytes, and SHA-256 digests. It also publishes a machine-readable `RELEASE-MANIFEST.json` and a detached checksum for that manifest.

See [Release Quality v1](docs/RELEASE_QUALITY_V1.md) and [Ecosystem Calibration v1](docs/ECOSYSTEM_CALIBRATION_V1.md). Run the verifier tests with `python -m unittest discover -s tools/tests -p 'test_verify_release.py' -v`.
