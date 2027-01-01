# BAV Kernel Integration v1

**Product:** BAV (Beelzebub AntiVirus), the single DAK security product  
**Owner:** DAK  
**Status:** IPv4/IPv6 stateless firewall, process-scoped broker, boot VFS open/write guard and bounded file-event ring are linked/boot-initialized; physical NIC bind, DABI64 loader runtime, user IPC and signed intelligence trust provisioning are not release-qualified  
**Target:** DAK Stage 1 x86_64 freestanding kernel

## 1. One BAV, separate execution boundaries

BAV is one product and one security policy inventory, not one process or one privilege domain. Its canonical responsibilities are:

- **Endpoint inspection and operator workbench:** `apps/beelzebub-av` (Java 21). The Quick Scanner, Advanced Multi-Engine path, PE/ZIP inspection, quarantine/restore, selected-folder watcher, reports and Linux host nftables adapter remain user-space capabilities.
- **Kernel security event core:** `foundation/security.c` and `native/kernel/src/security.c`. The freestanding kernel initializes the bounded C11 event/risk engine during early boot. Its current event/risk result is advisory; a live sensor producer and operation-specific enforcement hook are not connected.
- **Kernel firewall policy core:** `kernel/net/firewall.c`, `firewall_control.c`, `firewall_system.c`, `netstack.c`, `udp_sockets.c` and `kernel/security/capability_ledger.c`. The Stage 1 kernel build links these bounded C11 objects and initializes the boot-owned IPv4 policy table. Policy mutation remains behind the Capability Ledger control interface.
- **Repository/source assurance:** Reaper owns the canonical Beelzebul 66-rule read-only repository scanner and 8 Java Guard checks. This is not endpoint malware detection.
- **Application policy and specialist review:** Veelsevul/AppGuard, CareGuard, OPlague Red Sparrow, context tags and honeypot telemetry retain their native adapters and evidence types. None of these signals independently creates a confirmed malware verdict.

There is one product identity and versioned integration inventory, while execution, evidence and privileges remain separated.

## 2. Kernel composition implemented in this increment

The freestanding kernel Makefile now compiles and links:

- the shared native network parser;
- the IPv4 firewall evaluator and bounded fixed-capacity policy table;
- the firewall control and boot-owned singleton providers;
- the UDP socket firewall hooks;
- the Capability Ledger implementation used by the control layer.

Early kernel boot calls `dak_net_firewall_system_init()`. A successful call means that the empty, boot-owned policy table is initialized in the kernel image. The boot log explicitly reports that this is a **policy core only** and that a live NIC datapath is still pending.

The existing CMake firewall regression target continues to test rule validation, ingress/egress decisions, Ethernet/IPv4 frame parsing, UDP socket checks, and capability-gated policy updates. BAV CI now builds the freestanding kernel and executes this targeted native regression suite.

## 3. Driver and packet policy path added

The E1000 runtime now accepts a validated pointer to the boot-owned firewall. Its RX path calls the generic Ethernet filter before invoking the upper-layer receive callback; its TX path filters the outbound Ethernet frame before writing the TX descriptor. The freestanding kernel includes the E1000 and PCI runtime sources, then attaches the singleton firewall to the E1000 runtime after PCI discovery. The generic parser handles IPv4 and a bounded IPv6 profile, and the firewall evaluates IPv4/IPv6 remote addresses plus TCP/UDP/ICMPv6 protocol/port rules. Ethernet ARP is admitted only after strict shape validation so IPv4 neighbour discovery is not accidentally black-holed.

This is driver-level code wiring, not a claim of a live physical interface. The current Stage 1 DMA runtime intentionally has no allocation/remapping provider and disables identity DMA; E1000 probe therefore cannot bind a controller until a qualified IOMMU/DMA provider is installed. The receive polling function also requires a network worker/upper-layer stack. Do not enable unsafe bus mastering or identity DMA to bypass this gate.

The new BAV kernel broker issues process-owned child capabilities through the Capability Ledger. It binds its opaque handle to `(pid, generation)` and keeps the underlying ledger handle in kernel memory. The legacy scheduler now invokes a kernel-owned exit observer that revokes an existing BAV process grant on process exit. The BAV/UI IPC endpoint and trusted BAV-client admission remain pending.

## 4. File hooks and live VFS telemetry

The boot VFS now attaches the BAV file guard before normal task startup. Its open path evaluates the existing file bytes before allocating/returning a descriptor; its write path evaluates the incoming write fragment before changing storage, then records an observation over the complete resulting file. The BAV file guard uses the active signed rule catalogue for SHA-256 and bounded byte-pattern matching. Malicious matches deny the operation; suspicious and indeterminate execution attempts are denied in `PROTECT` mode. The DABI64 process-loader source also invokes the same guard against the complete ELF image before ELF admission.

The DABI64 loader object is compiled as a separate CMake target; it is not yet called by the current Stage 1 scheduler or linked into the Stage 1 kernel ELF. The currently booted VFS remains bounded RAM storage rather than a general persistent filesystem filter. The file guard's fixed-capacity event journal receives successful and denied VFS observations and records a monotonically increasing sequence, PID, operation, path, digest, byte count and verdict. It has no trusted monotonic timestamp yet and is not connected to the generic security risk engine.

## 5. What this does not activate

The following remain release blockers for claims of full system-wide protection:

1. **Qualified physical NIC operation:** E1000 RX and TX now invoke the firewall before handing frames to an upper-layer callback or programming a TX descriptor. PCI runtime and E1000 sources are included in the freestanding build, but the current DMA manager has no IOMMU/remapping or qualified DMA allocation provider; it intentionally refuses unsafe identity DMA, so a physical controller cannot yet bind.
2. **Live network stack:** the existing firewall tests exercise the C policy and UDP socket table; the kernel boot path does not yet attach an operational NIC receive/transmit datapath or a running socket service to that policy.
3. **Protocol coverage:** the frame parser and stateless firewall now cover bounded IPv4/IPv6 TCP, UDP and ICMP/ICMPv6 packets. IPv6 fragments, jumbograms, routing, ESP/AH and unsupported extension chains are rejected. A full TCP socket state machine, connection tracking, reassembly and payload inspection are not implemented.
4. **BAV control transport:** the kernel broker issues and validates opaque process-owned handles bound to authenticated `(pid, generation)` identities; raw ledger handles stay private. The legacy scheduler exit hook revokes an existing process grant. The user-facing BAV/Mora authenticated IPC or DABI64 syscall adapter and trusted app admission are not implemented.
5. **File and execution hooks:** the boot RAM VFS now calls the BAV guard for open/write, and the DABI64 loader source calls it before ELF admission. The DABI64 process loader is not part of the current Stage 1 scheduler image; executable mapping, process-memory, module-load and driver-load hooks are not connected. No persistent filesystem-wide filter is claimed.
6. **Signed bundle activation:** the kernel now has a bounded verifier/activation API that hashes the exact signed payload and delegates publisher signature verification to a configured crypto provider; it rejects activation when that provider is absent, the key is untrusted, signature/digest fails, the bundle expires or the anti-rollback floor is exceeded. However, the `.bav` parser-to-signed-payload field binding, a production Ed25519 provider, pinned publisher trust store, revocation and persistent anti-rollback storage are not provisioned. The API is fail-closed and does not constitute a production update channel.

No boot log, policy manifest, successful unit test or UI status may claim those capabilities are active.

## 4. Evidence and verdict isolation

BAV keeps the following channels separate:

| Evidence channel | Authority | It must not be interpreted as |
|---|---|---|
| Endpoint file scan | DAK BAV scanner and verified malware intelligence | A repository scan or a universal clean certificate |
| Kernel event/risk | Authenticated native sensor event and C11 evaluator | A malware signature or an action already enforced |
| Network policy | Kernel firewall rule evaluator and an attached datapath | Deep-packet inspection or whole-device isolation |
| Repository assurance | Reaper / Beelzebul | Endpoint antivirus |
| AppGuard / CareGuard | The application's actually wired policy boundary | A malware verdict from a registry entry |
| Red Sparrow / context classifier | Manual-review and descriptive metadata | Malware evidence |
| Honeypot events | Loopback-only decoy telemetry | Proof of host compromise |

Unknown, malformed, stale, unavailable or incomplete evidence remains unknown/review. A heuristic or context label never becomes confirmed malware by itself. Quarantine remains explicit, reversible and separately authorized.

## 5. Build and verification

From the repository root:

```sh
make -C native/kernel clean all
cmake -S . -B build/bav-native -DBUILD_TESTING=ON
cmake --build build/bav-native --target dak_kernel_net_firewall_tests
ctest --test-dir build/bav-native --output-on-failure -R '^dak-kernel-net-firewall$'
./apps/beelzebub-av/test.sh
```

BAV CI performs the freestanding kernel link, verifies that the linked image contains the boot-owned firewall initialization symbol, and runs the targeted native firewall regression. Separate jobs continue to run the Java endpoint engine and repository assurance tests.

A passing hosted C test proves only the tested C code path. A successful kernel link proves that the objects are present in the image; it does not prove a physical NIC, TCP/IPv6 path, file filter or BAV IPC broker is running.

## 6. Release gates

BAV remains a preview / release candidate until all of these have evidence:

- [x] One DAK-owned component inventory and one BAV product identity.
- [x] Endpoint scanner and specialist components mapped without duplicating their implementations.
- [x] Native kernel security event/risk core initialized during boot (advisory only).
- [x] IPv4 firewall policy/control objects linked into the freestanding kernel image and initialized at boot.
- [x] Native firewall regression added to the BAV release workflow.
- [x] E1000 RX/TX source gates attached to the BAV firewall; hardware binding remains blocked by the fail-closed DMA provider gate.
- [x] Bounded IPv6 TCP/UDP/ICMPv6 parser and stateless firewall rules with regression tests.
- [x] Process-owned kernel firewall broker with PID/generation checks, process-exit revoke observer and regression tests; user IPC endpoint pending.
- [x] Boot VFS open/write admission hooks use the BAV file guard; DABI64 ELF loader source contains a pre-inspection execute gate.
- [x] Bounded kernel file-event ring attached to VFS observations; generic risk engine timestamp bridge pending.
- [x] Bounded signed `.bav` verifier API and fail-closed activation contract; production signature trust provisioning and persistent anti-rollback pending.
- [ ] qualified IOMMU/DMA provider plus NIC RX/TX poll worker and upper-layer callback exercised in QEMU and on a target profile.
- [ ] authenticated BAV-to-kernel IPC/DABI64 system call endpoint, trusted client admission and process-bound handle issuance tests.
- [ ] TCP/IPv6 policy path and explicit protocol maturity tests, or a clearly constrained supported-network profile.
- [ ] integrate the DABI64 user-process loader into the Stage 1 scheduler image and qualify executable mapping/process-memory/module/driver hooks.
- [ ] kernel-side canonical `.bav` field parser bound to the exact signed bytes, real Ed25519 provider, pinned publisher trust store, revocation and persistent anti-rollback activation tests.
- [ ] target-specific boot, fault-injection, resource-bound and independent security review.
- [ ] signed, reproducible release artifacts and SBOM with verified provenance.

Until the unchecked gates are met, publish only a clearly labelled preview. Do not call the whole OS antivirus production-ready, and do not describe a policy-core initialization as active traffic/file blocking.
