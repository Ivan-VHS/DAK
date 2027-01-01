# OPlague — FAQ

## Does OPlague manage devices and drivers?
Yes. On Windows, the dedicated management panel can enable, disable or restart one selected PnP device; stage a signed INF package; install/update a package for one evidence-matched target; and remove an unused, non-boot-critical OEM Driver Store package.

Each change requires an exact target, a fresh expiring plan, a typed confirmation and an already elevated Windows session. OPlague does not elevate itself. Driver updates/removals export the previous package; automatic rollback is limited to a verified single-target update.

## Does OPlague install any driver I select?
No. The package must pass path, size, INF and catalog-signature checks. Update planning requires exactly one direct-ID candidate and an identifiable previous OEM package. Windows retains driver ranking and may update additional compatible devices; the plan warns about this. A hardware-ID match is not compatibility certification.

## Does OPlague flash firmware or perform arbitrary system writes?
No. Firmware/BIOS changes, raw device IOCTLs, arbitrary registry/service writes, device removal, forced deletion and execution of package payloads are outside the supported management path.

## Why is live device inventory unavailable on my operating system?
Live Plug-and-Play collection and the current management backend are Windows-specific. Offline package and saved-report workflows are separate and may run on supported hosts.

## Does a valid digital signature mean a driver is safe?
No. Signature inspection reports signer/signature/timestamp metadata. A valid signature is not a malware verdict or safety guarantee.

## What is UDRV?
UDRV v1 is a versioned package manifest and file-integrity metadata contract. It is not a driver installer or loader.

## What can an OPL plan do?
The supported OPL v1 path is a typed, bounded, workspace-confined inspection plan. It is not arbitrary host-code execution and cannot directly invoke device writes.

## Can the Rust/Slint desktop do everything the Python Workbench can?
Do not assume that. The repository documents distinct application and adapter surfaces; check the feature matrix for current parity.

## How should I handle an unknown package?
Treat it as untrusted input. Review provenance, parser warnings, resource-limit outcomes, hashes, and signature metadata. Never execute the inspected payload as part of an inspection workflow.
