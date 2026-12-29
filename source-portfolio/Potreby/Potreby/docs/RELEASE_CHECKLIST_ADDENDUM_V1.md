# Release checklist addendum v1

- Configure a clean Release tree with `BUILD_TESTING=ON`.
- Build and run CTest before creating a package.
- Run the authoritative JSON/data validator and release-manifest unit tests.
- Build the CPack target; require exactly one Linux x86_64 archive.
- Inspect the archive and require the installed `bin/potreby` executable.
- Stage the executable and archive, generate SHA-256 sums, then generate a source-commit-bound release manifest.
- Recompute every file hash when verifying the manifest; any post-manifest mutation must fail verification.
- Run the X11 window smoke test under Xvfb before release artifact publication.
- Keep the target platform explicit. No Windows/macOS release is claimed by the Linux workflow.
- Keep DAK and Reaper acceptance statuses separate from the native C++ presentation-host result.
