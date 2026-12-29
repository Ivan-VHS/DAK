# Reaper policy integration

Pytyliki remains a native C11 processor-systems workstation. Its processor discovery, measurements, resource planning, embedded profiles, MMIO simulation and C ABI stay owned by the native project.

Reaper is adopted as a **CI policy language**, not as an application runtime or replacement for C11. The checked-in [examples/reaper_resource_policy.rpr](../examples/reaper_resource_policy.rpr) evaluates deterministic FLASH/SRAM/stack budgets and bounded metric-evidence envelopes. Metric fixtures include provider identity, metric ID, unit, range, sample count and workload ID; results from different workloads or incompatible units must not be compared.

The [processor policy module](../examples/reaper_processor_policy.rpr), its [conformance fixtures](../examples/reaper_processor_policy_tests.rpr) and the [processor-control specification](PROCESSOR_CONTROL.md) extend this model to CPU topology, core identity, affinity bounds, balanced work partitioning, measurement provenance, revision evidence and staged changes. The fixtures are deterministic and do not represent live machine telemetry.

## Verification

The dedicated `.github/workflows/reaper-policy.yml` workflow checks out an immutable Reaper commit, runs Reaper's own static checker and executes both policy programs. CI requires the exact `PYTYLIKI_REAPER_POLICY:PASS` and `PYTYLIKI_PROCESSOR_POLICY:PASS` results. A failing predicate produces a different output and fails the workflow assertion.

## Boundaries

- Reaper parsing and policy evaluation run in the existing Reaper CI toolchain only. The installed Pytyliki application has no Reaper runtime dependency.
- The values in the examples are deterministic fixtures, not live processor or memory telemetry.
- The workflow does not load hardware drivers, write MMIO, flash firmware, change processor configuration or execute a generated device operation.
- Native C11 remains authoritative for actual processor inventory, measurements, metrics and all shipped product behavior.
- Reaper's source grammar is not reimplemented in Pytyliki; the upstream checker is the only parser used for the policy files.
- The workflow pins Reaper by commit SHA so a language update is deliberate and reviewable.

The Reaper policy layer adds repeatable admission and evidence checks without taking over hardware ownership or the measurement path.


## Stream processing native primitives — specified, not shipped

The companion [Reaper Stream Native Primitives v1](REAPER_STREAM_NATIVE_PRIMITIVES_V1.md) maps the ten proposed flow stages to possible bounded native work. It distinguishes reusable numerical/memory foundations from missing stream-specific APIs such as the scheduler/barrier, snapshot transaction model, safe region handles and Lyapunov evidence pipeline. It does not add these functions to the current ABI or claim their implementation.

The language definition and all three proposed syntax surfaces remain owned by Reaper. Pytyliki receives validated typed requests only; it must not parse `.rpr` or infer stage meaning from individual punctuation characters. The existing C11 product, CI policy integration, metric ABI and hardware safety boundaries remain unchanged.

## Future native execution target — specified, not shipped

The long-term Reaper/Pytyliki migration target is described in [Reaper native execution target v1](REAPER_NATIVE_EXECUTION_TARGET_V1.md) and the upstream [complete Reaper language specification](https://github.com/Ivan-VHS/Reaper/blob/main/docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md).

This target does not change the current scope above: today's Pytyliki integration remains a pinned Reaper CI policy check. The future path requires Reaper to produce verified, versioned IR and Pytyliki to consume that representation through a separately versioned native execution ABI. Pytyliki must not implement a second `.rpr` parser or redefine language semantics.

The existing `pytyliki.c-abi.v1` metric API, its diagnostics extension and Reaper's DABI64 Desktop Host contract remain separate. The new compiler bridge is `specified` only: no general Reaper native backend, source parser, privileged hardware execution or runtime parity is claimed by this document update.
