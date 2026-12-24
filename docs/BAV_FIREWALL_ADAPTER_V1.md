# BAV Firewall Adapter v1

**Product:** Beelzebub AV / BAV  
**Owner:** Ivan-VHS/DAK  
**Status:** implemented host adapter; native DAK firewall integration pending  
**Platform:** Linux with `nftables`; optional elevation through `pkexec`

## Purpose

BAV presents one security workbench for local file scanning, quarantine and user-selected network block rules. The firewall page stores a local draft and applies it only after a separate operator confirmation.

The current adapter uses the host Linux `nft` utility. It is not a native DAK kernel service, packet broker or DAK capability-enforced networking path. The UI exposes this distinction instead of presenting the host adapter as a completed DAK kernel feature.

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
- **Not implemented:** native DAK kernel network filtering, per-process network attribution, a DAK-native privileged firewall broker, connection-state UX, automatic threat-feed-to-firewall promotion, payload inspection and system-wide network isolation.

A successful policy-generation test does not prove kernel packet enforcement. Live host activation must be verified on a Linux target with `nft list table inet dak_bav_guard` and a separate controlled traffic test. A CI pass on a non-Linux host does not establish firewall activation.

## Verification

`FirewallServiceSelfTest` verifies address and port validation plus the generated owned-table ruleset, including the unchanged accept policy and absence of global ruleset flushes. `FirewallPageSelfTest` checks headless UI construction and clear disclosure of the native DAK boundary. These tests do not replace a live nftables integration test on the target OS.
