#include "dak/platform/platform.h"

#include <string.h>

uint64_t dak_platform_domain_object_id(DakPlatformDomainV1 domain) {
    switch (domain) {
    case DAK_PLATFORM_DOMAIN_BOOT: return DAK_PLATFORM_OBJECT_BOOT;
    case DAK_PLATFORM_DOMAIN_MEMORY: return DAK_PLATFORM_OBJECT_MEMORY;
    case DAK_PLATFORM_DOMAIN_NETWORK: return DAK_PLATFORM_OBJECT_NETWORK;
    case DAK_PLATFORM_DOMAIN_SERVICES: return DAK_PLATFORM_OBJECT_SERVICES;
    case DAK_PLATFORM_DOMAIN_CONFIGURATION: return DAK_PLATFORM_OBJECT_CONFIGURATION;
    default: return 0u;
    }
}

DakPlatformStatusV1 dak_platform_authority_validate(
    const DakPlatformAuthorityV1 *authority
) {
    if (authority == NULL || authority->ledger == NULL ||
        authority->caller.id == 0u || authority->caller.generation == 0u ||
        authority->monotonic_now == UINT64_MAX ||
        authority->binding_count > DAK_PLATFORM_MAX_DOMAINS ||
        authority->reserved != 0u) {
        return DAK_PLATFORM_INVALID_ARGUMENT;
    }
    if (authority->abi_version != DAK_PLATFORM_ABI_VERSION ||
        authority->struct_size != (uint32_t)sizeof(*authority)) {
        return DAK_PLATFORM_ABI_MISMATCH;
    }

    for (uint32_t index = 0u; index < authority->binding_count; ++index) {
        const DakPlatformCapabilityBindingV1 *binding = &authority->bindings[index];
        if (binding->active > 1u ||
            binding->domain == DAK_PLATFORM_DOMAIN_INVALID ||
            binding->domain > DAK_PLATFORM_MAX_DOMAINS ||
            (binding->active != 0u &&
             (binding->handle.reserved != 0u ||
              binding->handle.generation == 0u ||
              binding->handle.epoch == 0u))) {
            return DAK_PLATFORM_INVALID_ARGUMENT;
        }
        for (uint32_t other = index + 1u; other < authority->binding_count; ++other) {
            if (authority->bindings[other].domain == binding->domain) {
                return DAK_PLATFORM_INVALID_ARGUMENT;
            }
        }
    }
    return DAK_PLATFORM_OK;
}

static const DakPlatformCapabilityBindingV1 *find_binding(
    const DakPlatformAuthorityV1 *authority,
    DakPlatformDomainV1 domain
) {
    for (uint32_t index = 0u; index < authority->binding_count; ++index) {
        const DakPlatformCapabilityBindingV1 *binding = &authority->bindings[index];
        if (binding->domain == (uint32_t)domain && binding->active == 1u) {
            return binding;
        }
    }
    return NULL;
}

DakPlatformStatusV1 dak_platform_authorize_read(
    const DakPlatformAuthorityV1 *authority,
    DakPlatformDomainV1 domain,
    uint64_t sequence,
    DakPlatformTicketV1 *ticket
) {
    const DakPlatformCapabilityBindingV1 *binding;
    dak_capability_ticket ledger_ticket;
    dak_capability_status status;
    uint64_t object_id = dak_platform_domain_object_id(domain);

    if (ticket == NULL || sequence == 0u || object_id == 0u) {
        return DAK_PLATFORM_INVALID_ARGUMENT;
    }
    memset(ticket, 0, sizeof(*ticket));
    status = dak_platform_authority_validate(authority);
    if (status != DAK_PLATFORM_OK) return status;
    binding = find_binding(authority, domain);
    if (binding == NULL) return DAK_PLATFORM_ACCESS_DENIED;

    status = dak_capability_reserve(
        authority->ledger,
        binding->handle,
        authority->caller,
        DAK_CAP_READ | DAK_CAP_OBSERVE,
        DAK_RESOURCE_PLATFORM_INFO,
        object_id,
        DAK_PLATFORM_PROVIDER_OBJECT_GENERATION,
        0u,
        sizeof(DakPlatformSnapshotV1),
        sequence,
        authority->monotonic_now,
        &ledger_ticket);
    if (status == DAK_CAPABILITY_ACCESS_DENIED ||
        status == DAK_CAPABILITY_RESOURCE_MISMATCH ||
        status == DAK_CAPABILITY_SCOPE_MISMATCH ||
        status == DAK_CAPABILITY_EXPIRED ||
        status == DAK_CAPABILITY_STALE_HANDLE) {
        return DAK_PLATFORM_ACCESS_DENIED;
    }
    if (status == DAK_CAPABILITY_QUOTA_EXCEEDED) return DAK_PLATFORM_QUOTA_EXCEEDED;
    if (status == DAK_CAPABILITY_SEQUENCE_MISMATCH ||
        status == DAK_CAPABILITY_SEQUENCE_EXHAUSTED) {
        return DAK_PLATFORM_SEQUENCE_ERROR;
    }
    if (status != DAK_CAPABILITY_OK) return DAK_PLATFORM_LEDGER_FAILURE;

    ticket->abi_version = DAK_PLATFORM_ABI_VERSION;
    ticket->domain = (uint32_t)domain;
    ticket->ledger_ticket = ledger_ticket;
    return DAK_PLATFORM_OK;
}

DakPlatformStatusV1 dak_platform_commit_read(
    const DakPlatformAuthorityV1 *authority,
    DakPlatformTicketV1 ticket,
    uint64_t actual_bytes
) {
    dak_capability_status status;
    if (ticket.abi_version != DAK_PLATFORM_ABI_VERSION ||
        dak_platform_domain_object_id((DakPlatformDomainV1)ticket.domain) == 0u ||
        actual_bytes > sizeof(DakPlatformSnapshotV1)) {
        return DAK_PLATFORM_INVALID_ARGUMENT;
    }
    if (dak_platform_authority_validate(authority) != DAK_PLATFORM_OK) {
        return DAK_PLATFORM_INVALID_ARGUMENT;
    }
    status = dak_capability_commit(
        authority->ledger, ticket.ledger_ticket, authority->caller, actual_bytes);
    return status == DAK_CAPABILITY_OK ? DAK_PLATFORM_OK : DAK_PLATFORM_LEDGER_FAILURE;
}

DakPlatformStatusV1 dak_platform_abort_read(
    const DakPlatformAuthorityV1 *authority,
    DakPlatformTicketV1 ticket
) {
    dak_capability_status status;
    if (ticket.abi_version != DAK_PLATFORM_ABI_VERSION ||
        dak_platform_domain_object_id((DakPlatformDomainV1)ticket.domain) == 0u) {
        return DAK_PLATFORM_INVALID_ARGUMENT;
    }
    if (dak_platform_authority_validate(authority) != DAK_PLATFORM_OK) {
        return DAK_PLATFORM_INVALID_ARGUMENT;
    }
    status = dak_capability_abort(
        authority->ledger, ticket.ledger_ticket, authority->caller);
    return status == DAK_CAPABILITY_OK ? DAK_PLATFORM_OK : DAK_PLATFORM_LEDGER_FAILURE;
}

const char *dak_platform_status_name(DakPlatformStatusV1 status) {
    switch (status) {
    case DAK_PLATFORM_OK: return "ok";
    case DAK_PLATFORM_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_PLATFORM_ABI_MISMATCH: return "abi-mismatch";
    case DAK_PLATFORM_UNSUPPORTED_DOMAIN: return "unsupported-domain";
    case DAK_PLATFORM_PROVIDER_UNAVAILABLE: return "provider-unavailable";
    case DAK_PLATFORM_INVALID_PROVIDER_STATE: return "invalid-provider-state";
    case DAK_PLATFORM_INVALID_SNAPSHOT: return "invalid-snapshot";
    case DAK_PLATFORM_ACCESS_DENIED: return "access-denied";
    case DAK_PLATFORM_QUOTA_EXCEEDED: return "quota-exceeded";
    case DAK_PLATFORM_SEQUENCE_ERROR: return "sequence-error";
    case DAK_PLATFORM_LEDGER_FAILURE: return "ledger-failure";
    case DAK_PLATFORM_OVERFLOW: return "overflow";
    }
    return "unknown-status";
}
