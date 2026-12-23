# DAK ANTHEM installation safety

## Scope and current status

This document is a safety gate, not a universal flashing guide. DAK ANTHEM has no currently qualified physical phone target. The committed device matrix therefore keeps its reference placeholder disabled. There are no supported phone installation commands, no universal phone image and no permission to write to an arbitrary handset.

Only a device profile explicitly listed in devices/matrix.yaml may be considered. Compatibility is exact-model and board-revision specific; matching only an SoC family, Android version, CPU architecture or product name is insufficient.

## Bootloader unlock and warranty risks

- Unlock only through the OEM's documented process for the exact model and region.
- Bootloader unlocking commonly triggers a full user-data wipe. Assume photos, application data, encryption keys and authentication state will be lost unless a verified backup exists.
- Some OEMs disable unlocking, restrict it by region/carrier, or invalidate warranty/support. Read the current OEM policy before proceeding.
- Do not use undocumented unlock exploits, leaked OEM credentials, test-point procedures or service-token workarounds.
- Do not attempt an unlock until the profile records the exact model/codename, unlock policy, tested recovery path and an explicit operator acknowledgement.

## Data-loss controls

Before an authorized device installation, the operator must:

1. Make a complete backup using a method supported by the OEM and verify that the backup can be restored.
2. Export authenticator recovery codes and confirm access to account credentials without relying on the target phone.
3. Verify the device can enter its documented recovery/download mode and that the host can detect it without changing partitions.
4. Confirm battery state, cable, host stability and the exact device revision.
5. Read the complete device-specific procedure and review every named partition before approving an installation.

A successful copy operation does not prove that application data, encryption metadata or user files are recoverable.

## AVB, verified boot and anti-rollback

- Android Verified Boot (AVB) authenticates boot-chain and partition metadata. A production profile must identify the trust chain, signing policy, key identifier and rollback-index policy.
- Never disable verification or lower rollback protection to force an image to boot.
- Rollback indexes may be stored in tamper-resistant device state. An image accepted by one bootloader state may be rejected after an index advances.
- Do not downgrade bootloader, radio, firmware or system components unless the OEM explicitly documents that transition for the exact device.
- Production device artifacts require OEM-managed signing or protected external-HSM signing. Private keys and OEM tokens must never enter the repository, CI cache, runner workspace, logs or uploaded artifacts.
- Unsigned development artifacts must be marked NOT FLASHABLE and cannot pass the release gate.

A matrix entry that lacks verified AVB/rollback compatibility, a production signing policy, a sourced partition map or recovery evidence remains disabled.

## Recovery and stop conditions

Recovery is device-specific. The matrix must document the verified fallback before the target can be enabled:

- **Fastboot / bootloader mode:** use only the official commands and image names documented for that exact model and bootloader state. Do not assume that partition names or slot semantics transfer between devices.
- **OEM download / rescue mode:** use the manufacturer's supported recovery utility and signed service package for the exact device/region. This may be the only supported path on some models.
- **EDL / emergency service mode:** treat as an OEM-authorized service path, not a generic consumer recovery mechanism. Do not use leaked firehose programmers, unauthorized loaders or arbitrary raw partition writers.
- **Vendor service center:** use this route when the device cannot enter its documented recovery mode, when secure boot state is uncertain, or when the required signed recovery package is unavailable.

Stop immediately if the codename/board revision differs, the partition map is uncertain, a required blob checksum fails, the bootloader reports an AVB/rollback error, the device disconnects during a write, or the recovery package is not verified. Do not repeatedly retry with alternate images.

Never use generic dd, guessed fastboot flash partition names, cross-device firmware bundles or unreviewed scripts against a phone. The CI workflow does not flash devices and does not discover connected device serial numbers.

## Release checklist

A device installation release requires all of the following to be verified for the exact matrix target:

- OEM/model/codename/SoC/board revision recorded and allowlisted.
- Boot chain, unlock policy and installation method documented.
- Partition table source, offsets, sizes, alignment and slot mapping verified against the target.
- Every required firmware/vendor blob present and SHA-256 verified.
- Manifest XML/JSON parsed and checksummed.
- AVB, signing custody and anti-rollback index verified.
- Bootloader unlock and data backup prerequisites acknowledged by the operator.
- Recovery method tested on the same supported hardware revision.
- Reproducible build, host tests, physical smoke tests, provenance and artifact checksums attached to the release.
- Protected tag and required release-environment approval completed.

Passing CI does not guarantee that a phone is safe to flash. It proves only the checks executed for the specific profile and commit.
