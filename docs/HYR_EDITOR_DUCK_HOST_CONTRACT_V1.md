# Duck host contract for HopeYouRise Studio v1

**Task:** 2027-01-01-hyr-zig-native-profile  
**Host owner:** Duck (DAK)  
**Engine owner:** HopeYouRise / HYR C17  
**Editor owner:** HopeYouRise Studio, C# / Avalonia

## Purpose and current boundary

The first editor shell uses Avalonia's desktop storage and surface providers. HYR receives caller-owned pixel buffers and bounded scene byte buffers. This contract defines a future Duck host adapter; it does not claim that the current editor already uses Duck services.

Duck is a user-space host provider. The C17 engine must not call kernel APIs, enumerate devices, open paths, create native windows or request privileges.

## Host capabilities

A qualified provider may expose versioned handles for:

- desktop session and application lifecycle;
- monotonic clock and frame-pacing requests;
- keyboard, pointer and controller input snapshots;
- window and presentation-surface lifecycle;
- bounded scene/document file pickers and stream reads/writes;
- clipboard, drag-and-drop and accessibility metadata;
- explicit device capability discovery and audio-output stream handoff.

Each capability is individually optional. The editor must continue to support the CPU reference viewport if an optional GPU surface is unavailable.

## Surface contract

A surface lease includes ABI version, structure size, width, height, pixel format, row pitch, capacity, generation and a release callback owned by Duck. HYR writes only to the caller-provided buffer while the lease is valid. A resize invalidates the prior generation; stale surface handles are rejected.

A future GPU surface provider must add explicit device/resource lifetime, synchronization, resize and device-loss recovery. A device name or API loader is not proof of a qualified presentation backend.

## Storage and scene documents

Duck may provide user-approved open/save streams to the C# editor. The C17 bridge continues to receive byte buffers and a length. It does not accept arbitrary path strings. Input sizes are bounded, scene decode is transactional and a successful document replacement rotates the HYR world identity.

## Failure behavior

- Session revoked: stop host input and release surface lease; retain scene bytes.
- Surface lost: switch to a safe CPU surface or pause presentation without mutating world state.
- File picker cancelled: leave the current scene unchanged.
- Stream truncated or oversized: reject the document and preserve the current world.
- Clock discontinuity: reset presentation pacing; never silently rewrite deterministic simulation history.

## Acceptance

A Duck adapter is accepted only with a versioned C ABI, explicit capability ownership, stale-handle checks, permission-denial tests, surface-loss recovery tests and a reproducible desktop target. No kernel coupling is permitted.
