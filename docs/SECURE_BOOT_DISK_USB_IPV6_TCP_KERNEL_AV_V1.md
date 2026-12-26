# DAK Secure Boot, storage, USB, IPv6/TCP and kernel AV contracts v1

## Scope and ownership

This increment adds Reaper policy, parsing and conformance contracts in the DAK repository. Reaper is the policy/control plane; it does not execute privileged disk I/O, write EFI variables, start an xHCI controller, own a NIC datapath or intercept kernel system calls.

The new source modules are:

- `DAK/security/secure_boot.rpr`: UEFI Secure Boot platform state, PK/KEK/db inventory, DBX revocation, ordered boot-artifact chain, anti-rollback and TPM measured-boot quote admission.
- `DAK/system/disk_writer.rpr`: stable block-device identity, sector/range checks, explicit destructive consent, backend capability gates, write-ahead journal states, durable GPT write order, readback and rollback admission.
- `DAK/system/usb_installer.rpr`: xHCI/controller evidence, USB Mass Storage BOT/UAS descriptors, source/target separation, removal guards and a shared transactional disk-writer preflight.
- `DAK/network/ipv6.rpr`: bounded IPv6 base-header parsing, address/prefix checks, extension-chain ordering and lengths, fragment admission and IPv6 TCP pseudo-header checksum validation.
- `DAK/network/tcp_full.rpr`: raw TCP header/option decoding, IPv6 checksum enforcement, flag and state validation, 32-bit wrap-safe sequence/ACK windows, receive/send-window decisions and bounded retransmission policy.
- `DAK/security/kernel_av.rpr`: signed threat-bundle freshness, anti-rollback, authenticated sensor events, kernel-hook readiness, fail-closed execution decisions, quarantine and response admission.

The companion `tests/reaper/*_tests.rpr` suites run on the Reaper reference runtime and VM from `.github/workflows/reaper-contracts.yml`.

## Security invariants

1. Secure Boot is accepted only when UEFI SecureBoot is enabled, Setup Mode is off, authenticated variable updates and current DBX evidence are attested, every image signature is verified, every signer is enrolled, the artifact chain is ordered, and rollback floors are respected.
2. SHA-256 equality is not publisher authentication. Signature validity, signer trust, revocation and freshness are separate pieces of evidence supplied by a qualified native verifier.
3. Measured boot requires a fresh TPM quote, matching nonce, complete event log and PCR policy match. The Reaper contract does not extend PCRs or verify TPM cryptography itself.
4. A block write cannot target the running boot device or installer source. The selected device identity and generation are re-read; all ranges are sector-aligned and bounded; explicit approval, capability, backup, durable journal, flush, readback and rollback evidence are required.
5. GPT metadata is written backup-first, flushed, then primary metadata and the protective MBR; the transaction is not committed until final readback is verified.
6. A USB source is read-only and must be a verified mass-storage device. The xHCI, USB storage, transport, SCSI/block bridge and native write backend must all be attested. Media removal is blocked while a transaction is active.
7. IPv6 extension chains are bounded, routing type 0 is rejected, duplicate fragment headers are rejected, and non-initial fragments must be reassembled before transport processing. IPv6 TCP requires the mandatory pseudo-header checksum.
8. TCP sequence and acknowledgement comparisons use modulo-`2^32` serial distance with windows below half the sequence space. Invalid flags, malformed options, stale ACKs, oversized windows and retry exhaustion are rejected.
9. Kernel AV decisions require authenticated producers, attested hooks, fresh signed intelligence and monotonic event sequence numbers. Incomplete or indeterminate executable scans fail closed when the native hook is active. “No local match” is not a universal clean verdict.
10. Quarantine requires a confirmed threat, current signed bundle, source revalidation, encrypted storage, explicit operator approval and a distinct capability. Reaper does not move or delete files.

## Native implementation status

These contracts do **not** turn policy into hardware support. The existing DAK source inventory still has the following integration gates:

| Requested capability | Existing/native boundary | What remains before it can be called implemented |
|---|---|---|
| Secure Boot | Limine x86_64 BIOS/UEFI Stage 1 is the boot path; Secure Boot is not currently qualified. | UEFI PE/COFF signature verification, authenticated EFI variable/key lifecycle, DBX enforcement, signed DAK loader/kernel artifacts, firmware/QEMU Secure Boot tests and revocation/rollback tests. |
| Full disk writing | Installer layout and classic-installer safety contracts exist; a transactional native block writer is not yet qualified. | NVMe/AHCI/USB block providers, exclusive device locks, durable write-ahead journal, flush/FUA semantics, backup/restore, readback and crash-injection tests. |
| USB installer | USB descriptor parsing and xHCI capability snapshot validation exist; that is discovery, not a running host controller. | xHCI command/event rings, DMA/IOMMU mapping, endpoint scheduling, BOT/UAS transport, SCSI command handling, block-device bridge and hot-unplug recovery. |
| Full IPv6/TCP | Existing native network core is bounded Ethernet/IPv4 plus UDP socket/firewall hooks; no qualified NIC or IPv6/TCP datapath is established. | IPv6 parsing/routing/ND/ICMPv6, extension and fragment reassembly, dual-stack sockets, TCP retransmission timers, congestion control, flow control, socket lifecycle and NIC drivers. |
| Kernel-level AV | Beelzebub AV is a user-space scanner; the native DAK event engine is advisory and on-access/process enforcement is not implemented. | Authenticated kernel file/exec/mmap/module/driver hooks, process-identity IPC broker, kernel-safe scanner or authenticated scan-result bridge, signed/anti-rollback database, tamper-evident event store, self-protection and end-to-end enforcement tests. |

A Reaper policy test passing means the policy and decoder behave as specified. It is **not** evidence that a disk was written, Secure Boot was enabled, a USB stick booted, IPv6 packets traversed a NIC, or malware was stopped by the kernel.

## Qualification gates

- Reaper syntax checks and both runtime contract suites must pass.
- Native C tests must exercise malformed and boundary inputs, including disk removal/power loss, GPT recovery, USB unplug, IPv6 fragment overlap, TCP sequence wrap, stale signed feeds and forged sensor events.
- The boot image must be built and QEMU-tested with the intended firmware configuration.
- Hardware claims require corresponding device-level evidence; policy descriptors and emulated tests are not a substitute.
