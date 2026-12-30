# BAV Kernel Integration v1

**Product:** BAV (Beelzebub AntiVirus), the single DAK security product  
**Owner:** DAK  
**Status:** kernel-resident policy core linked and boot-initialized; live file and network enforcement are not release-qualified  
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

## 3. What this does not activate

The following remain release blockers for claims of full system-wide protection:

1. **NIC-to-firewall wiring:** the e1000 source contains RX polling and TX helpers, but it is not in the freestanding `native/kernel/Makefile` source list and its receive callback is not wired to `dak_net_firewall_filter_frame()`.
2. **Live network stack:** the existing firewall tests exercise the C policy and UDP socket table; the kernel boot path does not yet attach an operational NIC receive/transmit datapath or a running socket service to that policy.
3. **Protocol coverage:** the current native evaluator is bounded to Ethernet/IPv4 and the exercised UDP path. TCP, IPv6, connection tracking and payload inspection are not qualified.
4. **BAV control broker:** the firewall control API expects an authenticated kernel principal and a process-owned capability handle. The BAV desktop has no authenticated IPC bridge that maps a user process to that handle.
5. **File and execution hooks:** the Java scanner does not intercept kernel file opens, writes, executable mappings, process creation, module loads or driver loads. The C11 event/risk core has no qualified live sensor producers for those operations.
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
- [ ] e1000 or another qualified NIC receive/transmit path connected to the kernel firewall and exercised in QEMU and on a target profile.
- [ ] authenticated BAV-to-kernel IPC broker with process-owned capability handles and recovery tests.
- [ ] TCP/IPv6 policy path and explicit protocol maturity tests, or a clearly constrained supported-network profile.
- [ ] qualified kernel file/execute hooks and trusted scanner/sensor integration before claiming on-access antivirus.
- [ ] signed `.bav` bundle verifier, pinned publisher trust store, revocation and anti-rollback activation tests.
- [ ] target-specific boot, fault-injection, resource-bound and independent security review.
- [ ] signed, reproducible release artifacts and SBOM with verified provenance.

Until the unchecked gates are met, publish only a clearly labelled preview. Do not call the whole OS antivirus production-ready, and do not describe a policy-core initialization as active traffic/file blocking.
