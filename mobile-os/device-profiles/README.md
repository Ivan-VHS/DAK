# DAK phone device profiles

This is a multi-vendor registry, not a list of devices assumed to work. Each entry is an exact hardware/firmware identity and must validate against [`dak-phone-profile.v1.schema.json`](../../schemas/dak-phone-profile.v1.schema.json).

- P0: companion app/PWA only.
- P1: verified generic Android system image on an eligible Treble device.
- P2: exact device port with validated drivers, recovery and security.
- P3: maintained release with signed updates and rollback.

The registry is intentionally empty until a device has sufficient verified identity and evidence. Empty does not mean a vendor is excluded; it means no model-specific ROM claim has been qualified yet.

Use the profile's exact model and codename, not a marketing-family guess. Record CPU ABI, SoC, board revision, bootloader state, kernel/KMI, vendor module provenance, partition/recovery details and feature-level test evidence. Do not store proprietary firmware blobs unless their licence and provenance explicitly allow it.

Device detection must remain read-only. It may report that a bootloader appears locked or that required evidence is missing, but must not unlock, wipe, flash or modify partitions. Only an exact qualified profile may unlock a guided install workflow; unknown or unsupported devices remain in companion mode.

The support tier is feature-specific. A successful GSI boot does not prove camera, cellular, VoLTE, Wi-Fi, Bluetooth, GNSS, audio, power management or suspend/resume.
