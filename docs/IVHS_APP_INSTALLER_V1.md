# IVHS application installation on DAK

**Contract:** `dak.ivhs.app-install-request.v1`  
**Host broker:** `dak-app`  
**Native admission:** `dak_app_install_policy` (C11)  
**Install scope:** per-user application data; not the DAK kernel or AUR update slots

## Ownership and boundaries

IVHS-Installer owns portable catalog/release discovery, dependency planning and artifact download. DAK owns the host-side install policy and the OS integration boundary. The DAK broker accepts a package request only after the archive digest matches, GitHub build provenance is verified for the exact source repository, the C11 admission policy accepts the target/version/sequence/security epoch/payload bounds, and the user approves the exact package/version/target/digest.

DAK AUR remains the A/B system-image update and recovery path. `native/pkg/duckpkg.py` remains a legacy rootfs package-store prototype and is not used for this user-space application workflow.

## Build the native admission library

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --target dak_app_install_policy dak_app_install_policy_tests --parallel
ctest --test-dir build -R dak-ivhs-app-install-policy --output-on-failure
```

Set `DAK_APP_INSTALL_POLICY_LIBRARY` to the generated shared library when invoking the broker. The Python adapter refuses install operations if the C11 policy library is missing.

## Install a downloaded application

Request files follow `schemas/dak.ivhs.app-install-request.v1.schema.json` and bind an application ID, exact first-party repository, version, host target, archive SHA-256, monotonic release sequence, security epoch, archive format and entrypoint. The broker validates the archive and the request independently.

```sh
dak-app install --request ./reaper-studio.install.json --archive ./Reaper-Studio-linux-x86_64.tar.gz
dak-app list --json
dak-app verify reaper-studio --json
dak-app rollback reaper-studio
dak-app launch reaper-studio
```

Installation defaults to the current user's data directory. It does not call sudo, UAC, package managers, shell hooks or application scripts. The application is not launched automatically after installation.

## Trust, consent and rollback

- SHA-256 detects corruption; it is not a publisher signature.
- `gh attestation verify <archive> --repo Ivan-VHS/<project>` must pass for the exact repository before the broker stages the package.
- The interactive approval phrase includes the exact package ID, version and target. Non-interactive installation is denied unless an embedding host supplies its own explicit approval callback.
- C11 admission rejects wrong host targets, non-monotonic release sequences, lower security epochs and over-limit archives.
- ZIP/TAR extraction rejects traversal, absolute paths, external/escaping/cyclic/dangling symlinks, hardlinks, devices, special files, duplicate/case-colliding entries, oversized files and excessive compression ratios. Relative symlinks are allowed only when their resolved target remains inside the same package, for example Qt framework `Versions/Current` links.
- The registry is replaced atomically only after the version directory has been staged; previous immutable versions are retained for rollback.
- Launch is a separate, user-confirmed action using an argument array with `shell=False`.

## Platform support

The DAK broker itself uses the Python standard library plus the C11 native policy library and GitHub CLI for attestation verification. Its host target is discovered at runtime. That does not imply that every IVHS application has a native build for every host. A package is supported only when its own release workflow builds, tests, publishes and attests the matching target artifact.

The DAK host matrix includes Linux x86_64 and Windows x64 native desktop validation; a macOS arm64 MORA/Qt job is now added in the feature branch. Individual app artifacts remain available only for targets whose publishing workflow has built, smoke-tested and attested the package. The DAK kernel remains outside this user-space ABI. macOS bundles are not Apple-notarized until a publisher configures its Developer ID signing and notarization credentials; GitHub build attestation is separate provenance.

## DAK / MORA launch integration

MORA's native Qt catalog now reads the DAK installed-app registry. It verifies the current version marker, exact repository/target/provenance fields, all file hashes, internal symlink targets and entrypoint containment before showing an installed-app card. Launch remains a separate action: the desktop prompts with version, repository, host target and SHA-256, then launches the verified path through QProcess with an argument array and no shell. Browser panels and downloaded manifests cannot launch host processes.

## Current maturity

- C11 admission library and regression tests: implemented in the feature branch; CI verification pending.
- Per-user host broker, provenance gate, atomic version registry, file verification and rollback: implemented in the feature branch; CI verification pending.
- MORA installed-app discovery, file-hash validation, per-version launch-root resolution and explicit launch prompt: implemented in the feature branch; native desktop CI verification pending.
- Publisher attestations and multi-platform release jobs are being added per application; successful publication remains pending on each project's CI. macOS notarization/signing credentials are not configured.
- DAK kernel user-space package runtime: not implemented; host packages must not be labelled kernel-native.
