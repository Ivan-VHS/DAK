# BAV Firewall Adapter v1

**Product:** Beelzebub AV / BAV  
**Owner:** Ivan-VHS/DAK  
**Status:** Linux host adapter implemented; IPv4/IPv6 stateless policy and E1000 RX/TX firewall gates linked; boot VFS file guard and process-bound broker linked; DMA-qualified hardware binding, user IPC and signed trust provisioning pending  
**Platform:** Linux with `nftables`; optional elevation through `pkexec`

## Purpose

BAV presents one security workbench for local file scanning, quarantine and user-selected network block rules. The firewall page stores a local draft and applies it only after a separate operator confirmation.

The Linux adapter uses the host `nft` utility in user space. Separately, the Stage 1 freestanding kernel links the Ethernet parser, IPv4/IPv6 packet parser, stateless TCP/UDP/ICMPv6 firewall evaluator, E1000 RX/TX driver gates, UDP socket hooks, process-scoped firewall broker and Capability Ledger. E1000 RX filters before the upper-layer callback and TX filters before the descriptor is submitted. The broker binds opaque handles to authenticated PID/generation pairs while retaining raw ledger handles in kernel memory. Hardware binding remains unavailable because the DMA manager intentionally refuses bus mastering without a qualified DMA/IOMMU provider; the network poll worker and BAV user IPC endpoint are pending. The Stage 1 boot VFS attaches a BAV file guard and records bounded file events, while DABI64 executable admission code is compiled separately and is not yet part of the Stage 1 scheduler image. The Linux host adapter does not prove those native integrations.

## Owned ruleset

The adapter owns only `inet dak_bav_guard`, tagged by the `dak-bav-firewall-v1` table comment. It creates `input` and `output` filter chains with `policy accept`. It drops only:

- exact IPv4 or IPv6 addresses entered by the operator (source address on input; destination address on output);
- exact TCP or UDP destination ports entered by the operator (on both input and output).

It does not create forwarding/router rules, change routes, alter DNS, manage interfaces, inspect payloads, or install drivers. It never issues `flush ruleset`. Apply replaces only the marked BAV table. Disable deletes only that table and refuses to touch a table without the BAV ownership marker.

## Operator controls

1. Add numeric IP addresses and/or TCP/UDP destination ports.
2. Review the saved local draft.
3. Select **Apply rules** and confirm the exact scope.
4. Authenticate through `pkexec` when required by the host.
5. Inspect the reported nftables state; a missing tool, denied permission or ownership conflict is reported as unavailable/needs-auth/conflict, not active.
6. Disable by removing only the BAV-owned table.

Address/port input is strictly validated. DNS names, shell syntax, malformed numbers, loopback, unspecified, multicast and link-local addresses are rejected. Commands use fixed argument vectors rather than a shell. Command output and duration are bounded.

## Data and recovery

The saved policy is local to the BAV application data directory (`BAV_DATA_DIR` or `-Ddak.bav.data`, otherwise the platform's per-user DAK/BAV data directory). The policy is versioned and written atomically with private permissions where supported. Editing the draft does not silently alter the live firewall; removal from the draft takes effect in nftables only after a subsequent explicit apply.

The user may disable the adapter from the firewall page. The adapter never silently removes rules from other tables. If a table with the reserved BAV name exists without the ownership marker, apply and disable refuse to modify it.

## Maturity and limits

- **Implemented:** local policy persistence, strict input validation, nftables script generation, narrow table ownership checks, explicit apply/disable flow, UI status and audit messages, unit and headless UI tests.
- **Host-dependent:** live rule application requires Linux, `nft`, network-administration privilege and a functioning authorization agent if `pkexec` is used.
- **Implemented and kernel-linked:** fixed-capacity IPv4/IPv6 policy table; bounded Ethernet IPv4/IPv6 parser; stateless TCP/UDP/ICMPv6 protocol and port matches; E1000 RX/TX gates that invoke the policy before upper-layer receive callbacks or TX descriptor submission; boot-owned policy singleton; UDP socket ingress/egress hooks; process-scoped broker with PID/generation checks, child capability delegation and explicit process revocation.
- **Not implemented / not qualified:** physical NIC binding until a safe IOMMU/DMA provider exists; a scheduled RX poll worker and production IP/TCP socket stack; IPv6 fragments, jumbograms, routing, ESP/AH and reassembly; authenticated BAV/Mora IPC transport and trusted client admission; DABI64 process-loader runtime integration; process-memory/module/driver hooks; payload inspection and system-wide network isolation.

A successful native policy test proves only the exercised C11 parser/evaluator, packet samples, VFS file admission, file-event ring and broker contracts. A successful freestanding link proves the E1000 gates and policy objects are in `kernel.elf`; it does not prove a physical controller has bound, DMA is active or a worker is polling frames. The Linux host adapter must separately be verified on a Linux target with `nft list table inet dak_bav_guard` and a controlled traffic test. A CI pass on a non-Linux host does not establish live firewall activation.

## Verification

The freestanding kernel link and boot initializers are part of the BAV workflow: `make -C native/kernel clean all`. The native `dak-kernel-net-firewall`, `dak-bav-kernel-enforcement`, `dak-bav-vfs-hooks` and `dak-bav-bundle-guard` tests cover IPv4/IPv6 packet policy, malformed/fragmented input, ARP framing, process-bound capability mutation and revocation, signed-provider admission and file access/execute policy. These still do not replace a QEMU/target NIC test with an IOMMU-backed DMA provider.

`FirewallServiceSelfTest` verifies address and port validation plus the generated owned-table ruleset, including the unchanged accept policy and absence of global ruleset flushes. `FirewallPageSelfTest` checks headless UI construction and clear disclosure of the native DAK boundary. These tests do not replace a live nftables integration test on the target OS.
