# Pytyliki Function Access Audit v1

**Scope:** native C11/Win32 workstation, CPU Suite Pro, Processor Studio, Neuro Suite and diagnostic/report workflows.

## Current GUI routes

The current Win32 window exposes CPU capability scan, processor benchmark suite, source review, Metric Lab, Embedded C profiles, theme/motion settings and JSON report export. It also retains legacy WAV/test-tone/DSP-vector controls.

## Declared capabilities not yet represented by a complete GUI

| Capability | Current source/API route | Access gap |
|---|---|---|
| CPU profile and bounded benchmark | Existing Win32 buttons | Available |
| Source review | Existing Win32 button | Available |
| Embedded MCU catalogue | Existing Win32 button, advisory output | Available |
| Metric Lab | Existing Win32 action | Available |
| CPU Suite Pro, 78 descriptors | `pl_cpu_suite_catalog/get/find/plan_module` | No complete searchable 78-module browser with per-module state and plan details |
| 20-Domain Processor Studio | `processor_studio.h` API and `pytyliki-studio` CLI | Domain catalogue, rights, transaction, trace and JSON-report flows are not surfaced in the Win32 shell |
| Neuro Suite | `neuro_suite.h` API | Framework registry, contract validation, inference, training, privacy and federation checks have no complete GUI workspace |
| Native metric/diagnostic reports | C APIs and CLI | Not all report/import/export flows have a visible, discoverable entry point |

## Functional and safety boundaries

The CPU Suite Pro document confirms that 78 descriptors do not mean 78 complete physical hardware tools. Live sensors, vendor controls, OS-specific counters and physical tuning each require their own validated adapter. Processor Studio is a bounded deterministic reference model, not a CPU/ISA emulator or physical controller. Neuro Suite federation validates peer manifests and quorum but does not perform network I/O.

The current Win32 GUI also has legacy WAV, test-tone and basic DSP-vector controls. The ecosystem boundary assigns audio production and DSP workstation functionality to **VentuSample**. Pytyliki should retain only processor/measurement test-vector utilities that are required by its own CPU and numerical conformance suites; audio production, sample packs and creative DSP should route to VentuSample.

## Required access reconciliation

1. Add one searchable **Module Catalogue** backed directly by the 78-entry CPU descriptor registry.
2. For each module, show stable ID, domain, maturity (descriptor/advisory/implemented/live-provider), platform support, available action and evidence.
3. Add a Processor Studio workspace exposing catalogue, plan, execute, commit, rollback, report and bounded trace only when the relevant right/API is available.
4. Add a Neuro Suite workspace exposing framework selection, contract validation, model validation, inference/training, batch inference, privacy checks and federation-manifest checks. Clearly label federation as validation-only, not transport.
5. Add a unified Reports area for CPU snapshots, benchmark, source review, Processor Studio JSON and domain-specific reports.
6. Move creative audio routes to VentuSample; do not duplicate its plugin/DSP library in Pytyliki.

## Acceptance

- Every implemented C API in the three suites has a direct GUI route or a clearly documented CLI/developer-only route.
- Registry cards derive from the real descriptors, never from hand-maintained invented counts.
- Planned hardware operations cannot be launched without a validated provider and explicit authorization.
- All rights denials, transaction conflicts and unavailable sensors are visible as status text.
- Existing read-only defaults, bounded measurements, DPI behavior, keyboard access and source-review boundaries remain intact.
