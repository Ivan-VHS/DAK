# SaaS Common v1 — DAK Ecosystem Cloud adapter

The canonical 50-function Reaper implementation is maintained in the Reaper repository at
\`stdlib/saas_common.rpr\`. This DAK migration supplies the persistent, atomic backend boundary
that pure Reaper policy functions deliberately do not provide.

## Persistent mappings

- Tenant isolation and RBAC continue to use \`ecosystem_organizations\`,
  \`ecosystem_memberships\`, and existing RLS policies.
- Rate limiting uses per-organization/per-actor fixed-window rows and a transaction-safe RPC.
- Idempotency stores a payload digest and a bounded replay response; conflicting payloads
  under one key are rejected.
- Quotas are consumed atomically against organization/project/metric periods.
- Feature flags are evaluated server-side with tenant membership and explicit user allowlists.
- Background jobs are persisted and claimed with \`FOR UPDATE SKIP LOCKED\`.
- Webhook events are materialized into a durable outbox, with secret references rather than
  plaintext signing secrets.

## Explicit non-claims

This is not a payment processor, does not store payment credentials, and does not contact
webhook endpoints. A separately deployed trusted worker must fetch secrets from a vault,
sign requests, perform outbound delivery, record results and enforce retry/backoff policy.
The service-role key remains server-side. Clients have no direct table access to the new
internal state; authenticated access is through membership-checking RPCs.

The migration is verified through pgTAP in
\`supabase/tests/database/002_saas_common_v1.test.sql\`.
