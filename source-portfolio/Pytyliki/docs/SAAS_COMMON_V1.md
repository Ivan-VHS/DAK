# Pytyliki — SaaS Common v1 local evidence adapter

The canonical pure-policy library is vendored at
\`integrations/reaper/saas_common.rpr\`. The workstation shell imports it through
a narrow, local-only adapter for source/evidence metadata validation, safe display labels,
bounded pagination, allowlisted public evidence projection and local benchmark budget checks.

The adapter does not touch processor configuration, hardware registers, drivers, firmware,
memory-mapped I/O, source files, or the audio/benchmark execution path. Budget checks are
in-memory numeric policy decisions, not subscription or metered SaaS billing.

Pytyliki remains a native C11 processor-systems workstation; Reaper keeps application policy
and orchestration. The shared library does not add a network or cloud runtime.
