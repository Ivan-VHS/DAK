# DAK Retro Runtime v1

**Status:** native host-testable C17 contract core; emulator CPU/device implementations and Mora launch integration are pending.
**Owner:** DAK
**UI owner:** Mora / Illidia
**Policy owner:** Reaper
**Native mechanism/toolchain:** Pytyliki and DAK C17 runtime components

## Goal
DAK Retro is the single emulation platform for classic consoles, handhelds, arcade boards and legacy computers. It is integrated into Illidia's library and Mora's controller-first interface. It does not replace the general-purpose DAK Game Engine.

## Runtime boundaries
- Reaper owns policy decisions, session profiles, compatibility selection and lifecycle intent.
- DAK owns the stable public ABI, core manifest, session records, input/frame/audio/save-state envelopes and tests.
- Pytyliki owns privileged CPU, memory, timing, HID, audio and device mechanisms.
- Emulator cores own exact machine behavior: CPU instruction semantics, memory maps, timers, video chips, audio chips, controllers and media formats.
- Mora owns presentation and interaction; Illidia owns catalogue, content identity, metadata and launch orchestration.

No emulator core may perform direct privileged I/O. Device access is mediated by DAK services. A core is not loaded merely because a file has a matching extension: manifests, ABI, provenance, license, digest and capability bounds are checked first.

## v1 host contract
The first implementation provides:
- versioned C ABI and core descriptor validation;
- enumerated platform identities for classic 8/16/32/64-bit, handheld, arcade and computer targets;
- explicit session lifecycle (ready, running, paused, stopped);
- monotonic input sequence validation;
- bounded video frame metadata and pixel-buffer validation;
- bounded PCM audio block validation;
- versioned save-state metadata envelope;
- CTest contract suite.

This increment does **not** contain a working NES/SNES/PlayStation CPU emulator, dynamic third-party core loader, ROM/BIOS distributor, full save-state serializer, live HID provider, audio device driver, Vulkan renderer or Mora gameplay panel. These are separate gates and must not be inferred from the ABI.

## Core data flow
\`\`\`text
Illidia library entry -> verified local content + user-selected core
 -> Reaper session policy -> DAK Retro ABI -> isolated emulator core
 -> CPU / memory / device model
 -> frame buffer -> Mora compositor
 -> PCM block -> DAK audio graph
 -> input events <- DAK HID service
 -> save-state envelope -> per-game storage
\`\`\`

The ABI is host-testable and allocation-free at the contract boundary. A future plugin host must use an explicit allowlist, per-core sandbox, capability grants and bounded IPC. No arbitrary dynamic library loading is part of v1.

## Initial platform matrix
| Family | Systems represented in ABI | Qualification target |
|---|---|---|
| 8-bit | Atari 2600, NES, Master System, Game Boy, ZX Spectrum, Commodore 64 | First core wave |
| 16-bit | PC Engine, Mega Drive, Super Nintendo, Game Gear, Game Boy Advance | Second core wave |
| 32-bit | PlayStation, Sega Saturn | Third core wave |
| 64-bit | Nintendo 64, Dreamcast | Later 3D qualification |
| Arcade | Arcade board families | Per-board core and ROM-set qualification |
| Legacy PC | DOS | CPU, BIOS, device and filesystem profile qualification |
| Portable advanced | PSP | Later performance and compatibility qualification |

A system identifier means only that the ABI can represent it. It is not a claim that a compatible core is shipped or tested.

## Security and licensing
- ROM and BIOS files are user-provided or obtained from authorized sources.
- DAK does not bundle copyrighted firmware or commercial game images without redistribution rights.
- Core provenance records include source, exact license and SHA-256 content digest.
- No DRM or anti-cheat bypass is permitted.
- Untrusted images and save states require strict size and range limits.
- Save-state metadata is distinct from the actual core-specific serialized payload.

## Build and verification
\`\`\`sh
cmake -S . -B build/dak-retro -DBUILD_TESTING=ON
cmake --build build/dak-retro --parallel
ctest --test-dir build/dak-retro --output-on-failure -R dak-retro
\`\`\`
The contract suite verifies descriptor rejection, ABI mismatch, session transitions, duplicate input rejection, frame bounds, monotonic frame numbering and audio sample-count validation. It does not qualify emulation accuracy or performance.

## Next gates
1. Define sandboxed core host and libretro-compatible adapter boundary after upstream license review.
2. Integrate one 8-bit core with cycle/timing/audio/video conformance tests.
3. Add ROM/BIOS provenance and content-library preflight in Illidia.
4. Add native Mora gameplay window, controller navigation and settings.
5. Add save-state serialization, screenshot and rewind only after core-level validation.
6. Expand the platform matrix through reproducible per-title and per-system qualification.
