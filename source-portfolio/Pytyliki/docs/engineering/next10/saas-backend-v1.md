# NEXT-10 — Pytyliki SaaS backend adapter

1. Inspect Reaper/Pytyliki language contract and local-only product scope — verified by repository profile and Reaper integration source.
2. Define tenant, subject, workspace and session-generation fields — additive adapter record.
3. Define admitted local operation classes — unsupported and remote operations fail closed.
4. Bound compute steps — test at and above the ceiling.
5. Bound memory bytes — test at and above the ceiling.
6. Require approval for benchmark and compute operations — negative approval fixture.
7. Keep hardware inspection and native operations behind existing Pytyliki APIs — no direct hardware effect from Reaper.
8. Add a regression suite — stable pass marker.
9. Add reference-runtime workflow execution — CI evidence.
10. Reconcile native lease/capability integration only after target ABI and toolchain qualification — future gate.

Known: Pytyliki is a local C11 workstation, not a federated network compute service. Inferred: tenant-aware local workspaces can share a policy envelope. Unknown: any future hosted compute product, identity provider and operating SLOs.