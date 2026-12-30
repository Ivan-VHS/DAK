# DAK Universal Bundle Loader v1

## Ownership and languages

This feature is owned by `Ivan-VHS/DAK`. It deliberately follows the checked-in
`.vhs/language-profile.v1.json` and the repository's existing engineering
contracts:

- Reaper (`.rpr`) owns product delivery policy and installer handoff admission.
- C11 owns the bounded native artifact descriptor and compatibility contract.
- Python 3 standard library owns host-side manifest validation, streaming download,
  checksum verification and release-manifest generation.
- Bash is only a small portable command entry point.
- JSON is the versioned contract format; YAML is used only for GitHub Actions.

This slice does not add a second installer. A verified DAK image descriptor may
be passed to the existing `dak_installer_image` contract only after trust,
profile and backend gates pass. The existing installer core remains the owner of
partition planning, explicit destructive consent, backup and transactional
installation.

## Delivery matrix

| Product | Artifact | Target | Loader result |
|---|---|---|---|
| DAK | ISO | PC x86_64 | Download and verify; installation remains gated by the existing installer and a qualified backend |
| DAK ANTHEM | APK | Android arm64-v8a / x86_64 multi-ABI | Download and verify; Android Package Manager owns installation |
| DAK ANTHEM | AAB | Android store publication | Store-only; not sideloadable as a complete APK |
| DAK ANTHEM | PWA archive | Modern browser, including iOS browser | Download and deploy static web assets; Add-to-Home-Screen only, never an iOS replacement OS |

Other devices and architectures are rejected until their target profile,
artifacts, boot chain, drivers, recovery path and test evidence are explicitly
qualified. The word “universal” describes the release-catalogue and download
front-end, not universal firmware compatibility.

## Trust model

A release bundle has an immutable versioned JSON manifest. Every artifact has
an exact HTTPS GitHub Release URL, safe basename, byte size and lowercase
SHA-256 digest. The downloader:

1. Requires an externally supplied SHA-256 pin for the manifest itself.
2. Rejects malformed JSON, UTF-8 BOM, schema drift, duplicate IDs, unsafe names,
   unknown products/platforms, non-HTTPS URLs and unapproved asset hosts.
3. Requires the provenance contract to name this repository, source commit and
   the expected release workflow.
4. Streams artifacts in bounded 1 MiB chunks to a temporary `.part` file.
5. Verifies declared length and SHA-256 before atomically publishing the file.
6. Never runs, mounts, flashes, installs or changes a boot entry.

The manifest's `attestation: required` field is a policy assertion, not proof
that verification has happened. Before download, independently verify the
GitHub build attestation and obtain the manifest's SHA-256 from that trusted
verification channel. Example:

```sh
gh attestation verify dak.install-bundle.v1.json -R Ivan-VHS/DAK
sha256sum dak.install-bundle.v1.json
```

The resulting digest must be supplied as `--manifest-sha256`. A checksum
sidecar fetched from the same untrusted location is not an independent trust
anchor. The C11 contract receives verification outcomes from a trusted caller;
it does not implement cryptographic signature verification itself.

## Commands

Validate a locally obtained, published manifest:

```sh
python3 tools/dak_bundle_loader.py validate \
  --manifest dak.install-bundle.v1.json \
  --manifest-sha256 <trusted-64-character-sha256>
```

Download an Android build:

```sh
python3 tools/dak_bundle_loader.py download \
  --manifest-url https://github.com/Ivan-VHS/DAK/releases/download/<tag>/dak.install-bundle.v1.json \
  --manifest-sha256 <trusted-64-character-sha256> \
  --product DAK_ANTHEM --platform android --architecture arm64-v8a \
  --output ./downloads
```

For an x86_64 Android build, use `--architecture x86_64`. Add `--kind aab`
only when retrieving the store-upload bundle; APK is the default Android choice.
For a DAK ISO, use `--product DAK --platform pc --architecture x86_64`.
For an iOS browser, use `--product DAK_ANTHEM --platform ios --architecture browser`;
the downloaded PWA archive must be deployed to a normal HTTPS web host and opened
in Safari before using Add to Home Screen. It is not an iOS firmware image.
Re-running a download never overwrites an
existing file unless `--overwrite` is explicitly supplied.

Release workflows create manifests from the actual output files:

```sh
python3 tools/dak_bundle_loader.py create-manifest \
  --product DAK_ANTHEM --version 0.4.0 --tag dak-anthem-v0.4.0 \
  --commit "$GITHUB_SHA" \
  --workflow .github/workflows/dak-anthem-release.yml \
  --base-url https://github.com/Ivan-VHS/DAK/releases/download/dak-anthem-v0.4.0/ \
  --artifact apk:android:android-multiabi:app-release.apk \
  --artifact aab:android:android-multiabi:app-release.aab \
  --artifact pwa:web:browser:dak-anthem-pwa.tar.gz \
  --output dak.install-bundle.v1.json
```

## Integration boundaries

- **DAK ISO:** this descriptor is not itself an installer. The existing installer
  validates stable disk IDs, capacity, partition geometry, image identity,
  signature evidence, backup destination, recovery readiness and typed consent.
  The native installer still fails closed if a real platform backend is absent.
- **Android:** APK delivery is separate from APK installation. Installation is
  delegated to Android's package manager and system consent flow. AAB is for
  store distribution.
- **iOS:** DAK ANTHEM is delivered as a browser PWA only. The loader does not
  bypass Apple's boot chain or replace iOS.
- **Mobile OS status:** a PWA or native Android companion is not proof of a
  bootable DAK mobile ROM. A ROM needs a device-specific kernel/HAL/boot chain,
  verified boot, recovery, OTA and physical-device qualification.

## Verification

```sh
python3 -m unittest discover -s tests -p 'test_dak_bundle_loader.py' -v
python3 -m compileall -q tools
bash -n tools/dak-bundle-loader
cc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
  -Iinclude native/installer/bundle_loader.c \
  native/installer/tests/test_bundle_loader.c \
  -o /tmp/dak-bundle-loader-tests
/tmp/dak-bundle-loader-tests
```

The tests are host-side contract tests. They do not qualify a phone, perform a
physical disk write, or prove successful boot on any hardware.
