# DAK boot-media, hardware and network-security contracts v1

## Purpose

This increment connects the existing installation, boot, hardware-inventory, network and Beelzebub AV policy modules through Reaper contracts. It deliberately does not create a second bootloader, a second installer or an unqualified host-security daemon.

## Source ownership

- `DAK/system/boot_media.rpr`: image metadata, SHA-256 evidence, boot-profile decisions, install admission, media-writer scope and recovery gates.
- `DAK/kernel/hardware_profile.rpr`: validation of decoded CPU, memory, storage, firmware, NIC, DMA and driver descriptors.
- `DAK/network/security_profile.rpr`: protocol maturity, native firewall admission, the separate Linux nftables host-adapter boundary and AV/quarantine decisions.
- Existing lower-case `dak/system/installer.rpr`, `dak/system/classic_installer.rpr` and `dak/system/image_layout.rpr` remain the underlying install and partition-plan authorities.
- Existing `DAK/security/bav_guard.rpr`, `kernel/net/firewall.*`, `kernel/net/netstack.*` and `security/av-integration.v1.json` remain the security implementation authorities.

## Evidence-backed maturity

| Area | Status in this repository |
|---|---|
| Bootable media | Limine x86_64 BIOS/UEFI Stage 1 ISO build and QEMU smoke-test path exist. |
| Installation layout | Reaper validates GPT/UEFI layout and install transactions; these modules plan and gate work, not write disks. |
| Secure Boot | Not qualified by the current Limine release profile; installation policy rejects an enabled but unqualified signing path. |
| Rufus, Ventoy, dd | External operator-controlled media writers; DAK Reaper policy does not launch them or select a host block device. |
| Hardware inventory | CPU/firmware/platform metadata components exist. New Reaper functions validate decoded records; they do not probe hardware. |
| Network | Ethernet/IPv4 parsing and limited TCP/UDP policy are present. The native path lacks a qualified NIC driver and full IPv6/TCP datapath. |
| Host firewall | Beelzebub AV has a narrowly scoped optional Linux nftables adapter requiring explicit approval. It is not native DAK kernel enforcement. |
| Antivirus | Beelzebub AV scans in user space; incomplete or stale evidence stays indeterminate/review-required. Kernel on-access scanning and execution blocking are not claimed. |
| Recovery | Reaper requires verified image, backup, snapshot and recovery readiness before a recovery action can be reviewed. |

## Security invariants

1. A SHA-256 digest proves byte-level integrity only; publisher trust requires a separately trusted signature result and non-revoked signing key.
2. Unknown, stale, revoked or incomplete media evidence is never promoted to verified.
3. The current boot-image qualification is x86_64 Limine BIOS/UEFI. Listing another architecture in an installation profile does not prove a bootable image for it.
4. Disk and USB writes, EFI-variable updates, boot-entry changes and firmware changes remain outside Reaper policy execution.
5. No host firewall operation may flush or rewrite an unrelated firewall table. The BAV adapter owns only `inet dak_bav_guard` and retains base policy `accept`.
6. Antivirus “no local match” is not a universal clean verdict. Quarantine requires current evidence, explicit operator approval and a separately granted capability.
7. A protocol catalogue entry or policy validator is not a packet datapath, NIC driver, TLS implementation, IDS sensor or IPS enforcement point.

## Verification

The companion `tests/reaper/*_tests.rpr` files are executed by the DAK Reaper contract workflow on the reference runtime and VM. The build-image workflow remains the independent BIOS/UEFI boot evidence gate.
