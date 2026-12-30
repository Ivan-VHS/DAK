# Security Policy

DAK is an experimental operating-system foundation. Its current bootable Stage 1 image is not a production OS and must not be treated as a secure daily-driver environment.

## Supported security surface

Security reports are welcome for code and configuration maintained in this repository, including:

- boot handoff validation, early memory handling and x86_64 exception setup;
- Reaper policy contracts and their host/native adapters;
- repository build, release, federation and artifact-validation workflows;
- schemas, manifests, package metadata and bounded host-side parsers;
- the native host desktop and its application-discovery boundary.

Third-party submodules and bootloader inputs retain their own upstream security policies. A report affecting an upstream project should identify the exact pinned commit and affected component.

## BAV security boundary

BAV is DAK's single security product. The kernel now has bounded IPv4/IPv6 policy, E1000 RX/TX firewall gates, a process-bound capability broker with scheduler-exit revocation, boot-VFS open/write admission and a bounded file event journal. This is not yet production-wide protection: hardware NIC binding awaits qualified DMA/IOMMU and an RX poll worker; the DABI64 executable gate is not the active Stage 1 process-entry path; authenticated BAV IPC is pending; and .bav activation remains fail-closed until a real signature provider, publisher trust store, signed-payload/parser binding and durable anti-rollback state exist. Security reports must distinguish implemented code from hardware-qualified enforcement and identify the affected component and revision.


## Private disclosure

**Do not publish suspected vulnerabilities in a public GitHub issue, discussion or pull request.**

Use GitHub's private vulnerability reporting flow for this repository when it is enabled. If that control is unavailable, contact the repository maintainer through a private GitHub channel and request a coordinated disclosure route before sending exploit details.

Include the affected revision, component and platform, impact, preconditions, a minimal reproduction, and any relevant logs. Remove personal data, credentials, device identifiers and unrelated files from evidence.

## Safe research boundaries

- Test only systems and devices you own or are explicitly authorized to assess.
- Do not flash firmware, install or unload drivers, change device configuration, or run destructive payloads as part of a report.
- Do not attach live secrets, private keys, access tokens, user data or unredacted hardware identifiers.
- Prefer a bounded proof of concept that demonstrates the issue without persistence, data destruction or lateral movement.
- Preserve the original artifact and record the exact commit and tool versions used.

## Response and disclosure

The maintainer will assess scope, reproducibility, severity and affected revisions, then coordinate a fix and disclosure timeline with the reporter. There is no published response-time SLA or bug-bounty program.

A fix may include a code change, a contract/schema correction, a build-pipeline mitigation, or an explicit statement that the behavior belongs to an upstream dependency.
