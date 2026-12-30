# Duck desktop suite — Reaper control plane v1

**Status:** executable Reaper policy and conformance slice, pending native/browser host integration.  
**Owner:** DAK + Reaper.  
**Source:** \`kernel/reaper-heritage/desktop_suite.rpr\`  
**Tests:** \`examples/reaper-heritage/desktop_suite.rpr\`  
**Schema:** \`duckos.reaper.desktop-suite.v1\`

## Purpose

This module provides the Reaper-owned state validation, screen catalogues, action admission and host-dispatch decisions for the Duck desktop suite. It is deliberately a control plane: the native Duck services and each product's own runtime perform filesystem, boot, process, package, device, calendar-persistence and plugin-host effects.

A successful Reaper decision means that a request passed the declared policy and may be sent to the named provider. It does not mean that a privileged operation already happened.

## Delivered surfaces

| Surface | Reaper implementation |
|---|---|
| Antivirus / Beelzebub AV | Green/graphite palette, typed evidence report and explicit scan/quarantine/recovery admission. Quarantine requires a fresh, complete malicious verdict, a granted capability and confirmation. |
| File manager | Grid/table/list/columns view validation, bounded selection and read-only versus confirmed mutation routing. |
| Duck boot page | Typed firmware, bootloader, kernel, init and desktop stage states; retry and log requests route to the boot provider. |
| OS selector | Validates enabled image metadata, signature state, boot-manager readiness and explicit selection confirmation. |
| VentuSample plugin manager | Validates plugin identity, host ABI, signature, compatibility and requested effects before enable/install/update requests. Plugin code is never loaded by Reaper. |
| Reaper Studio IDE | Dedicated language/compiler/runtime/LSP/DAP/IR/test work areas. |
| OPlague Workbench | Dedicated driver-analysis, device-profile, package-validation and provenance work areas. Hardware writes and firmware flashing are denied from the IDE. |
| Pytyliki Workbench | Dedicated C11, adapter, benchmark, fuzzing and measurement work areas. Hardware mutation is not exposed by the IDE. |
| Jora application manager | Routes catalogue/inspection to Jora and composition to the existing generator; installation/publication is delegated to Duck package trust policy. |
| Package manager | Validates package identity, bounded digest, signature state and declared capabilities before Duck's package transaction. |
| Installed applications | Protects system applications from user removal/disable and gates lifecycle mutations. |
| Application launcher | Revalidates signed manifest metadata and capability attenuation before dispatch to Duck's Reaper System Manager / DABI64 path. |
| Potreby launcher and screens | Eight local screens: title, fighter selection, arena, fight HUD, pause, training, results and settings. Online/matchmaking actions are denied. |
| Duck validator | Aggregates named check results and verified source/CI attestation. Pending, failed or unattested checks cannot become PASS. |
| Calendar | Bounded local event model, timezone, duration, recurrence and confirmation-gated create/update/delete. |
| Repository modes | Simplified and developer profiles for all ten repositories currently connected to this GitHub installation: DAK, Reaper, OPlague, Pytyliki, VentuSample, Potreby, Kaskad, SAM, Kungen and DIND. |

## Twenty-four built-in widget contracts

The widget registry contains exactly 24 unique IDs:

1. Clock
2. Calendar
3. Weather
4. Tasks
5. Notes
6. System health
7. CPU monitor
8. Memory monitor
9. Storage
10. Network status
11. Power
12. Security center
13. Scan queue
14. Package updates
15. Downloads
16. Clipboard
17. Timer
18. World clock
19. Focus session
20. Recent files
21. Quick launch
22. Audio devices
23. System log
24. Repository status

Every widget names a provider capability. An unavailable provider produces an unavailable state; the UI must not invent telemetry or sample data as if it were live. The audio-devices widget is limited to ordinary OS device/volume preferences; creative audio and plugin processing remain VentuSample-owned.

## Repository modes

Each repository has a focused landing page and developer work areas.

- **Simplified:** overview, guided navigation, status, inspection, launch and help. It does not expose source mutation.
- **Developer:** source, diagnostics, build, tests and repository-specific engineering panels. Git changes require a granted capability and explicit confirmation. Merge, release and deployment remain behind protected workflows.

The profiles are product-specific rather than copies of one generic IDE. DAK focuses on kernel/boot/DABI64/services/VFS/drivers; Reaper on compiler/runtime/language services; OPlague on device evidence; Pytyliki on measurements and C11; VentuSample on DSP/plugins; Potreby on the offline game pipeline; Kaskad on its research ledger; SAM and Kungen on their own project workspaces; DIND on cinematic production.

## Visual contract

- Shared shell: Obsidian \`#050505\`, Carbon \`#101010\`, Graphite \`#181818\`, Chalk \`#FFFFFF\`, Ash \`#A6A6A6\`, Solar \`#FFE600\`.
- BAV only: green/graphite palette \`#101713\`, \`#1A2420\`, \`#25312B\`, \`#58C889\`, \`#82948A\`.
- Yellow is reserved for selection/focus/primary action. BAV green is reserved for security status and action emphasis.
- Loading/progress, host availability, trust and validation status must come from provider data and remain text-labelled.

## Verification

The DAK Reaper heritage workflow statically checks every Reaper module under \`kernel/reaper-heritage\` and executes this conformance fixture with both the reference engine and VM:

\`\`\`sh
PYTHONPATH=ecosystem/Reaper python -m reaper --check kernel/reaper-heritage/desktop_suite.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper --check examples/reaper-heritage/desktop_suite.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper examples/reaper-heritage/desktop_suite.rpr
PYTHONPATH=ecosystem/Reaper python -m reaper --engine vm examples/reaper-heritage/desktop_suite.rpr
\`\`\`

Both executions must emit \`DUCK_REAPER_DESKTOP_SUITE_V1:PASS\`.

## Explicit integration boundary

This increment supplies executable Reaper policy, screen metadata and test evidence. It does not by itself draw the native Mora windows or browser pages, run the BAV engines, mount the filesystem, change boot entries, install packages, start processes, persist calendar events, enumerate actual plugins or operate hardware. Those effects must be connected to the existing Duck, BAV, VentuSample, Reaper Studio, OPlague and Pytyliki providers. Until that integration is tested on its actual host, the surface is a control-plane implementation rather than a claim that every UI or OS service is production-complete.
