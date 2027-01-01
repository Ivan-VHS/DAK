# Processor control evaluation plan

Pytyliki exposes pl_processor_control_evaluate_plan() as a single bounded
planning/admission call. The caller supplies topology, worker observations,
affinity, work size, optional paired metric evidence, optional active/candidate
revision evidence, and the requested operation policy.

The function validates topology, selects a worker, partitions work across
eligible workers, checks metric comparability, checks staged revision admission,
and applies the non-privileged operation policy. Output allocations are copied
to the caller only after every requested check succeeds. A failure leaves the
allocation buffer unchanged.

This is a planning/evidence API; it does not change affinity, clocks, voltage,
firmware, MSRs or drivers. The smaller validation functions remain the shared
implementation primitives and can still be called independently.
