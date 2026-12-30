# Duck

<p align="center"><strong>DUCK OS / MORA DESKTOP / NATIVE PLATFORM</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027</sub></p>

## 1. 🜏 ONTOLOGICAL CONTRACT

Duck is the operating-system project in the DAK repository: a native platform whose kernel, system ABI, user-space services, and Mora desktop shell are deliberately separate architectural layers.

## 2. ⚔️ SOVEREIGNTY DECLARATION

Duck's target is local, native execution. Boot firmware, toolchains, device support, and selected host facilities remain explicit platform dependencies. The repository also federates upstream source trees; that does not make those upstream applications native kernel modules. DAK is the repository identifier; Duck is the OS name.

## 3. 🩸 BLOOD PACT SPEC

- Keep kernel, ABI, user-space services, and desktop shell separated.
- Privileged operations require an explicit authority boundary.
- Source federation must preserve upstream identity and license metadata.
- Emulator evidence is not physical-hardware evidence.
- Mora remains the unified desktop entry point.

- On-demand user-space capability completion with explicit authority checks and rollback.
- Boot, kernel, memory, and system-service foundations.
- One 22-domain [Sovereign System Layer](docs/SOVEREIGN_SYSTEM_LAYER_2027.md), validated by Reaper IR and a freestanding C11 contract in the bootable Stage 1 image.
- Native interfaces and versioned platform contracts.
- Mora desktop shell and application surfaces.
- Eight complete upstream source trees materialized as ordinary tracked files directly in DAK, including hidden tracked modules, CI workflows, tests, documentation and assets.

Current: kernel/boot foundations, native platform contracts, and Mora desktop direction. Next: reproducible target images, hardened user-space capability boundaries, and tested device paths. Ω: an independently bootable Duck system with a coherent native application platform; each target requires its own evidence.

## 5. ⚙️ BOOTSTRAP CHAIN

The repository uses the toolchain appropriate to each subsystem. Federation is operated by `tools/federate_repositories.py`; kernel and boot builds are target-specific. No single C89 seed or universal one-command production image is claimed.

~~~sh
make duck-os
~~~

## 6. 🛡️ THREAT MODEL MATRIX

| Threat surface | Control / response | Limit |
|---|---|---|
| Privileged operation abuse | Keep authority checks explicit and operation scope bounded. | Host-side tests do not certify a booted kernel. |
| Upstream source drift | Record upstream commit and inventory in federation metadata. | Synchronization does not transfer third-party ownership. |
| Wrong boot target / firmware mode | Record target profile, firmware assumptions, and image revision. | Emulator success is not physical-device certification. |

## 7. 📐 CONFORMANCE VECTORS

Use federation sync/status tests and subsystem-specific build/test routes. Validate target architecture, firmware mode, and exact image revision. Do not claim a physical boot unless that target was actually boot-tested.

~~~sh
python tools/federate_repositories.py sync
python tools/federate_repositories.py status --json
python -m unittest tests.test_repository_federation -v
~~~

The command path is a verification route, not a blanket pass-rate promise. Current CI evidence belongs to the exact commit.

## 8. 🗣️ ERROR DIALECT

**Architecture:** [DAK Sovereign 2027 integration standard](docs/DAK_SOVEREIGN_2027_INTEGRATION.md) · [Sovereign System Layer](docs/SOVEREIGN_SYSTEM_LAYER_2027.md) · [System architecture](ARCHITECTURE.md)

**Engineering workbench:** [C17 upgrade epoch harness](src/dak_upgrade/README.md) · portable rollback-core tests; Windows adds the Win32 visual harness.


DAK is under active development. Boot, kernel, desktop and host-run components have different maturity levels; supported hardware and completed boot paths are documented per target, not implied by the presence of source code. A source tree being present in DAK does not by itself make its project a kernel feature or prove runtime integration.

Preserve subsystem, operation, input context, native error details, and recovery steps. Do not invent a unified numeric code registry where one is not published.

## DAK platform-federation contracts

Duck exposes native, versioned platform contracts; DABI and subsystem interfaces must be treated as explicit ABI boundaries. Mora consumes user-space/application contracts. Federation manifest `federation/repositories.v4.json` records source identities, not a unified runtime ABI.

## 10. ⏳ TEMPORAL ANCHOR

- **Anchor date:** 2026-12-28
- **Baseline commit:** `5c09a29fce3d55ebe8611d750870b4ac0832b102`
- **Git tree object:** `d9f8f284b366ba8bbdb418744e98633703f90cff`
- **Digest semantics:** native Git object ID; not SHA-3 or a release signature.

Git commit and tree IDs below identify the exact baseline used for this rewrite. They are native Git object identifiers, not a fabricated SHA-3 digest or proof of a signed release.

## 11. 🎭 AESTHETIC ARCHETYPE

Dark Architect / Mora Signal: black, white, and restrained yellow as the product palette; hard grid, low visual noise, direct launch surfaces, and clear privilege state. The Sovereign README is editorial, not a mandate to recolor every application.

## 12. 🔄 ECOSYSTEM SYMBIOSIS

The source portfolio federates Pytyliki, Reaper, OPlague, VentuSample, Kaskad, SAM, Potreby, and DIND as tracked source trees. Kungen is excluded. Reaper and other projects remain user-space applications unless a real native port proves otherwise.

## 13. 🪦 ANTI-PATTERNS GRAVEYARD

No DAK-as-OS naming. No silent privilege escalation. No submodule pointers in the documented source-portfolio model. No assumption that a federated source tree is a kernel feature. No emulator screenshot presented as physical boot evidence.

## 14. 📜 LICENSE AS COVENANT

No general reuse license is granted for original repository content. Rights remain with the relevant rights holders. Third-party components retain their own licenses and notices. Do not copy, modify, publish, or redistribute original content without separate written permission from the rights holder.

## 15. ✍️ AUTHORIAL SIGNATURE

Repository owner / maintainer handle: `Ivan-VHS`. No personal GPG fingerprint is asserted. Verify signed commits through GitHub metadata.

**Maintainer seal:** Ivan-VHS · DAK · Sovereign Edition 2027

---

<p align="center"><sub>Cold clarity. Explicit boundaries. Verifiable claims.</sub></p>
