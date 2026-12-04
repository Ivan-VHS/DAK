# DAK applications — SaaS Common v1

The canonical policy/data helper module is vendored at
\`integrations/reaper/saas_common.rpr\` from the reviewed Reaper implementation.

The DAK application-domain contract imports it and gates calls through the existing
45-entry \`runtime.rpr\` app catalogue. The shared adapters cover required metadata,
safe text display, local filtering and pagination, allowlisted public-field projection
and bounded local workload calculations. The conformance fixture traverses all 45
registered application descriptors and rejects unknown IDs.

This adapter is local policy only. Its local budget helper is not subscription billing,
its session/RBAC helper outputs are not identity proof, and no host action, network
request, remote storage, payment, device mutation or webhook transport is performed.

The separate DAK Ecosystem Cloud migration maps persistent rate limits, idempotency,
tenant quotas, server-side feature flags, job queue and webhook outbox into the existing
Supabase tenant/RLS backend. It keeps service-role operations server-side and does not
perform outbound webhook delivery.


## Compatibility note: standalone Beelzebub AV

\`apps/beelzebub-av\` is a separate Java 17+ user-space scanner with a Go loopback bridge;
it is not part of the 45-entry Reaper application catalogue and does not embed the Reaper
runtime. The SaaS Common Reaper module is therefore not loaded into its Java/Go process.
The scanner is local-first and has no tenant, subscription, billing or webhook domain.
Adding a second language runtime or a parallel Java reimplementation solely to claim
integration would expand its attack surface and split the canonical source of truth.
Any later connection should be an explicit, separately reviewed host/IPC adapter.
