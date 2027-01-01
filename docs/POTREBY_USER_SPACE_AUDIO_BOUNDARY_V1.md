# Potreby user-space audio boundary v1

Potreby soundtrack playback belongs to the game session and DAK user space.
It must not be added to the DAK kernel, boot image, firmware bundle or global
system notification pack.

## Runtime contract

- The Potreby host selects a track only while an actual match is active, using its arena and campaign node. Title, selection, planning, results and gallery remain silent.
- The current Linux host delegates MP3 decoding and output to an external
  `ffplay` process; Potreby itself does not implement a decoder, mixer, DSP
  graph or direct device API.
- The operating system's already-configured user-space audio route owns the
  actual endpoint. No privileged device operation is required.
- `F10` toggles soundtrack playback; `POTREBY_MUSIC=0` starts the game muted.
- Missing media, missing FFmpeg or endpoint failure degrades to silence.

## Isolation and security

The soundtrack cannot request kernel privileges, mutate device configuration,
or grant a filesystem capability. The game host launches the player with a
fixed argument vector rather than a shell command. Media paths are restricted
to manifest-approved filenames and the configured asset directory.

Audio output is not a system-service dependency for boot, login or desktop
availability. Closing Potreby terminates its child playback process.

## Distribution

The six MP3 sources are user-imported assets. Do not place them in the DAK
kernel image or public operating-system release payload while redistribution
rights remain unverified. Keep the game integration optional and fail-silent.