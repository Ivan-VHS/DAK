# BAV Kernel Integration v1

**Product:** BAV (Beelzebub AntiVirus), the single DAK security product  
**Owner:** DAK  
**Status:** IPv4/IPv6 stateless packet policy and process-scoped broker linked and boot-initialized; hardware NIC binding, user IPC and file/execute enforcement are not release-qualified  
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

The new BAV kernel broker issues process-owned child capabilities through the Capability Ledger. It binds its opaque handle to `(pid, generation)` and keeps the underlying ledger handle in kernel memory. The boot initializes the broker root authority; the BAV/UI IPC endpoint and automatic process-exit revocation hook remain pending.

## 4. What this does not activate

The following remain release blockers for claims of full system-wide protection:

1. **Qualified physical NIC operation:** E1000 RX and TX now invoke the firewall before handing frames to an upper-layer callback or programming a TX descriptor. PCI runtime and E1000 sources are included in the freestanding build, but the current DMA manager has no IOMMU/remapping or qualified DMA allocation provider; it intentionally refuses unsafe identity DMA, so a physical controller cannot yet bind.
2. **Live network stack:** the existing firewall tests exercise the C policy and UDP socket table; the kernel boot path does not yet attach an operational NIC receive/transmit datapath or a running socket service to that policy.
3. **Protocol coverage:** the frame parser and stateless firewall now cover bounded IPv4/IPv6 TCP, UDP and ICMP/ICMPv6 packets. IPv6 fragments, jumbograms, routing, ESP/AH and unsupported extension chains are rejected. A full TCP socket state machine, connection tracking, reassembly and payload inspection are not implemented.
4. **BAV control transport:** the kernel broker now issues and validates opaque process-owned handles bound to authenticated `(pid, generation)` identities; raw ledger handles stay private. The user-facing BAV/Mora authenticated IPC or DABI64 syscall adapter is not implemented, and the process manager does not yet revoke all mappings automatically on exit.
5. **File and execution hooks:** the Java scanner still does not intercept kernel file opens, writes, executable mappings, process creation, module loads or driver loads. The user-process ELF loader and VFS admission path still need an active kernel adapter and a trusted scanner provider. No such live hook is claimed.
6. **Signed bundle activation:** the `.bav` JSON schema is a format contract, not a signature verifier or activation service. The advanced scanner's detached Ed25519 hash-feed verification is a separate user-provisioned path; it does not activate arbitrary `.bav` bundles or provision a publisher trust store.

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
- [x] Process-owned kernel firewall broker with PID/generation checks and revocation tests; user IPC endpoint pending.
- [ ] qualified IOMMU/DMA provider plus NIC RX/TX poll worker and upper-layer callback exercised in QEMU and on a target profile.
- [ ] authenticated BAV-to-kernel IPC broker with process-owned capability handles and recovery tests.
- [ ] TCP/IPv6 policy path and explicit protocol maturity tests, or a clearly constrained supported-network profile.
- [ ] qualified kernel file/execute hooks and trusted scanner/sensor integration before claiming on-access antivirus.
- [ ] signed `.bav` bundle verifier, pinned publisher trust store, revocation and anti-rollback activation tests.
- [ ] target-specific boot, fault-injection, resource-bound and independent security review.
- [ ] signed, reproducible release artifacts and SBOM with verified provenance.

Until the unchecked gates are met, publish only a clearly labelled preview. Do not call the whole OS antivirus production-ready, and do not describe a policy-core initialization as active traffic/file blocking.
