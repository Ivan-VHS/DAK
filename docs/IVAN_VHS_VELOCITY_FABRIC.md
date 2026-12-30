# Ivan-VHS Velocity Fabric — unified development mode for DAK

## Intent

The Velocity Fabric turns the best practices from the Ivan-VHS repository portfolio into one coherent development experience inside **DAK**. The point is not to add another approval bureaucracy or a second desktop shell. The point is to make the next useful action obvious, quick and reversible.

DAK remains the operating-system project. **Mora** remains its one desktop shell and application entry point. Specialist repositories keep their own source histories and ownership; DAK composes their versioned contracts and verified outputs rather than copying every project into the kernel.

## The working character

- **High agency:** prefer acting on a clear request over generating a long list of permission prompts.
- **Low ceremony:** no extra mandatory approvals for routine, reversible work.
- **Fast feedback:** inspect, plan, build, test and show the first actionable failure without ceremony.
- **Handcrafted engineering:** clear names, direct flow, small cohesive functions and no generic framework added for appearance.
- **Evidence over theatre:** never claim a build, boot, render or test passed unless its receipt exists.
- **User-directed power:** automation does not grant itself new host privileges or bypass explicit authorization for destructive operations.

The visual signature is Mora's black/graphite, white and signal-yellow language, with VHS texture used as a restrained accent. Keep surfaces quiet, hierarchy strong, controls immediately legible and common actions keyboard-first.

## What the portfolio contributes

| Repository | Contribution to the DAK development fabric |
|---|---|
| Pytyliki | Bounded native mechanisms, CPU/memory/ISA work and ABI evidence. |
| Reaper | Language semantics, compiler policy, orchestration and developer tooling. |
| OPlague | Device/driver inventory and explicitly authorized host-management transactions. |
| VentuSample | The only home for new audio/DSP, sample-generation and audio-rendering modules. |
| Kaskad | Exact computation, mathematical provenance and disciplined research status. |
| SAM | Fleet inventory, audit, policy inspection and delivery coordination. |
| Kungen | Structured learning content and curriculum workflows. |
| Potreby | Deterministic native game loop, roster/asset integrity and its canonical eight-cell tactical round. |
| DIND | Video/animation production plans, media handoff and render evidence. |
| Noi | Offline media playback, image-look workflows and fast desktop interactions. |
| Builder-UPT | Declarative build plans, dependency order, external caches, bounded execution, receipts and packaging. |

## The development loop

1. **Enter through Mora.** Open a project or repository from one command surface; do not create a second shell or duplicate navigation.
2. **Inspect before building.** Builder-UPT identifies the project, toolchains and available build targets.
3. **Plan once.** Review the dependency graph and keep build commands as argument arrays, not shell-composed strings.
4. **Run the fast loop.** Execute the narrowest relevant check first; independent steps may run in parallel.
5. **Verify the complete change.** Run the repository's native test/build path and preserve the exact command and result in a receipt.
6. **Integrate by contract.** DAK accepts specialist outputs only through declared versioned interfaces and evidence.
7. **Use the fast lane only where it fits.** A PR may include `[VHS-FASTLANE]` to request documentation-only auto-merge. The workflow verifies same-repository origin, allowed paths, a clean check state and completed successful workflows before enabling GitHub Auto-Merge.

## Autonomy and review

Routine documentation and maintenance work should not need an invented approval ritual. The fast lane does not submit a fake GitHub review: it enables GitHub Auto-Merge after its checks pass. Existing branch protections and required reviews, when active, still apply.

Keep a human gate for boot and kernel invariants, driver ABI, privileged operations, package/install formats, security boundaries, Reaper language/ABI semantics, Potreby's combat rules and timing, Kaskad theorem/proof/claim changes, Kungen safety and curriculum claims, and signed releases.

Do not auto-merge source code through the documentation fast lane. Do not run untrusted fork code with a privileged token. Do not confuse reduced process friction with broader system privileges.

## Builder-UPT as the common build contract

Each repository receives a `builder-upt.json` manifest describing its local build/test path. These manifests are deliberately marked `partial` until run on the real target host. Builder-UPT remains responsible for dependency planning, timeouts, bounded execution, external cache paths, receipts and artifact hashes.

For DAK, the manifest describes the native foundation CMake build and CTest path. It does **not** imply that a complete bootable OS image has been produced. Boot-image and hardware evidence remain separate readiness gates.

## Mora developer surface

The unified developer mode should be a focused extension of Mora, not a new application:

- one project switcher and command deck;
- direct actions for **Inspect**, **Plan**, **Fast Build**, **Full Verify** and **Open Receipt**;
- a compact queue showing active, blocked, failed and completed work;
- one-click retry of failed steps without rebuilding successful independent steps;
- persistent last-used project and target, with explicit per-project cache boundaries;
- a details drawer for logs and artifacts, hidden until requested;
- a clear distinction between local host actions and CI/GitHub actions.

The first screen should answer three questions immediately: **what is open, what is failing, and what is the next useful action?**

## Acceptance criteria

- Every portfolio repository has a project-specific Builder-UPT manifest and velocity profile.
- A manifest validates against Builder-UPT's project-manifest contract.
- A fast-lane PR cannot merge unless it is documentation-only, opted in, from the same repository, conflict-free and backed by successful completed checks.
- Kernel, boot, driver, security, ABI, research-integrity and product-domain invariants stay outside the fast lane.
- Mora exposes one coherent developer entry surface; no parallel desktop shell is introduced.
- All reported build/boot/test outcomes point to actual receipts or CI runs.
- Audio/DSP implementation ownership remains exclusive to VentuSample.

## Machine-readable contract

See [`ivan-vhs-velocity-fabric.v1.json`](../ecosystem/ivan-vhs-velocity-fabric.v1.json) and the local [DAK velocity profile](../.github/ivan-vhs-velocity.v1.json).
