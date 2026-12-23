# DAK ANTHEM OS image CI

## Scope and current state

.github/workflows/os-images.yml validates target profiles, tests host-verifiable mobile OS contracts, builds enabled device profiles, and publishes only protected production releases. It does not call a device-flashing service, write to USB devices or infer support from an SoC family.

The current matrix deliberately contains one blocked reference placeholder and zero enabled phone targets. The repository has C11 host contracts and a Linux IPC protocol core, but no selected phone, phone kernel/device tree, vendor HAL/firmware bundle, device partition map, AVB key relationship or tested physical recovery path. Consequently, the first CI run validates and tests source/contracts; the image build job is skipped. This is an intentional safety state, not a successful phone-image build.

## Runner contract

Register an **ephemeral repository-level self-hosted Linux x86_64 runner** with labels:

- self-hosted
- linux
- x64
- dak-os-ci

The runner image must be provisioned with exactly the versions in devices/toolchain.lock.json: Python, CMake, GCC, Ninja and GitHub CLI. scripts/verify_toolchain.py rejects version drift and records the resolved executable path and SHA-256 for each tool. Every target's BUILD_PROVENANCE.json includes that evidence, the toolchain-lock checksum and the pinned action commits. The runner service must be at least 2.327.1 for the pinned Node 24 actions. Use the runner's --ephemeral registration mode or an equivalent one-job disposable runner, and destroy the workspace after each job.

Do not attach test phones, production signing tokens, OEM service credentials or personal storage to CI runners. Build jobs must be isolated from unrelated jobs. Repository pull requests execute repository code, so a persistent shared runner is not an acceptable substitute for the ephemeral runner contract.

No container image is used by this workflow, so there is no container digest to pin. Tool versions and action commit SHAs are locked; executable hashes are captured in build provenance. If the runner is later containerized, its base/runner image must be pinned by immutable digest before that execution mode is enabled.

## Matrix contract

devices/matrix.yaml is JSON-compatible YAML 1.2. This keeps validation standard-library-only and avoids a floating YAML parser dependency. The matching strict schema is devices/matrix.schema.json.

To enable a device profile, provide exact manufacturer/model/codename/SoC/board revision, boot chain and official unlock policy, sourced partition table and aligned non-overlapping byte ranges, image formats, required blob paths and SHA-256 sums, parseable hashed XML/JSON manifests, AVB and rollback policy, production signing key identifier, all flash prerequisites, a repository-local builder and a complete expected-output list. Required files are verified before any target build starts. Unknown or unlisted devices stay blocked.

The builder interface is deliberately narrow. A profile's build.entrypoint must be a repository-relative Python or shell script that accepts --target-id and --output-dir. It receives DAK_TARGET_ID, DAK_TARGET_OUTPUT_DIR, DAK_TARGET_PROFILE_SHA256 and DAK_SOURCE_COMMIT in its environment. The workflow also provides DAK_TOOLCHAIN_EVIDENCE, a SHA-256-verified evidence file emitted by scripts/verify_toolchain.py. Expected output paths are relative to the declared output directory. The orchestrator verifies every expected output, writes BUILD_PROVENANCE.json and SHA256SUMS, and adds FLASHING_DISABLED.txt to any non-flashable development output.

No generic builder is supplied because the repository does not yet contain a qualified phone kernel/device tree or image packer. Enabling the placeholder or inventing a generic fastboot profile is prohibited.

## Verification commands

Run from the repository root:

    python3 scripts/verify_toolchain.py --write-evidence /tmp/dak-os-toolchain-evidence.json
    python3 -m compileall -q scripts tests/test_validate_targets.py
    python3 -m unittest discover -s tests -p 'test_validate_targets.py' -v
    python3 scripts/validate_targets.py --matrix devices/matrix.yaml --schema devices/matrix.schema.json --write-matrix /tmp/dak-os-target-matrix.json
    cmake -S mobile-os/native -B build/mobile-os-native -DCMAKE_BUILD_TYPE=Release -DDAK_MOBILE_POLICY_BUILD_TESTS=ON
    cmake --build build/mobile-os-native --parallel 2
    ctest --test-dir build/mobile-os-native --output-on-failure
    cmake -S mobile-dak/os -B build/anthem-linux-os -DCMAKE_BUILD_TYPE=Release -DDAK_ANTHEM_OS_BUILD_TESTS=ON
    cmake --build build/anthem-linux-os --parallel 2
    ctest --test-dir build/anthem-linux-os --output-on-failure

The workflow additionally runs ASan/UBSan on mobile-os/native. A target build is only dispatched for entries with enabled: true after the complete validation job succeeds.

## Release protection

A production release is eligible only for a pushed tag matching dak-anthem-os-v*, after the repository tag ruleset permits the tag and the dak-anthem-os-release environment has required reviewers configured. The publish job independently verifies every downloaded provenance file, production signing policy and checksum before creating a GitHub Release.

Repository administrators must configure both controls in GitHub settings:

1. Create a tag ruleset restricting dak-anthem-os-v* creation to authorized maintainers and requiring the appropriate review process.
2. Create environment dak-anthem-os-release, restrict deployment to those protected tags, and require designated reviewers.

The workflow's environment declaration alone does not create reviewer approvals; the environment must be configured in repository settings. Do not put signing keys in GitHub variables, cache, artifacts or repository files. Signing is expected to remain under OEM or protected external-HSM custody; only a non-secret key identifier belongs in the matrix. A target-specific signing and signature-verification adapter is a pre-enable requirement; the current placeholder cannot produce or publish signed phone images.
