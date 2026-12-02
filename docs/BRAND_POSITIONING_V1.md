# Duck OS — Brand Positioning and Communication v1

**Brand status:** product identity clarification  
**Product name:** Duck / Duck OS  
**Repository name:** DAK  
**Portfolio standard:** [Ivan-VHS Brand, Naming and Market Communication Standard v1](BRAND_MARKET_STANDARD_V1.md)  
**Category:** experimental x86_64 operating-system foundation with a Reaper-first architecture

## Brand statement

**Tagline:** Build the foundation before the spectacle.

**Positioning:** Duck OS is an experimental operating-system foundation for systems developers who want kernel, policy, desktop and local-first architecture to advance through explicit contracts and verifiable layers.

**Promise:** Make each operating-system layer understandable, bounded and independently checkable.

The public operating-system name is **Duck** or **Duck OS**. **DAK** remains the GitHub repository name and must not be expanded into a competing operating-system brand. Use “Duck OS” in product-facing descriptions and “DAK repository” when referring to source layout, CI or project administration.

## Priority audiences

| Audience | Job to be done | Value to communicate |
|---|---|---|
| OS and kernel developers | Inspect boot and kernel foundations without inflated completeness claims | Layered implementation with explicit boot evidence |
| Systems-language and runtime developers | Understand how Reaper policy relates to native mechanisms | Clear separation between policy contracts and kernel enforcement |
| Desktop and platform designers | Explore a native, local-first desktop direction | A desktop architecture with an explicit host/kernel boundary |

## Message pillars

1. **Foundation before spectacle.** Build and verify the system in small layers.
2. **Explicit boundaries.** Kernel, host desktop, browser preview and reference policy contracts are distinct.
3. **Reaper-first policy architecture.** Policy and orchestration are designed around Reaper, while native mechanisms remain separately scoped.
4. **Evidence for each stage.** Boot configuration, tests and supported platform profiles are published with their limitations.

## Proof points to keep linked to implementation

- x86_64 Stage 1 boot path and Boot Info v1 validation.
- Exception IDT entries and bootstrap physical-frame allocation within the current verified scope.
- QEMU BIOS/UEFI boot checks for the declared configurations.
- Qt 6 host desktop and browser reference preview, each explicitly separate from the kernel-owned desktop.
- Versioned Reaper policy contracts that are not yet represented as kernel-enforced capabilities.

## Claims to avoid

Do not describe Duck OS as a complete daily-driver OS. The current kernel stage does not provide a scheduler, process isolation, syscall ABI, filesystem, driver loading, networking or persistent user session. The Qt desktop runs as a host application; the browser preview is illustrative and is not a kernel compositor. A QEMU boot check is not physical-hardware certification.

## Naming and search presentation

Use **Duck OS** in public product copy; use **Duck** where the surrounding context already makes the operating-system identity unambiguous. Keep **DAK** for the repository identifier. Search-facing titles should pair “Duck OS” with “experimental x86_64 operating-system foundation” or “Reaper-first OS architecture”. Do not use ambiguous shortened forms in release names.

## Visual and verbal identity

Use the established Duck/Mora identity: near-black and white structural surfaces with Duck yellow as the primary accent. Preserve the canonical local design tokens in the DAK design system; do not introduce a competing palette or remote-loaded brand assets. The voice is calm, technically confident and explicit about what is implemented versus planned.

## Promotion sequence

- Publish an annotated QEMU BIOS/UEFI Stage 1 boot walkthrough with exact build inputs.
- Explain the boundary between kernel, native host desktop, browser preview and reference contracts.
- Maintain a capability matrix that separates DONE, PARTIAL and MISSING.
- Invite OS developers to review one narrow subsystem contract or reproduce a declared boot path.
- Present ecosystem relationships only where a real source or contract dependency is documented.

## Review metrics

Measure successful reproduction of the documented build/boot path, correct understanding of the kernel/host boundary, qualified developer feedback, contribution quality and issue resolution. General OS awareness is not a substitute for kernel capability or independent review.
