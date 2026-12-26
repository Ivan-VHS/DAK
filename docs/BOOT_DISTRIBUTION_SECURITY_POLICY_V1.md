# Duck Boot, Distribution and Security Policy v1

**Source:** `system/programs/reaper/boot_distribution_security.rpr`  
**Tests:** `tests/reaper/boot_distribution_security.rpr`  
**Language:** Reaper `.rpr`  
**Contract:** `duck.boot-distribution-security.v1`

## Scope

This module composes bounded, deterministic policy checks for:

- ISO/UDF and disk-image descriptors, SHA-256 verification evidence and publisher trust;
- BIOS/UEFI boot profiles, the current Limine path and explicitly external loader-menu entries;
- GPT/MBR, ESP, BIOS boot, A/B system, recovery and optional user-data layouts;
- installer admission, explicit consent, recovery readiness and boot-confirmed transaction gates;
- copied CPU, memory, storage and network-interface inventory snapshots;
- deny-by-default firewall snapshots and bounded TCP/UDP/ICMP rules;
- antivirus verdict handling, stale/incomplete evidence, quarantine approval and capability requirements;
- verified recovery snapshots and native restore-provider admission.

## Safety and implementation boundary

Reaper is the policy/control plane. This source does **not** create an ISO, calculate SHA-256, verify signatures, read firmware variables, enumerate physical devices, partition or write disks, install a bootloader, configure networking, filter packets, scan files or quarantine processes.

Those effects require native DAK providers. Providers must authenticate the caller and capabilities independently, validate all copied inputs again, enforce bounded operations, append audit records and return evidence to Reaper. A digest confirms byte identity against a supplied value; it does not establish publisher authenticity. The trusted verifier must authenticate signatures and key provenance.

The current DAK boot image is x86_64 Stage 1 using Limine for BIOS and UEFI. Other loader names are classified only as external entry/menu plans. Secure Boot is explicitly reported as not qualified by this policy. No installer or production disk writer is claimed delivered by this file.

## Run

From the DAK repository root with the pinned Reaper checkout:

```sh
PYTHONPATH=ecosystem/Reaper python -m reaper --check system/programs/reaper/boot_distribution_security.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper --check tests/reaper/boot_distribution_security.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper tests/reaper/boot_distribution_security.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper --engine vm tests/reaper/boot_distribution_security.rpr
```

Both execution engines are expected to print `DUCK_BOOT_DISTRIBUTION_SECURITY_V1:PASS`. The source and test files have been published to the repository; local execution and CI acceptance must still be run in the project checkout.
