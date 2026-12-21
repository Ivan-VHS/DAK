# DAK SaaS tenant service boundary v1

Contract: rforge.saas-control-plane.v1
Owner: Reaper policy and DAK native enforcement

The adapter binds a service principal and a DAK resource to the same tenant. Access requires an active principal, matching task generation, active resource, an explicit capability grant and a role/action match. A resource identifier is not authority.

The module is policy-only. It does not create users, issue sessions, create processes, authorize kernel pointers or enforce ring-0 isolation. Native DAK code must resolve the principal from trusted task state and revalidate capability, object ownership, generation and payload at the kernel boundary.

Raw MMIO, DMA, driver loading, firmware writes, kernel mappings and raw network effects are denied by this adapter. This is not a hosted DAK service or a network listener.