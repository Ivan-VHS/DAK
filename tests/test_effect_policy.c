#include "effect_policy.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>

static dak_capability_ledger ledger;
static const dak_capability_principal authority = { 1u, 1u };
static const dak_capability_principal reaper_host = { 17u, 3u };
static const dak_capability_principal other_host = { 18u, 1u };

static dak_capability_handle issue(uint64_t rights, uint32_t resource_type,
                                   uint64_t object_id, uint64_t object_generation) {
    dak_capability_grant grant = {0};
    dak_capability_handle handle = {0};
    grant.resource_type = resource_type;
    grant.object_id = object_id;
    grant.object_generation = object_generation;
    grant.rights = rights;
    grant.range_begin = 0u;
    grant.range_end = 4096u;
    grant.byte_quota = 4096u;
    grant.operation_quota = 64u;
    grant.expires_at = 1000u;
    assert(dak_capability_issue_root(&ledger, authority, reaper_host, &grant, 1u, &handle) == DAK_CAPABILITY_OK);
    return handle;
}

static void test_effect_operation_mapping_is_precise(void) {
    dak_effect_requirement requirement;
    assert(dak_effect_requirement_for(DAK_EFFECT_FILESYSTEM_READ, &requirement) == DAK_CAPABILITY_OK);
    assert(requirement.resource_type == DAK_RESOURCE_STORAGE);
    assert(requirement.required_rights == DAK_CAP_READ);
    assert(dak_effect_requirement_for(DAK_EFFECT_PROCESS_SPAWN, &requirement) == DAK_CAPABILITY_OK);
    assert(requirement.resource_type == DAK_RESOURCE_PROCESS);
    assert(requirement.required_rights == DAK_CAP_EXECUTE);
    assert(dak_effect_requirement_for((dak_effect_operation)999, &requirement) == DAK_CAPABILITY_INVALID_ARGUMENT);
}

static void test_declared_effect_without_grant_is_not_authority(void) {
    dak_capability_ticket ticket;
    dak_capability_handle read_only;
    assert(dak_capability_ledger_init(&ledger, 1u, authority, NULL) == DAK_CAPABILITY_OK);
    read_only = issue(DAK_CAP_READ, DAK_RESOURCE_STORAGE, 51u, 7u);
    assert(dak_effect_reserve(&ledger, read_only, reaper_host,
        DAK_EFFECT_FILESYSTEM_WRITE, 51u, 7u, 0u, 32u, 1u, 2u, &ticket) ==
        DAK_CAPABILITY_ACCESS_DENIED);
    assert(dak_effect_reserve(&ledger, read_only, other_host,
        DAK_EFFECT_FILESYSTEM_READ, 51u, 7u, 0u, 32u, 1u, 2u, &ticket) ==
        DAK_CAPABILITY_ACCESS_DENIED);
}

static void test_operation_requires_exact_resource_generation_and_scope(void) {
    dak_capability_ticket ticket;
    dak_capability_handle storage;
    assert(dak_capability_ledger_init(&ledger, 1u, authority, NULL) == DAK_CAPABILITY_OK);
    storage = issue(DAK_CAP_READ | DAK_CAP_WRITE, DAK_RESOURCE_STORAGE, 61u, 4u);
    assert(dak_effect_reserve(&ledger, storage, reaper_host,
        DAK_EFFECT_FILESYSTEM_READ, 61u, 4u, 128u, 64u, 1u, 2u, &ticket) ==
        DAK_CAPABILITY_OK);
    assert(dak_effect_commit(&ledger, ticket, reaper_host, 32u) == DAK_CAPABILITY_OK);
    assert(dak_effect_reserve(&ledger, storage, reaper_host,
        DAK_EFFECT_FILESYSTEM_READ, 61u, 5u, 128u, 64u, 2u, 3u, &ticket) ==
        DAK_CAPABILITY_RESOURCE_MISMATCH);
    assert(dak_effect_reserve(&ledger, storage, reaper_host,
        DAK_EFFECT_FILESYSTEM_READ, 61u, 4u, 4096u, 64u, 2u, 3u, &ticket) ==
        DAK_CAPABILITY_SCOPE_MISMATCH);
}

int main(void) {
    test_effect_operation_mapping_is_precise();
    test_declared_effect_without_grant_is_not_authority();
    test_operation_requires_exact_resource_generation_and_scope();
    puts("DAK effect capability enforcement tests passed");
    return 0;
}
