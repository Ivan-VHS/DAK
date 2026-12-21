# Copyright and source-provenance audit — DAK

**Audit date:** 2026-12-18  
**Scope:** current `main` tree at PR creation; 3,342 tracked paths.  
**Repository policy:** the root `LICENSE` states that no general reuse license is granted for original DAK material. This PR does not change that policy or add SPDX headers to unrelated files.

## Findings and actions

### Removed copied external source

| Material | Provenance / terms found | Action in this PR |
|---|---|---|
| `third_party/limine-protocol/limine.h` | Limine protocol header, pinned to upstream commit `877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157`, SPDX 0BSD, reproduced unchanged | Removed the full copied header. Replaced it with a minimized ABI declaration in `include/duck/limine_abi.h`; protocol identifiers/layouts remain a reduced, attributed 0BSD-compatible interface subset, recorded in `docs/THIRD_PARTY_NOTICES.md`. |
| `native/kernel/include/limine.h` | Second copy of the Limine protocol header, retaining Mintsuki/contributors notice and 0BSD terms | Removed; native prototype now consumes the DuckOS ABI declaration. |
| `apps/beelzebub-av/upstream/beelzebub-v3/0001-bav-event-forwarder.patch` | Patch against `beelzebub-labs/beelzebub` at the recorded base commit. Upstream LICENSE at that commit is GNU GPL-3.0; patch hunks include upstream source context and edits. | Removed the patch rather than redistributing a derivative patch in this repository. Replaced its README with an integration boundary and licensing note. |

### Internal materials retained

- Git submodules under `ecosystem/` and `federation/` point to sibling repositories owned by `Ivan-VHS`; they are internal project integrations, not third-party imports.
- `projects/{oplague,pytyliki,reaper,ventusample}/` and `native/reaper/` contain internal project snapshots with their originating repository license records. Their provenance files remain.
- `mobile-dak/native/third_party/pytyliki-k3/` is a bounded internal Kaskad/Pytyliki port with its Apache-2.0 notice retained.
- No third-party photo, font, music or sound-file payload was identified by the tracked-path inventory.

### External dependency intentionally retained

The Stage 1 image still downloads Limine bootloader binary v12.11.1 at build time and verifies SHA-256
`493312624a0a7a3afadcf8e9993f5418a87258d6b54f9d7ebb914037fe089220`. Its COPYING text is bundled into the generated ISO. This is an explicit build-time bootloader dependency, not project-authored code. It remains because the current boot chain targets the Limine protocol; this PR removes copied protocol header sources, not the external bootloader itself.

## License and risk notes

- DAK's root license does not grant general reuse rights for original DAK content. Do not infer permissions from sibling-project licenses.
- The new header is not represented as wholly original: its required request identifiers and ABI field layouts follow the published Limine protocol under the recorded 0BSD provenance. It removes the full upstream header, implementation-independent sections not used by DAK, and upstream explanatory text. DuckOS-specific include structure, comments and compile-time layout assertions are project-maintained.
- The Beelzebub patch has been removed. A future integration should be implemented as an independent adapter against a documented/public boundary and reviewed against the upstream license before distribution.
- The full Limine binary remains an external build dependency; the protocol ABI declaration is still attributable to the upstream interface. This is a repository-tree provenance audit, not a legal opinion or a similarity scan of every historical commit, binary, remote dependency or external website.

## Verification to run

- `bash -n boot/build-iso.sh`
- Run the Stage 1 ISO build and BIOS/UEFI QEMU checks from `.github/workflows/boot-image.yml`.
- Confirm that no source file includes `<limine.h>` or `"limine.h"` and no tracked path references the removed patch/header locations.
