#ifdef NDEBUG
#undef NDEBUG
#endif

#include "duck/runtime_capability_completion.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static duck_rcc_request make_request(const char *request_id)
{
    duck_rcc_request request;
    memset(&request, 0, sizeof(request));
    (void)snprintf(request.request_id, sizeof(request.request_id), "%s", request_id);
    (void)snprintf(request.feature_id, sizeof(request.feature_id), "%s",
                   "settings.audio.headphones.advanced");
    (void)snprintf(request.target_device_id, sizeof(request.target_device_id), "%s",
                   "audio-endpoint-headphones");
    (void)snprintf(request.contract_version, sizeof(request.contract_version), "%s",
                   "DABI64/v1");
    request.target_device_generation = 1u;
    request.target_layer = DUCK_RCC_LAYER_USERLAND;
    request.budget.max_memory_bytes = 8u * 1024u * 1024u;
    request.budget.max_cpu_ms = 1500u;
    request.budget.deadline_ms = 15000u;
    request.budget.max_output_bytes = 8u * 1024u * 1024u;
    request.required_capability_count = 1u;
    (void)snprintf(request.required_capabilities[0],
                   sizeof(request.required_capabilities[0]), "%s",
                   "audio.endpoint.inspect");
    return request;
}

static duck_rcc_device make_audio_device(void)
{
    duck_rcc_device device;
    memset(&device, 0, sizeof(device));
    (void)snprintf(device.instance_id, sizeof(device.instance_id), "%s",
                   "audio-endpoint-headphones");
    (void)snprintf(device.display_name, sizeof(device.display_name), "%s",
                   "Test headphones");
    (void)snprintf(device.provider_id, sizeof(device.provider_id), "%s",
                   "host.wasapi.test");
    device.device_class = DUCK_RCC_CLASS_AUDIO;
    device.state = DUCK_RCC_DEVICE_BOUND;
    device.generation = 1u;
    device.revision = 1u;
    device.operation_count = 2u;
    (void)snprintf(device.operations[0], sizeof(device.operations[0]), "%s",
                   "audio.endpoint.inspect");
    (void)snprintf(device.operations[1], sizeof(device.operations[1]), "%s",
                   "audio.endpoint.pcm_output");
    return device;
}

static duck_rcc_module_receipt make_receipt(uint64_t handle, uint64_t generation)
{
    duck_rcc_module_receipt receipt;
    memset(&receipt, 0, sizeof(receipt));
    (void)snprintf(receipt.feature_id, sizeof(receipt.feature_id), "%s",
                   "settings.audio.headphones.advanced");
    (void)snprintf(receipt.module_id, sizeof(receipt.module_id), "headphone-settings-%llu",
                   (unsigned long long)generation);
    (void)snprintf(receipt.abi_version, sizeof(receipt.abi_version), "%s", "DABI64/v1");
    (void)snprintf(receipt.artifact_digest, sizeof(receipt.artifact_digest),
                   "%064x", (unsigned int)generation);
    (void)snprintf(receipt.backend_id, sizeof(receipt.backend_id), "%s", "linux.bwrap.worker.v1");
    (void)snprintf(receipt.sandbox_profile_id, sizeof(receipt.sandbox_profile_id), "%s",
                   "rcc-userland-no-network.v1");
    receipt.module_handle = handle;
    receipt.new_generation = generation;
    receipt.userland_only = 1u;
    receipt.contract_verified = 1u;
    receipt.provenance_verified = 1u;
    receipt.sandbox_verified = 1u;
    receipt.network_disabled = 1u;
    receipt.tests_passed = 1u;
    receipt.capability_grants_verified = 1u;
    receipt.user_approved = 1u;
    receipt.rollback_ready = 1u;
    return receipt;
}

static void test_tasks_and_idempotency(void)
{
    static duck_rcc_runtime runtime;
    duck_rcc_request request = make_request("headphone-settings-request-1");
    duck_rcc_request conflict = request;
    uint64_t id = 0u;
    uint64_t generation = 0u;
    uint64_t duplicate_id = 0u;
    uint64_t duplicate_generation = 0u;
    duck_rcc_task snapshot;

    assert(duck_rcc_runtime_init(&runtime) == DUCK_RCC_OK);
    assert(duck_rcc_submit(&runtime, &request, 1000u, &id, &generation) == DUCK_RCC_OK);
    assert(id != 0u && generation != 0u);
    assert(runtime.task_count == 1u);

    assert(duck_rcc_submit(&runtime, &request, 1001u, &duplicate_id,
                           &duplicate_generation) == DUCK_RCC_EXISTING_REQUEST);
    assert(duplicate_id == id && duplicate_generation == generation);
    assert(runtime.task_count == 1u);

    conflict.budget.max_cpu_ms += 1u;
    assert(duck_rcc_submit(&runtime, &conflict, 1002u, &duplicate_id,
                           &duplicate_generation) == DUCK_RCC_CONFLICT);

    request.target_layer = DUCK_RCC_LAYER_KERNEL;
    assert(duck_rcc_submit(&runtime, &request, 1003u, &duplicate_id,
                           &duplicate_generation) == DUCK_RCC_INVALID_REQUEST);
    request = make_request("headphone-settings-request-1");
    (void)snprintf(request.required_capabilities[0],
                   sizeof(request.required_capabilities[0]), "%s", "audio.*");
    assert(duck_rcc_submit(&runtime, &request, 1003u, &duplicate_id,
                           &duplicate_generation) == DUCK_RCC_INVALID_REQUEST);
    request = make_request("headphone-settings-request-1");

    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_REQUESTED,
                               DUCK_RCC_TASK_ACTIVE, 1002u, DUCK_RCC_OK)
           == DUCK_RCC_INVALID_TRANSITION);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_REQUESTED,
                               DUCK_RCC_TASK_RESOLVING, 1002u, DUCK_RCC_OK) == DUCK_RCC_OK);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_RESOLVING,
                               DUCK_RCC_TASK_CONTRACTING, 1003u, DUCK_RCC_OK) == DUCK_RCC_OK);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_CONTRACTING,
                               DUCK_RCC_TASK_AWAITING_CLARIFICATION, 1004u,
                               DUCK_RCC_OK) == DUCK_RCC_OK);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_AWAITING_CLARIFICATION,
                               DUCK_RCC_TASK_CONTRACTING, 1005u, DUCK_RCC_OK) == DUCK_RCC_OK);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_CONTRACTING,
                               DUCK_RCC_TASK_GENERATING, 1006u, DUCK_RCC_OK) == DUCK_RCC_OK);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_GENERATING,
                               DUCK_RCC_TASK_BUILDING, 1007u, DUCK_RCC_OK) == DUCK_RCC_OK);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_BUILDING,
                               DUCK_RCC_TASK_VERIFYING, 1008u, DUCK_RCC_OK) == DUCK_RCC_OK);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_VERIFYING,
                               DUCK_RCC_TASK_AWAITING_APPROVAL, 1009u, DUCK_RCC_OK) == DUCK_RCC_OK);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_AWAITING_APPROVAL,
                               DUCK_RCC_TASK_STAGING, 1010u, DUCK_RCC_OK) == DUCK_RCC_OK);
    assert(duck_rcc_transition(&runtime, id, generation, DUCK_RCC_TASK_STAGING,
                               DUCK_RCC_TASK_ACTIVE, 1011u, DUCK_RCC_OK) == DUCK_RCC_OK);

    assert(duck_rcc_task_get(&runtime, id, &snapshot) == DUCK_RCC_OK);
    assert(snapshot.state == DUCK_RCC_TASK_ACTIVE);
    assert(duck_rcc_task_forget(&runtime, id, generation) == DUCK_RCC_OK);
    assert(runtime.task_count == 0u);
    assert(duck_rcc_task_get(&runtime, id, &snapshot) == DUCK_RCC_NOT_FOUND);

    assert(strcmp(duck_rcc_status_name(DUCK_RCC_AUDIT_FULL), "audit_full") == 0);
    assert(strcmp(duck_rcc_task_state_name(DUCK_RCC_TASK_AWAITING_APPROVAL),
                  "awaiting_approval") == 0);
    assert(duck_rcc_next_state(DUCK_RCC_TASK_RESOLVING, "contract") ==
           DUCK_RCC_TASK_CONTRACTING);
}

static void test_inventory_tracks_only_advertised_operations(void)
{
    static duck_rcc_runtime runtime;
    duck_rcc_device device = make_audio_device();
    uint64_t revision = 0u;
    size_t audit_count = 0u;
    duck_rcc_device snapshot;
    assert(duck_rcc_runtime_init(&runtime) == DUCK_RCC_OK);
    assert(duck_rcc_inventory_replace(&runtime, &device, 1u, 0u, &revision) == DUCK_RCC_OK);
    assert(revision == 1u);
    audit_count = runtime.journal.count;
    assert(duck_rcc_inventory_replace(&runtime, &device, 1u, revision, &revision) == DUCK_RCC_OK);
    assert(revision == 1u);
    assert(runtime.journal.count == audit_count);
    assert(duck_rcc_inventory_device_get(&runtime, device.instance_id, &snapshot) == DUCK_RCC_OK);
    assert(snapshot.generation == 1u);
    assert(snapshot.device_class == DUCK_RCC_CLASS_AUDIO);
    assert(duck_rcc_inventory_supports(&runtime, device.instance_id, 1u,
                                       "audio.endpoint.inspect") == 1);
    assert(duck_rcc_inventory_supports(&runtime, device.instance_id, 1u,
                                       "audio.endpoint.pcm_output") == 1);
    assert(duck_rcc_inventory_supports(&runtime, device.instance_id, 1u,
                                       "audio.endpoint.equalizer") == 0);
    assert(duck_rcc_inventory_supports(&runtime, device.instance_id, 2u,
                                       "audio.endpoint.inspect") == 0);

    device.generation = 0u;
    assert(duck_rcc_inventory_replace(&runtime, &device, 1u, revision, &revision)
           == DUCK_RCC_INVALID_ARGUMENT);
    device = make_audio_device();
    (void)snprintf(device.operations[1], sizeof(device.operations[1]), "%s",
                   "audio.endpoint.*");
    assert(duck_rcc_inventory_replace(&runtime, &device, 1u, revision, &revision)
           == DUCK_RCC_INVALID_ARGUMENT);
    device = make_audio_device();
    (void)snprintf(device.operations[1], sizeof(device.operations[1]), "%s",
                   device.operations[0]);
    assert(duck_rcc_inventory_replace(&runtime, &device, 1u, revision, &revision)
           == DUCK_RCC_INVALID_ARGUMENT);
}

static int test_receipt_verifier(const duck_rcc_module_receipt *receipt, void *context)
{
    const uint64_t expected_generation = context != NULL
        ? *(const uint64_t *)context
        : 0u;
    return receipt != NULL && receipt->module_handle != 0u &&
           receipt->new_generation >= expected_generation &&
           receipt->provenance_verified == 1u &&
           receipt->sandbox_verified == 1u;
}

static void test_module_generation_switch_leases_and_rollback(void)
{
    static duck_rcc_runtime runtime;
    duck_rcc_module_receipt first = make_receipt(77u, 1u);
    duck_rcc_module_receipt second = make_receipt(78u, 2u);
    duck_rcc_module_receipt denied = make_receipt(79u, 3u);
    uint64_t old_handle = 0u;
    uint64_t handle = 0u;
    uint64_t generation = 0u;
    uint64_t failed_handle = 0u;
    const uint64_t minimum_generation = 1u;

    assert(duck_rcc_runtime_init(&runtime) == DUCK_RCC_OK);
    assert(duck_rcc_runtime_set_receipt_verifier(
        &runtime, test_receipt_verifier, (void *)&minimum_generation) == DUCK_RCC_OK);
    assert(duck_rcc_runtime_set_receipt_verifier(
        &runtime, test_receipt_verifier, (void *)&minimum_generation) == DUCK_RCC_CONFLICT);
    denied.abi_version[0] = 'X';
    assert(duck_rcc_module_activate(&runtime, &denied, 0u, 100u, &old_handle)
           == DUCK_RCC_MODULE_NOT_VERIFIED);
    denied = make_receipt(79u, 3u);
    denied.userland_only = 0u;
    assert(duck_rcc_module_activate(&runtime, &denied, 0u, 100u, &old_handle)
           == DUCK_RCC_MODULE_NOT_VERIFIED);
    assert(duck_rcc_module_activate(&runtime, &first, 0u, 101u, &old_handle) == DUCK_RCC_OK);
    assert(old_handle == 0u);
    assert(duck_rcc_module_acquire(&runtime, first.feature_id, &handle, &generation)
           == DUCK_RCC_OK);
    assert(handle == 77u && generation == 1u);

    assert(duck_rcc_module_activate(&runtime, &second, 1u, 102u, &old_handle)
           == DUCK_RCC_OK);
    assert(old_handle == 0u);
    assert(duck_rcc_module_retire_previous(&runtime, first.feature_id, &old_handle)
           == DUCK_RCC_MODULE_BUSY);
    assert(duck_rcc_module_release(&runtime, first.feature_id, 1u) == DUCK_RCC_OK);
    assert(duck_rcc_module_retire_previous(&runtime, first.feature_id, &old_handle)
           == DUCK_RCC_OK);
    assert(old_handle == 77u);

    assert(duck_rcc_module_acquire(&runtime, first.feature_id, &handle, &generation)
           == DUCK_RCC_OK);
    assert(handle == 78u && generation == 2u);
    assert(duck_rcc_module_rollback(&runtime, first.feature_id, 2u, 103u,
                                    &failed_handle) == DUCK_RCC_OK);
    assert(failed_handle == 78u);
    assert(duck_rcc_module_release(&runtime, first.feature_id, 2u) == DUCK_RCC_OK);
    assert(duck_rcc_module_acquire(&runtime, first.feature_id, &handle, &generation)
           == DUCK_RCC_OK);
    assert(handle == 77u && generation == 1u);
    assert(duck_rcc_module_release(&runtime, first.feature_id, 1u) == DUCK_RCC_OK);
    assert(duck_rcc_module_retire_previous(&runtime, first.feature_id, &old_handle)
           == DUCK_RCC_OK);
    assert(old_handle == 78u);
}

static void test_audit_exhaustion_fails_closed(void)
{
    static duck_rcc_runtime runtime;
    duck_rcc_request request = make_request("must-not-commit-after-audit-full");
    dak_event_input event;
    uint64_t id = 0u;
    uint64_t generation = 0u;
    memset(&event, 0, sizeof(event));
    event.monotonic_ticks = 10u;
    event.subsystem = DUCK_RCC_SUBSYSTEM_ID;
    event.code = 1u;
    event.severity = DAK_EVENT_INFO;
    (void)snprintf(event.message, sizeof(event.message), "%s", "fill.audit");
    assert(duck_rcc_runtime_init(&runtime) == DUCK_RCC_OK);
    while (dak_event_journal_append(&runtime.journal, &event, NULL) ==
           DAK_EVENT_JOURNAL_OK) {
        event.monotonic_ticks += 1u;
    }
    assert(runtime.journal.count == DUCK_RCC_JOURNAL_RECORDS);
    assert(duck_rcc_submit(&runtime, &request, 1000u, &id, &generation)
           == DUCK_RCC_AUDIT_FULL);
    assert(runtime.task_count == 0u);
}

int main(void)
{
    test_tasks_and_idempotency();
    test_inventory_tracks_only_advertised_operations();
    test_module_generation_switch_leases_and_rollback();
    test_audit_exhaustion_fails_closed();
    puts("Duck Runtime Capability Completion native tests passed.");
    return 0;
}
