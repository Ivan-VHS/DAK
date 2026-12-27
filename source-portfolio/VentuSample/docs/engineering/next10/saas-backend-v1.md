# NEXT-10 — VentuSample tenant audio workspace

1. Inspect offline-first and real-time callback constraints — verified.
2. Define tenant/workspace/project binding — stable record.
3. Define deterministic render job — seed, format, bounds and local destination.
4. Validate sample rate, channels and frame limits — positive and negative fixtures.
5. Enforce tenant/workspace equality — cross-tenant rejection.
6. Enforce bounded render queue admission — full-queue rejection.
7. Deny audio callback and remote worker execution — explicit policy tests.
8. Keep DSP execution in the native offline engine — no new Reaper DSP code.
9. Add the policy to the Reaper integration workflow — CI gate.
10. Consider hosted rendering only as a separate product decision — no cloud claim.

Known: VentuSample is offline-first with deterministic native rendering. Inferred: tenant/workspace scoping is a useful future sharing boundary. Unknown: any remote storage/render service, network contract and privacy requirements.