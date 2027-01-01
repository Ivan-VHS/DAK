#include <dak/anthem_app_runtime.h>

#include <assert.h>
#include <stdio.h>
#include <string.h>

enum {
    CAP_FILES_READ = 1u << 0,
    CAP_FILES_WRITE = 1u << 1,
    CAP_NETWORK = 1u << 2
};

static anthem_app_manifest_v1 sample_manifest(void)
{
    anthem_app_manifest_v1 manifest;

    memset(&manifest, 0, sizeof(manifest));
    (void)memcpy(manifest.id, "dak.files", sizeof("dak.files"));
    manifest.required_capabilities = CAP_FILES_READ;
    manifest.optional_capabilities = CAP_FILES_WRITE | CAP_NETWORK;
    return manifest;
}

static uint32_t register_sample(anthem_app_runtime_v1 *runtime)
{
    anthem_app_manifest_v1 manifest = sample_manifest();
    uint32_t slot = UINT32_MAX;

    assert(anthem_app_runtime_register(runtime, &manifest, &slot) == ANTHEM_APP_OK);
    assert(slot < ANTHEM_APP_RUNTIME_MAX_APPS);
    return slot;
}

static anthem_app_ticket_v1 launch_sample(
    anthem_app_runtime_v1 *runtime,
    uint32_t slot)
{
    anthem_app_ticket_v1 ticket;
    const uint32_t grants = CAP_FILES_READ | CAP_FILES_WRITE;

    memset(&ticket, 0, sizeof(ticket));
    assert(anthem_app_runtime_request_launch(
        runtime, slot, grants, true, UINT64_C(7), &ticket) == ANTHEM_APP_OK);
    return ticket;
}

static void test_registration_validation(void)
{
    anthem_app_runtime_v1 runtime;
    anthem_app_manifest_v1 manifest = sample_manifest();
    uint32_t slot = 0u;

    anthem_app_runtime_init(&runtime);
    assert(anthem_app_runtime_register(&runtime, &manifest, &slot) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_register(&runtime, &manifest, &slot) == ANTHEM_APP_ERR_DUPLICATE);

    manifest.id[0] = '\0';
    assert(anthem_app_runtime_register(&runtime, &manifest, &slot) == ANTHEM_APP_ERR_INVALID_ID);

    manifest = sample_manifest();
    manifest.required_capabilities |= UINT32_C(0x80000000);
    assert(anthem_app_runtime_register(&runtime, &manifest, &slot) == ANTHEM_APP_ERR_INVALID_ID);

    assert(anthem_app_runtime_register(NULL, &manifest, &slot) == ANTHEM_APP_ERR_NULL);
}

static void test_launch_requires_consent_and_required_capabilities(void)
{
    anthem_app_runtime_v1 runtime;
    const uint32_t slot = (anthem_app_runtime_init(&runtime), register_sample(&runtime));
    anthem_app_ticket_v1 ticket;

    memset(&ticket, 0, sizeof(ticket));
    assert(anthem_app_runtime_request_launch(
        &runtime, slot, CAP_FILES_READ, false, UINT64_C(7), &ticket) == ANTHEM_APP_ERR_DENIED);
    assert(anthem_app_runtime_request_launch(
        &runtime, slot, CAP_FILES_WRITE, true, UINT64_C(7), &ticket) == ANTHEM_APP_ERR_DENIED);
    assert(anthem_app_runtime_request_launch(
        &runtime, slot, CAP_FILES_READ | UINT32_C(0x40000000),
        true, UINT64_C(7), &ticket) == ANTHEM_APP_ERR_INVALID_ARGUMENT);
    assert(anthem_app_runtime_request_launch(
        &runtime, slot, CAP_FILES_READ, true, UINT64_C(7), &ticket) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_mark_running(&runtime, ticket) == ANTHEM_APP_OK);
}

static void test_lifecycle_suspend_resume_and_no_privilege_escalation(void)
{
    anthem_app_runtime_v1 runtime;
    uint32_t slot;
    anthem_app_ticket_v1 ticket;
    anthem_app_snapshot_v1 snapshot;

    anthem_app_runtime_init(&runtime);
    slot = register_sample(&runtime);
    ticket = launch_sample(&runtime, slot);

    assert(anthem_app_runtime_mark_running(&runtime, ticket) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_suspend(&runtime, ticket) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_resume(
        &runtime, ticket, CAP_FILES_READ, UINT64_C(7)) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_suspend(&runtime, ticket) == ANTHEM_APP_OK);

    assert(anthem_app_runtime_resume(
        &runtime, ticket, CAP_FILES_READ | CAP_NETWORK,
        UINT64_C(7)) == ANTHEM_APP_ERR_DENIED);
    assert(anthem_app_runtime_resume(
        &runtime, ticket, CAP_FILES_READ, UINT64_C(8)) == ANTHEM_APP_ERR_STALE_TICKET);

    assert(anthem_app_runtime_snapshot(&runtime, slot, &snapshot) == ANTHEM_APP_OK);
    assert(snapshot.state == (uint32_t)ANTHEM_APP_STATE_SUSPENDED);
    assert(snapshot.granted_capabilities == CAP_FILES_READ);
    assert(anthem_app_runtime_mark_stopped(&runtime, ticket) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_snapshot(&runtime, slot, &snapshot) == ANTHEM_APP_OK);
    assert(snapshot.state == (uint32_t)ANTHEM_APP_STATE_STOPPED);
    assert(snapshot.granted_capabilities == 0u);
}

static void test_revoking_required_capability_suspends_the_app(void)
{
    anthem_app_runtime_v1 runtime;
    uint32_t slot;
    anthem_app_ticket_v1 ticket;
    anthem_app_snapshot_v1 snapshot;

    anthem_app_runtime_init(&runtime);
    slot = register_sample(&runtime);
    ticket = launch_sample(&runtime, slot);
    assert(anthem_app_runtime_mark_running(&runtime, ticket) == ANTHEM_APP_OK);

    assert(anthem_app_runtime_revoke(
        &runtime, ticket, CAP_FILES_READ) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_revoke(
        &runtime, ticket, 0u) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_snapshot(&runtime, slot, &snapshot) == ANTHEM_APP_OK);
    assert(snapshot.state == (uint32_t)ANTHEM_APP_STATE_SUSPENDED);
    assert(snapshot.granted_capabilities == 0u);
    assert(anthem_app_runtime_resume(
        &runtime, ticket, 0u, UINT64_C(7)) == ANTHEM_APP_ERR_DENIED);
    assert(anthem_app_runtime_mark_stopped(&runtime, ticket) == ANTHEM_APP_OK);
}

static void test_crash_cleanup_and_stale_generation(void)
{
    anthem_app_runtime_v1 runtime;
    uint32_t slot;
    anthem_app_ticket_v1 first;
    anthem_app_ticket_v1 second;
    anthem_app_snapshot_v1 snapshot;

    anthem_app_runtime_init(&runtime);
    slot = register_sample(&runtime);
    first = launch_sample(&runtime, slot);
    assert(anthem_app_runtime_mark_running(&runtime, first) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_mark_crashed(&runtime, first) == ANTHEM_APP_OK);
    assert(anthem_app_runtime_snapshot(&runtime, slot, &snapshot) == ANTHEM_APP_OK);
    assert(snapshot.state == (uint32_t)ANTHEM_APP_STATE_CRASHED);
    assert(snapshot.granted_capabilities == 0u);

    assert(anthem_app_runtime_mark_stopped(&runtime, first) == ANTHEM_APP_OK);
    second = launch_sample(&runtime, slot);
    assert(second.generation != first.generation);
    assert(anthem_app_runtime_mark_running(&runtime, first) == ANTHEM_APP_ERR_STALE_TICKET);
    assert(anthem_app_runtime_mark_running(&runtime, second) == ANTHEM_APP_OK);
}

int main(void)
{
    test_registration_validation();
    test_launch_requires_consent_and_required_capabilities();
    test_lifecycle_suspend_resume_and_no_privilege_escalation();
    test_revoking_required_capability_suspends_the_app();
    test_crash_cleanup_and_stale_generation();
    (void)puts("DAK ANTHEM application lifecycle contract v1: all tests passed");
    return 0;
}
