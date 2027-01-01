#include "capability_ledger.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>

static const dak_capability_principal authority = {1u, 1u};
static const dak_capability_principal kernel_service = {2u, 1u};
static const dak_capability_principal compositor = {3u, 4u};
static const dak_capability_principal client = {4u, 2u};
static const dak_capability_principal other_client = {5u, 1u};

static dak_capability_ledger ledger;

static dak_capability_grant make_grant(
    uint32_t resource_type,
    uint64_t object_id,
    uint64_t object_generation,
    uint64_t rights,
    uint64_t range_begin,
    uint64_t range_end,
    uint64_t byte_quota,
    uint64_t operation_quota,
    uint64_t expires_at
) {
    dak_capability_grant grant = {0};
    grant.resource_type = resource_type;
    grant.object_id = object_id;
    grant.object_generation = object_generation;
    grant.rights = rights;
    grant.range_begin = range_begin;
    grant.range_end = range_end;
    grant.byte_quota = byte_quota;
    grant.operation_quota = operation_quota;
    grant.expires_at = expires_at;
    return grant;
}

static dak_capability_handle issue_root(
    dak_capability_grant grant,
    dak_capability_principal owner
) {
    dak_capability_handle handle = {0};
    assert(dak_capability_issue_root(
        &ledger, authority, owner, &grant, 1u, &handle
    ) == DAK_CAPABILITY_OK);
    return handle;
}

static void init_ledger(void) {
    assert(dak_capability_ledger_init(&ledger, 1u, authority, NULL) ==
           DAK_CAPABILITY_OK);
}

static dak_capability_grant parent_grant(void) {
    return make_grant(
        DAK_RESOURCE_EVENT_STREAM, 42u, 9u,
        DAK_CAP_WRITE | DAK_CAP_OBSERVE | DAK_CAP_DELEGATE,
        0u, 4096u, 4096u, 32u, 1000u
    );
}

static dak_capability_grant child_grant(void) {
    return make_grant(
        DAK_RESOURCE_EVENT_STREAM, 42u, 9u,
        DAK_CAP_WRITE,
        256u, 1024u, 256u, 8u, 900u
    );
}

static void test_kernel_only_root_issuance(void) {
    dak_capability_handle handle = {0};
    dak_capability_grant grant = parent_grant();
    init_ledger();

    assert(dak_capability_issue_root(
        &ledger, compositor, kernel_service, &grant, 1u, &handle
    ) == DAK_CAPABILITY_ACCESS_DENIED);
    assert(handle.slot == DAK_CAPABILITY_INVALID_SLOT);
    assert(dak_capability_issue_root(
        &ledger, authority, kernel_service, &grant, 1u, &handle
    ) == DAK_CAPABILITY_OK);
}

static void test_delegation_is_strict_attenuation(void) {
    dak_capability_handle root, child = {0};
    dak_capability_grant grant = child_grant();
    dak_capability_grant invalid;

    init_ledger();
    root = issue_root(parent_grant(), kernel_service);

    invalid = grant;
    invalid.rights |= DAK_CAP_EXECUTE;
    assert(dak_capability_delegate(
        &ledger, root, kernel_service, compositor, &invalid, 10u, &child
    ) == DAK_CAPABILITY_SCOPE_MISMATCH);

    invalid = grant;
    invalid.range_end = 8192u;
    assert(dak_capability_delegate(
        &ledger, root, kernel_service, compositor, &invalid, 10u, &child
    ) == DAK_CAPABILITY_SCOPE_MISMATCH);

    invalid = grant;
    invalid.object_id++;
    assert(dak_capability_delegate(
        &ledger, root, kernel_service, compositor, &invalid, 10u, &child
    ) == DAK_CAPABILITY_RESOURCE_MISMATCH);

    invalid = grant;
    invalid.expires_at = 1001u;
    assert(dak_capability_delegate(
        &ledger, root, kernel_service, compositor, &invalid, 10u, &child
    ) == DAK_CAPABILITY_SCOPE_MISMATCH);

    assert(dak_capability_delegate(
        &ledger, root, kernel_service, compositor, &grant, 10u, &child
    ) == DAK_CAPABILITY_OK);

    dak_capability_view view;
    assert(dak_capability_query(&ledger, root, kernel_service, &view) ==
           DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 3840u);
    assert(view.operations_remaining == 23u);
    assert(view.active_children == 1u);
    assert(dak_capability_query(&ledger, child, compositor, &view) ==
           DAK_CAPABILITY_OK);
    assert(view.grant.range_begin == 256u);
    assert(view.grant.range_end == 1024u);
    assert(view.bytes_remaining == 256u);
    assert(view.operations_remaining == 8u);
}

static void test_reserve_commit_refund_and_replay(void) {
    dak_capability_handle root, child;
    dak_capability_grant grant = child_grant();
    dak_capability_ticket ticket;
    dak_capability_view view;

    init_ledger();
    root = issue_root(parent_grant(), kernel_service);
    assert(dak_capability_delegate(
        &ledger, root, kernel_service, compositor, &grant, 10u, &child
    ) == DAK_CAPABILITY_OK);

    assert(dak_capability_reserve(
        &ledger, child, other_client, DAK_CAP_WRITE,
        DAK_RESOURCE_EVENT_STREAM, 42u, 9u, 256u, 64u, 1u, 20u, &ticket
    ) == DAK_CAPABILITY_ACCESS_DENIED);

    assert(dak_capability_reserve(
        &ledger, child, compositor, DAK_CAP_WRITE,
        DAK_RESOURCE_EVENT_STREAM, 42u, 9u, 1024u, 1u, 1u, 20u, &ticket
    ) == DAK_CAPABILITY_SCOPE_MISMATCH);

    assert(dak_capability_reserve(
        &ledger, child, compositor, DAK_CAP_WRITE,
        DAK_RESOURCE_EVENT_STREAM, 42u, 9u, 256u, 64u, 2u, 20u, &ticket
    ) == DAK_CAPABILITY_SEQUENCE_MISMATCH);

    assert(dak_capability_reserve(
        &ledger, child, compositor, DAK_CAP_WRITE,
        DAK_RESOURCE_EVENT_STREAM, 42u, 9u, 256u, 128u, 1u, 20u, &ticket
    ) == DAK_CAPABILITY_OK);

    dak_capability_ticket replay = ticket;
    assert(dak_capability_reserve(
        &ledger, child, compositor, DAK_CAP_WRITE,
        DAK_RESOURCE_EVENT_STREAM, 42u, 9u, 256u, 1u, 1u, 20u, &replay
    ) == DAK_CAPABILITY_SEQUENCE_MISMATCH);

    assert(dak_capability_query(&ledger, child, compositor, &view) ==
           DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 128u);
    assert(view.bytes_reserved == 128u);
    assert(view.operations_remaining == 7u);
    assert(view.operations_reserved == 1u);
    assert(view.next_sequence == 2u);

    assert(dak_capability_commit(&ledger, ticket, compositor, 64u) ==
           DAK_CAPABILITY_OK);
    assert(dak_capability_commit(&ledger, ticket, compositor, 64u) ==
           DAK_CAPABILITY_TICKET_INVALID);
    assert(dak_capability_query(&ledger, child, compositor, &view) ==
           DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 192u);
    assert(view.bytes_reserved == 0u);
    assert(view.operations_remaining == 7u);

    assert(dak_capability_reserve(
        &ledger, child, compositor, DAK_CAP_WRITE,
        DAK_RESOURCE_EVENT_STREAM, 42u, 9u, 300u, 32u, 2u, 21u, &ticket
    ) == DAK_CAPABILITY_OK);
    assert(dak_capability_abort(&ledger, ticket, compositor) ==
           DAK_CAPABILITY_OK);
    assert(dak_capability_abort(&ledger, ticket, compositor) ==
           DAK_CAPABILITY_TICKET_INVALID);
    assert(dak_capability_query(&ledger, child, compositor, &view) ==
           DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 192u);
    assert(view.operations_remaining == 7u);
    assert(view.next_sequence == 3u);
}

static void test_child_revocation_refunds_only_unused_escrow(void) {
    dak_capability_handle root, child;
    dak_capability_grant grant = child_grant();
    dak_capability_ticket ticket;
    dak_capability_view view;
    uint32_t revoked = 0u;

    init_ledger();
    root = issue_root(parent_grant(), kernel_service);
    assert(dak_capability_delegate(
        &ledger, root, kernel_service, compositor, &grant, 10u, &child
    ) == DAK_CAPABILITY_OK);
    assert(dak_capability_reserve(
        &ledger, child, compositor, DAK_CAP_WRITE,
        DAK_RESOURCE_EVENT_STREAM, 42u, 9u, 256u, 128u, 1u, 20u, &ticket
    ) == DAK_CAPABILITY_OK);
    assert(dak_capability_commit(&ledger, ticket, compositor, 64u) ==
           DAK_CAPABILITY_OK);

    assert(dak_capability_revoke(
        &ledger, child, compositor, 30u, &revoked
    ) == DAK_CAPABILITY_OK);
    assert(revoked == 1u);
    assert(dak_capability_query(&ledger, child, compositor, &view) ==
           DAK_CAPABILITY_STALE_HANDLE);
    assert(dak_capability_query(&ledger, root, kernel_service, &view) ==
           DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 4032u);
    assert(view.operations_remaining == 30u);
    assert(view.active_children == 0u);
}

static void test_parent_revocation_cascades_to_grandchildren(void) {
    dak_capability_handle root, child, grandchild;
    dak_capability_grant parent = make_grant(
        DAK_RESOURCE_IPC_ENDPOINT, 77u, 2u,
        DAK_CAP_READ | DAK_CAP_WRITE | DAK_CAP_DELEGATE,
        0u, 1000u, 1000u, 40u, 1000u
    );
    dak_capability_grant child_spec = make_grant(
        DAK_RESOURCE_IPC_ENDPOINT, 77u, 2u,
        DAK_CAP_READ | DAK_CAP_DELEGATE,
        100u, 900u, 500u, 10u, 900u
    );
    dak_capability_grant grandchild_spec = make_grant(
        DAK_RESOURCE_IPC_ENDPOINT, 77u, 2u,
        DAK_CAP_READ,
        200u, 400u, 100u, 2u, 800u
    );
    uint32_t revoked = 0u;

    init_ledger();
    root = issue_root(parent, kernel_service);
    assert(dak_capability_delegate(
        &ledger, root, kernel_service, compositor, &child_spec, 10u, &child
    ) == DAK_CAPABILITY_OK);
    assert(dak_capability_delegate(
        &ledger, child, compositor, client, &grandchild_spec, 20u, &grandchild
    ) == DAK_CAPABILITY_OK);

    assert(dak_capability_revoke(
        &ledger, root, kernel_service, 30u, &revoked
    ) == DAK_CAPABILITY_OK);
    assert(revoked == 3u);
    dak_capability_view view;
    assert(dak_capability_query(&ledger, root, kernel_service, &view) ==
           DAK_CAPABILITY_STALE_HANDLE);
    assert(dak_capability_query(&ledger, child, compositor, &view) ==
           DAK_CAPABILITY_STALE_HANDLE);
    assert(dak_capability_query(&ledger, grandchild, client, &view) ==
           DAK_CAPABILITY_STALE_HANDLE);
}

static void test_expiry_and_epoch_invalidation(void) {
    dak_capability_handle expiring, current;
    dak_capability_grant grant = make_grant(
        DAK_RESOURCE_STORAGE, 91u, 5u, DAK_CAP_READ | DAK_CAP_WRITE,
        0u, 4096u, 512u, 10u, 100u
    );
    uint32_t reaped = 0u;

    init_ledger();
    expiring = issue_root(grant, kernel_service);
    assert(dak_capability_reap_expired(&ledger, 100u, &reaped) ==
           DAK_CAPABILITY_OK);
    assert(reaped == 1u);
    dak_capability_view view;
    assert(dak_capability_query(&ledger, expiring, kernel_service, &view) ==
           DAK_CAPABILITY_STALE_HANDLE);

    grant.expires_at = 1000u;
    current = issue_root(grant, kernel_service);
    assert(dak_capability_advance_epoch(
        &ledger, compositor, 1u, 2u
    ) == DAK_CAPABILITY_ACCESS_DENIED);
    assert(dak_capability_advance_epoch(
        &ledger, authority, 1u, 2u
    ) == DAK_CAPABILITY_OK);
    assert(dak_capability_query(&ledger, current, kernel_service, &view) ==
           DAK_CAPABILITY_EPOCH_MISMATCH);
    assert(dak_capability_issue_root(
        &ledger, authority, kernel_service, &grant, 101u, &current
    ) == DAK_CAPABILITY_OK);
    assert(current.epoch == 2u);
}

static void test_reservation_capacity_is_bounded(void) {
    dak_capability_grant grant = make_grant(
        DAK_RESOURCE_MEMORY, 123u, 1u, DAK_CAP_READ | DAK_CAP_WRITE,
        0u, 4096u, 256u, 128u, 1000u
    );
    dak_capability_handle handle;
    dak_capability_ticket tickets[DAK_CAPABILITY_MAX_RESERVATIONS];
    init_ledger();
    handle = issue_root(grant, kernel_service);

    for (uint64_t sequence = 1u;
         sequence <= DAK_CAPABILITY_MAX_RESERVATIONS;
         ++sequence) {
        assert(dak_capability_reserve(
            &ledger, handle, kernel_service, DAK_CAP_WRITE,
            DAK_RESOURCE_MEMORY, 123u, 1u, 0u, 1u,
            sequence, 10u, &tickets[sequence - 1u]
        ) == DAK_CAPABILITY_OK);
    }
    dak_capability_ticket extra;
    assert(dak_capability_reserve(
        &ledger, handle, kernel_service, DAK_CAP_WRITE,
        DAK_RESOURCE_MEMORY, 123u, 1u, 0u, 1u,
        DAK_CAPABILITY_MAX_RESERVATIONS + 1u, 10u, &extra
    ) == DAK_CAPABILITY_TABLE_FULL);

    for (uint32_t index = 0u; index < DAK_CAPABILITY_MAX_RESERVATIONS; ++index) {
        assert(dak_capability_abort(&ledger, tickets[index], kernel_service) ==
               DAK_CAPABILITY_OK);
    }
    dak_capability_ledger_stats stats;
    assert(dak_capability_ledger_get_stats(&ledger, &stats) == DAK_CAPABILITY_OK);
    assert(stats.active_slots == 1u);
    assert(stats.active_reservations == 0u);
}

static void test_slot_reuse_changes_generation(void) {
    dak_capability_grant grant = parent_grant();
    dak_capability_handle first, second;
    dak_capability_view view;

    init_ledger();
    first = issue_root(grant, kernel_service);
    assert(dak_capability_revoke(
        &ledger, first, kernel_service, 2u, NULL
    ) == DAK_CAPABILITY_OK);
    second = issue_root(grant, kernel_service);
    assert(second.slot == first.slot);
    assert(second.generation == first.generation + 1u);
    assert(dak_capability_query(&ledger, first, kernel_service, &view) ==
           DAK_CAPABILITY_STALE_HANDLE);
    assert(dak_capability_query(&ledger, second, kernel_service, &view) ==
           DAK_CAPABILITY_OK);
}

static void test_authority_forced_revocation(void) {
    dak_capability_handle root, child;
    dak_capability_grant grant = child_grant();
    dak_capability_view view;
    uint32_t revoked = 0u;

    init_ledger();
    root = issue_root(parent_grant(), kernel_service);
    assert(dak_capability_delegate(
        &ledger, root, kernel_service, compositor, &grant, 10u, &child
    ) == DAK_CAPABILITY_OK);

    assert(dak_capability_revoke_as_authority(
        &ledger, compositor, child, 20u, &revoked
    ) == DAK_CAPABILITY_ACCESS_DENIED);
    assert(revoked == 0u);

    assert(dak_capability_revoke_as_authority(
        &ledger, authority, child, 20u, &revoked
    ) == DAK_CAPABILITY_OK);
    assert(revoked == 1u);

    assert(dak_capability_query(&ledger, child, compositor, &view) ==
           DAK_CAPABILITY_STALE_HANDLE);
    assert(dak_capability_query(&ledger, root, kernel_service, &view) ==
           DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 4096u);
    assert(view.operations_remaining == 31u);
}

static void test_invalid_inputs_and_expired_issue(void) {
    dak_capability_grant grant = parent_grant();
    dak_capability_handle handle;
    init_ledger();
    grant.rights |= UINT64_C(1) << 63;
    assert(dak_capability_issue_root(
        &ledger, authority, kernel_service, &grant, 1u, &handle
    ) == DAK_CAPABILITY_INVALID_ARGUMENT);
    grant = parent_grant();
    assert(dak_capability_issue_root(
        &ledger, authority, kernel_service, &grant, 1000u, &handle
    ) == DAK_CAPABILITY_INVALID_ARGUMENT);
}


static void test_one_shot_consume_composes_reserve_and_commit(void) {
    dak_capability_handle handle;
    dak_capability_grant grant = make_grant(
        DAK_RESOURCE_MEMORY, 456u, 3u, DAK_CAP_READ | DAK_CAP_WRITE,
        0u, 1024u, 256u, 8u, 1000u
    );
    dak_capability_view view;

    init_ledger();
    handle = issue_root(grant, kernel_service);
    assert(dak_capability_consume(
        &ledger, handle, kernel_service, DAK_CAP_WRITE,
        DAK_RESOURCE_MEMORY, 456u, 3u, 64u, 128u, 96u, 1u, 10u
    ) == DAK_CAPABILITY_OK);
    assert(dak_capability_query(&ledger, handle, kernel_service, &view) ==
           DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 160u);
    assert(view.bytes_reserved == 0u);
    assert(view.operations_remaining == 7u);
    assert(view.operations_reserved == 0u);
    assert(view.next_sequence == 2u);
}

static void test_one_shot_consume_rejects_oversized_actual_before_reserve(void) {
    dak_capability_handle handle;
    dak_capability_grant grant = make_grant(
        DAK_RESOURCE_MEMORY, 457u, 3u, DAK_CAP_WRITE,
        0u, 1024u, 256u, 8u, 1000u
    );
    dak_capability_view view;

    init_ledger();
    handle = issue_root(grant, kernel_service);
    assert(dak_capability_consume(
        &ledger, handle, kernel_service, DAK_CAP_WRITE,
        DAK_RESOURCE_MEMORY, 457u, 3u, 64u, 128u, 129u, 1u, 10u
    ) == DAK_CAPABILITY_QUOTA_EXCEEDED);
    assert(dak_capability_query(&ledger, handle, kernel_service, &view) ==
           DAK_CAPABILITY_OK);
    assert(view.bytes_remaining == 256u);
    assert(view.bytes_reserved == 0u);
    assert(view.operations_remaining == 8u);
    assert(view.next_sequence == 1u);
}

int main(void) {
    test_kernel_only_root_issuance();
    test_one_shot_consume_composes_reserve_and_commit();
    test_one_shot_consume_rejects_oversized_actual_before_reserve();
    test_delegation_is_strict_attenuation();
    test_reserve_commit_refund_and_replay();
    test_child_revocation_refunds_only_unused_escrow();
    test_parent_revocation_cascades_to_grandchildren();
    test_expiry_and_epoch_invalidation();
    test_reservation_capacity_is_bounded();
    test_slot_reuse_changes_generation();
    test_authority_forced_revocation();
    test_invalid_inputs_and_expired_issue();
    test_extended_resource_domains_are_valid();
    puts("DAK capability-ledger v1: all native contract tests passed");
    return 0;
}
