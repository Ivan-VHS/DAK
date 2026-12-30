# Pytyliki SaaS backend adapter v1

Contract: rforge.saas-control-plane.v1
Adapter: local workstation compute boundary

Pytyliki accepts tenant-scoped work descriptions only for the existing local workstation. The adapter checks tenant/session identity shape, active workspace scope, operation class, explicit approval for compute-heavy operations and caller-supplied step/memory budgets.

It does not create a multi-tenant server, run remote jobs, probe hardware from Reaper policy, install drivers, write firmware or change Pytyliki read-only hardware inspection. Native CPU and memory operations remain in the existing Pytyliki core. The policy adapter decides whether a bounded local operation may be dispatched.

Verification: automation/reaper/saas_compute_policy_tests.rpr is checked and executed by the Reaper federation workflow.