# BAV Firewall Adapter v1

**Product:** Beelzebub AV / BAV  
**Owner:** Ivan-VHS/DAK  
**Status:** Linux host adapter implemented; IPv4 policy core linked into the Stage 1 kernel image and initialized at boot; live NIC datapath and GUI broker pending  
**Platform:** Linux with `nftables`; optional elevation through `pkexec`

## Purpose

BAV presents one security workbench for local file scanning, quarantine and user-selected network block rules. The firewall page stores a local draft and applies it only after a separate operator confirmation.

The Linux adapter uses the host `nft` utility in user space. Separately, the Stage 1 freestanding kernel now links the bounded C11 network parser, IPv4 firewall evaluator, firewall control/system providers, UDP socket hooks and Capability Ledger implementation. Early boot calls the boot-owned policy initializer; policy mutation remains gated by a kernel-owned capability contract. This is a kernel-resident policy core, not yet a live traffic filter: the e1000 source has RX/TX helpers but is not included in the freestanding kernel Makefile, and no operational NIC receive callback is attached to `dak_net_firewall_filter_frame()`. TCP/IPv6 service paths and the authenticated BAV IPC/process-handle bridge are also pending. The Linux host adapter does not prove those native integrations.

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
- **Implemented and kernel-linked:** fixed-capacity IPv4 policy table, Ethernet/IPv4 frame evaluator, remote-address/protocol/destination-port matches, boot-owned policy singleton, UDP socket ingress/egress rejection hooks, capability-gated rule mutation and Capability Ledger linkage. The Stage 1 kernel ELF links these objects and initializes the singleton during boot.
- **Not implemented:** an operational NIC RX/TX path in the freestanding kernel image, connection of a NIC receive callback to the frame evaluator, TCP service enforcement, IPv6, the authenticated BAV UI-to-kernel IPC bridge and process-owned capability-handle mapping, connection tracking, payload inspection and system-wide network isolation.

A successful native policy test proves only the exercised C11 evaluator and attached UDP socket path. A successful freestanding link proves the policy objects are in `kernel.elf` and boot initialization is called; it does not prove live NIC packet interception. The Linux host adapter must separately be verified on a Linux target with `nft list table inet dak_bav_guard` and a controlled traffic test. A CI pass on a non-Linux host does not establish live firewall activation.

## Verification

The freestanding kernel link and boot initializer are part of the BAV workflow: `make -C native/kernel clean all`. The native firewall test remains `dak-kernel-net-firewall` and is run by the same BAV workflow after CMake builds `dak_kernel_net_firewall_tests`. This still does not replace a QEMU/target NIC integration test.

`FirewallServiceSelfTest` verifies address and port validation plus the generated owned-table ruleset, including the unchanged accept policy and absence of global ruleset flushes. `FirewallPageSelfTest` checks headless UI construction and clear disclosure of the native DAK boundary. These tests do not replace a live nftables integration test on the target OS.
