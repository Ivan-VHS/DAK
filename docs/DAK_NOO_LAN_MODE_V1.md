# DAK NOO LAN — offline-first operating profile v1

**Owner:** DAK  
**Policy language:** Reaper  
**Native policy core:** C11, host-testable  
**Desktop surface:** MORA  
**Contract:** `contracts/noo-lan-profile.v1.json`  
**Schema:** `schemas/noo-lan-profile.v1.schema.json`

## Product promise

NOO LAN is not a “no Wi-Fi” switch and not a disconnected version of a cloud desktop. It is an operating profile in which local work remains first-class, remote dependencies are explicit, and internet access cannot silently reappear as a fallback.

The intended user experience is simple: boot DAK, open local apps, create and edit files, run installed tools, use locally available AI models, search the local knowledge base, play installed games and media, build software, restore backups and manage paired local devices without needing WAN access. Operations that genuinely need a remote service are labelled as unavailable or queued locally; the UI never invents a successful remote result.

## Profiles

| Profile | WAN | Local machine services | LAN | Physical radios |
|---|---|---|---|---|
| **NOO LAN** | Denied for IPv4 and IPv6 | Available through approved loopback capabilities | Disabled by default | Remain under device policy |
| **NOO LAN Mesh** | Denied for IPv4 and IPv6 | Available | Only explicitly paired, authenticated peers and granted capabilities | LAN radio may remain enabled |
| **Air Gap** | Denied | Available through approved loopback capabilities | Denied, including previously paired peers | Native device manager must disable network interfaces/radios |
| Connected | Normal DAK network policy | Available | Normal DAK network policy | Normal device policy |

NOO LAN and NOO LAN Mesh are separate policy profiles, not exceptions hidden inside a global “offline” boolean. Air Gap is stricter than either: software route policy alone is not evidence that a radio is physically disabled.

## What must continue to work locally

### System and personal data

- MORA, settings, app launcher, window state, accessibility options and local notifications.
- Files, notes, archives, local search, indexes, recent items, user preferences and recovery snapshots.
- Local account/session unlock, device-bound keys, encryption and credential use that does not require a remote identity provider.
- Installed applications and their complete dependency closures, local package metadata and locally installed drivers.
- Local clocks, reminders and scheduled jobs. A local RTC is authoritative when no trusted local time source exists; time confidence must be visible.

### Workstation and creation

- Reaper toolchain, Pytyliki, OPlague, VentuSample, local compilers, developer tools and offline documentation shipped on the device.
- Audio, image, video and document editing when all required codecs, assets, fonts and models are installed.
- Illidia and locally installed games. Cloud saves and online multiplayer are explicitly unavailable until a trusted peer or WAN path returns.
- Local AI inference through an installed and hardware-compatible model. Model downloads, hosted inference and external API fallback are prohibited while the profile is active.
- Local search over files, docs, source, packages and cached knowledge. Search results show their source and last verified timestamp.

### Devices and nearby collaboration

NOO LAN Mesh can expose local print, media, backup, package mirror and peer-sync services, but only to a paired peer and only for the granted capability. Discovery is opt-in, bounded and visible. A discovered device is not automatically trusted.

## Connectivity and enforcement architecture

The native path is:

`application → capability broker → NOO LAN policy → network service → route/firewall → NIC driver`

The decision is made before a socket or packet is allowed to leave the device. The native provider must classify destinations using trusted interface and route metadata; it must not trust an application-supplied string such as “LAN”.

The policy must cover all paths, not just browser HTTP:

- IPv4 and IPv6, direct IP access, TCP, UDP and QUIC.
- DNS on UDP/TCP 53, DNS-over-TLS, DNS-over-HTTPS and application-defined resolvers.
- Proxy and VPN tunnels, alternate interfaces, tethering, captive portals and fallback routes.
- Multicast and local discovery, which stay disabled unless Mesh mode and the user explicitly enable discovery.
- New, unknown or unclassified destinations, which fail closed.

A local resolver may be loopback or a separately authenticated Mesh peer. Public DNS and silent fallback to a public resolver are denied. A browser service worker is not a substitute for this kernel-owned boundary.

## Offline continuity and local-first services

### Local package foundry

The offline package repository is a signed, versioned snapshot containing package manifests, dependency closure, architecture compatibility, checksums, licenses, driver metadata and rollback metadata. A USB import is first mounted read-only, then validated; no package is installed merely because it was copied to removable media.

A package is installable offline only when its entire dependency closure is present and verified. An incomplete bundle is reported as incomplete rather than triggering a network lookup.

### Local AI and knowledge vault

Mora AI should have a local model catalogue containing model hash, quantization, runtime ABI, supported accelerator, memory budget, license and provenance. Model selection is constrained by the actual machine inventory. No model download is attempted in NOO LAN; if a model is absent or too large, the UI says so and offers a smaller installed model or a non-AI local workflow.

Local semantic search stores embeddings and index metadata on-device. Re-indexing is resumable and budgeted so it cannot starve interactive work or audio deadlines.

### Durable offline outbox

When the user requests an operation that normally needs cloud access, DAK may enqueue a bounded encrypted intent locally. The record includes schema/version, idempotency key, creation time, expiry, user/account scope, required capability and payload hash. It is not considered delivered until the remote service acknowledges it after reconnection. Conflict resolution must be explicit and versioned; no “success” toast is emitted for a merely queued operation.

The outbox is unavailable if durable encrypted storage cannot be guaranteed. In that case DAK rejects the operation before accepting the user's data.

### Paired LAN and merge model

Mesh peers use pinned device identities, mutually authenticated sessions, fresh challenges, explicit user consent and capability-scoped operations. Pairing keys are device identities, not passwords copied into a file. Revocation takes effect locally immediately.

RMSP/CRDT synchronization is the intended merge layer for supported data. The transport and merge provider still need implementation; the policy module here only makes an admission decision. It does not discover peers, encrypt transport or merge records.

### Recovery and software maintenance

Recovery images, boot assets, manifests, package snapshots and rollback slots must be locally available. Every update is signature-verified and checked against an anti-rollback counter before activation. The previous known-good slot remains bootable until the new slot passes its health gate. The same rules apply to driver packs and local AI models.

## Security and privacy rules

1. WAN egress is default-deny for both IP families.
2. LAN access is off unless the selected profile is NOO LAN Mesh and the peer has been explicitly paired.
3. Unknown route classification, malformed policy, missing capability or unavailable policy provider fails closed.
4. Browser/cloud integrations, telemetry, crash upload and update polling do not bypass the profile.
5. User data remains on-device; sync queues are encrypted, bounded and inspectable.
6. Device discovery is off by default. No open guest share, unauthenticated SMB/NFS or anonymous device pairing.
7. Every block is auditable locally: process/app identity, destination class, protocol, rule ID, timestamp source and decision. Audit logs do not leave the device.
8. The Air Gap hardware state is reported separately from the software route state.

## Application contract

Every DAK app should declare:

- `offline_class`: `local_first`, `cached_read_only`, `paired_lan` or `internet_required`.
- Required local services, files, models, codecs, drivers and package IDs.
- Whether it reads or writes the durable outbox.
- Whether any action changes to read-only, queues locally or becomes unavailable without WAN.
- The timestamp and version of any cached external information.

An app is not called offline-ready merely because its window opens. It is offline-ready only when its declared dependency closure is present and its functional acceptance tests pass with WAN physically disconnected.

## Differentiators to build into DAK

- **Offline Readiness Map:** per-app and per-workflow dependency closure, with a clear “works / cached / queued / unavailable” state.
- **NOO LAN Observatory:** live local view of blocked egress, denied DNS, paired peers, outbox size, local cache health and the reason behind each decision.
- **Local Foundry:** signed USB/offline repositories, dependency-complete bundles, reproducible package receipts and safe rollback.
- **Mora Local Intelligence:** local model vault, hardware-aware inference, resumable local indexes and no cloud fallback.
- **Continuity Graph:** local services and workflows remain available when unrelated cloud providers fail; missing dependencies are identified before the user starts a task.
- **Peer Vault:** consent-based device pairing and encrypted LAN transfer with per-capability access, revocation and local audit.
- **One-click Air Gap:** a native device-manager action that takes interfaces down and confirms the hardware/driver state instead of merely hiding Wi-Fi from the UI.

These are product targets, not claims that the features are already shipped.

## Implementation status and honest boundaries

| Layer | State in this change | What it does not prove |
|---|---|---|
| Versioned JSON profile and schema | Added | It does not enforce networking by itself |
| Reaper admission policy and tests | Added as policy-only | It does not create sockets, firewall rules or radio state |
| C11 decision core and host tests | Added as a pure policy library | It is not yet called by a kernel network path |
| MORA browser guard | Added for controlled PWA requests | It cannot control other host processes, raw sockets, all browser navigation paths or physical radios |
| Native network stack / route provider | Not delivered | Kernel egress isolation remains incomplete |
| Kernel capability-to-socket enforcement | Not delivered | App-level policy is not a security boundary until the provider is wired |
| Local package mirror, AI model vault, encrypted peer sync, A/B recovery | Contracts and roadmap only | These services require their own providers and qualification |

The current DAK kernel boot path is still Stage 1. It does not yet start a full userspace, network stack, service supervisor or kernel MORA session. Therefore this commit is a real policy and desktop-shell foundation, not a claim that the current bootable image already provides a complete autonomous operating system.

## Acceptance gates for a complete NOO LAN release

- Cold boot with Ethernet disconnected and Wi-Fi disabled; the local desktop and installed applications remain usable.
- Verify no WAN packet escapes over IPv4 or IPv6, including direct IP, DNS, DoH, DoT, QUIC, proxy and VPN paths.
- Verify there is no public DNS leak and no silent cloud fallback from any built-in app.
- Write data, reboot and recover it; test interrupted writes, storage-full and power-loss behavior.
- Install a signed, dependency-complete package bundle from removable media; reject tampering, missing dependencies and rollback.
- Run installed local AI models within declared CPU/GPU/RAM limits without creating external connections.
- In Mesh mode, accept only pinned, authenticated and consented peers; reject replay, revoked keys and ungranted capabilities.
- In Air Gap, confirm every network interface and radio is down at the native device layer.
- Run the same acceptance suite in QEMU where meaningful and on each supported physical hardware profile.

A release is NOO LAN-ready only when all applicable native gates pass. A browser-shell test alone is insufficient.
