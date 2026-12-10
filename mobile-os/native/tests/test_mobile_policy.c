#include <dak/mobile_policy.h>

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_context_hysteresis(void)
{
    dak_mobile_context_state_v1 state = {0};
    dak_mobile_context_input_v1 input = {0};
    uint32_t quiet = 0u;

    input.observed_sources = DAK_CONTEXT_SOURCE_BLUETOOTH_BEACON |
        DAK_CONTEXT_SOURCE_CALENDAR | DAK_CONTEXT_SOURCE_STATIONARY_MOTION;
    input.active_sources = DAK_CONTEXT_SOURCE_BLUETOOTH_BEACON | DAK_CONTEXT_SOURCE_CALENDAR;
    input.monotonic_ms = 1000u;
    input.enter_hold_ms = DAK_MOBILE_CONTEXT_MIN_HOLD_MS;
    input.exit_hold_ms = DAK_MOBILE_CONTEXT_MIN_HOLD_MS;
    assert(dak_mobile_context_update(&state, &input, &quiet) == DAK_MOBILE_OK);
    assert(quiet == 0u);

    input.monotonic_ms += DAK_MOBILE_CONTEXT_MIN_HOLD_MS - 1u;
    assert(dak_mobile_context_update(&state, &input, &quiet) == DAK_MOBILE_OK);
    assert(quiet == 0u);
    input.monotonic_ms += 1u;
    assert(dak_mobile_context_update(&state, &input, &quiet) == DAK_MOBILE_OK);
    assert(quiet == 1u);

    input.active_sources = DAK_CONTEXT_SOURCE_BLUETOOTH_BEACON;
    input.monotonic_ms += 1u;
    assert(dak_mobile_context_update(&state, &input, &quiet) == DAK_MOBILE_OK);
    input.monotonic_ms += DAK_MOBILE_CONTEXT_MIN_HOLD_MS - 1u;
    assert(dak_mobile_context_update(&state, &input, &quiet) == DAK_MOBILE_OK);
    assert(quiet == 1u);
    input.monotonic_ms += 1u;
    assert(dak_mobile_context_update(&state, &input, &quiet) == DAK_MOBILE_OK);
    assert(quiet == 0u);

    input.monotonic_ms -= 1u;
    assert(dak_mobile_context_update(&state, &input, &quiet) == DAK_MOBILE_STATE_CONFLICT);
    input.active_sources = DAK_CONTEXT_SOURCE_CALENDAR | DAK_CONTEXT_SOURCE_BLUETOOTH_BEACON;
    input.monotonic_ms += 1000u;
    input.active_sources |= UINT32_C(1) << 20;
    assert(dak_mobile_context_update(&state, &input, &quiet) == DAK_MOBILE_OUT_OF_RANGE);
    state.initialized = 2u;
    input.active_sources = 0u;
    input.monotonic_ms += 1000u;
    assert(dak_mobile_context_update(&state, &input, &quiet) == DAK_MOBILE_OUT_OF_RANGE);
}

static void test_outbox_cancel_and_send_boundary(void)
{
    dak_mobile_outbox_item_v1 item = {0};
    assert(dak_mobile_outbox_enqueue(&item, 42u, 100u, 5000u) == DAK_MOBILE_OK);
    assert(dak_mobile_outbox_cancel(&item) == DAK_MOBILE_OK);
    assert(item.state == (uint32_t)DAK_OUTBOX_CANCELLED);
    assert(dak_mobile_outbox_claim(&item) == DAK_MOBILE_STATE_CONFLICT);

    assert(dak_mobile_outbox_enqueue(&item, 43u, 1000u, 10000u) == DAK_MOBILE_OK);
    assert(dak_mobile_outbox_poll(&item, 10999u) == DAK_MOBILE_OK);
    assert(item.state == (uint32_t)DAK_OUTBOX_QUEUED);
    assert(dak_mobile_outbox_poll(&item, 11000u) == DAK_MOBILE_OK);
    assert(item.state == (uint32_t)DAK_OUTBOX_READY);
    assert(dak_mobile_outbox_claim(&item) == DAK_MOBILE_OK);
    assert(dak_mobile_outbox_cancel(&item) == DAK_MOBILE_STATE_CONFLICT);
    assert(dak_mobile_outbox_complete(&item, 1u) == DAK_MOBILE_OK);
    assert(item.state == (uint32_t)DAK_OUTBOX_SENT);
    assert(dak_mobile_outbox_enqueue(&item, 44u, UINT64_MAX - 1u, 5000u) == DAK_MOBILE_OUT_OF_RANGE);
    item.state = 99u;
    assert(dak_mobile_outbox_enqueue(&item, 45u, 20000u, 5000u) == DAK_MOBILE_OUT_OF_RANGE);
}

static void test_power_budgets(void)
{
    dak_mobile_power_request_v1 request = {0};
    dak_mobile_power_grant_v1 grant;

    request.job_class = (uint32_t)DAK_JOB_SYNC;
    request.battery_permille = 100u;
    request.thermal_state = (uint32_t)DAK_THERMAL_NORMAL;
    request.requested_runtime_ms = 5000u;
    request.requested_bytes = 10000u;
    request.remaining_runtime_ms = 4000u;
    request.remaining_bytes = 8000u;
    request.metered_network = 1u;
    assert(dak_mobile_power_evaluate(&request, &grant) == DAK_MOBILE_OK);
    assert(grant.granted == 0u);
    assert((grant.reason_mask & DAK_POWER_REASON_LOW_BATTERY) != 0u);
    assert((grant.reason_mask & DAK_POWER_REASON_METERED) != 0u);

    request.job_class = (uint32_t)DAK_JOB_CRITICAL_NOTIFICATION;
    assert(dak_mobile_power_evaluate(&request, &grant) == DAK_MOBILE_OK);
    assert(grant.granted == 1u);
    assert(grant.runtime_ms == 4000u);
    assert(grant.bytes == 8000u);

    request.remaining_bytes = 0u;
    assert(dak_mobile_power_evaluate(&request, &grant) == DAK_MOBILE_OK);
    assert(grant.granted == 0u);
    assert((grant.reason_mask & DAK_POWER_REASON_BYTE_BUDGET) != 0u);
}

static void test_ghost_collections(void)
{
    dak_mobile_file_link_v1 links[4];
    size_t count = 0u;
    size_t marked = 0u;
    memset(links, 0, sizeof(links));

    assert(dak_mobile_collection_add(links, 4u, &count, 10u, 20u, 1u) == DAK_MOBILE_OK);
    assert(count == 1u);
    assert(dak_mobile_collection_add(links, 4u, &count, 10u, 20u, 1u) == DAK_MOBILE_STATE_CONFLICT);
    assert(dak_mobile_collection_add(links, 4u, &count, 11u, 20u, 0u) == DAK_MOBILE_NOT_READY);
    assert(dak_mobile_collection_add(links, 4u, &count, 12u, 21u, 1u) == DAK_MOBILE_OK);
    assert(dak_mobile_collection_mark_original_deleted(links, 4u, count, 10u, &marked) == DAK_MOBILE_OK);
    assert(marked == 1u);
    assert((links[0].flags & DAK_FILE_LINK_ORIGINAL_MISSING) != 0u);
    assert(dak_mobile_collection_remove(links, 4u, &count, 10u, 20u) == DAK_MOBILE_OK);
    assert(count == 1u);
    assert(links[0].file_id == 12u);
}

static void test_one_hand_and_privacy_audit(void)
{
    dak_mobile_one_hand_profile_v1 profile;
    dak_mobile_audit_counter_v1 counter = {0};

    assert(dak_mobile_one_hand_evaluate((uint32_t)DAK_GRIP_LEFT, 749u, &profile) == DAK_MOBILE_OK);
    assert(profile.active == 0u);
    assert(dak_mobile_one_hand_evaluate((uint32_t)DAK_GRIP_RIGHT, 750u, &profile) == DAK_MOBILE_OK);
    assert(profile.active == 1u);
    assert(profile.side == (uint32_t)DAK_GRIP_RIGHT);
    assert(profile.touch_scale_permille == 1250u);

    assert(dak_mobile_audit_record(&counter, 77u, 20000u, (uint32_t)DAK_AUDIT_CLIPBOARD_READ) == DAK_MOBILE_OK);
    assert(dak_mobile_audit_record(&counter, 77u, 20000u, (uint32_t)DAK_AUDIT_CLIPBOARD_READ) == DAK_MOBILE_OK);
    assert(counter.counts[DAK_AUDIT_CLIPBOARD_READ] == 2u);
    assert(dak_mobile_audit_record(&counter, 77u, 20001u, (uint32_t)DAK_AUDIT_LOCATION_BACKGROUND) == DAK_MOBILE_OK);
    assert(counter.day_id == 20001u);
    assert(counter.counts[DAK_AUDIT_CLIPBOARD_READ] == 0u);
    assert(counter.counts[DAK_AUDIT_LOCATION_BACKGROUND] == 1u);
}

static void test_focus_calls(void)
{
    dak_mobile_focus_state_v1 state = {0};
    uint32_t decision = 0u;

    assert(dak_mobile_focus_evaluate_call(&state, 1u, 0u, 123u, 1000u, &decision) == DAK_MOBILE_OK);
    assert(decision == (uint32_t)DAK_CALL_DIGEST);
    assert(dak_mobile_focus_evaluate_call(&state, 1u, 0u, 123u, 181000u, &decision) == DAK_MOBILE_OK);
    assert(decision == (uint32_t)DAK_CALL_ALLOW);
    assert(dak_mobile_focus_evaluate_call(&state, 1u, 1u, 456u, 182000u, &decision) == DAK_MOBILE_OK);
    assert(decision == (uint32_t)DAK_CALL_ALLOW);
    assert(dak_mobile_focus_evaluate_call(&state, 1u, 0u, 789u, 181999u, &decision) == DAK_MOBILE_STATE_CONFLICT);
    state.has_last_call = 2u;
    assert(dak_mobile_focus_evaluate_call(&state, 1u, 0u, 789u, 183000u, &decision) == DAK_MOBILE_STATE_CONFLICT);
}

static void test_local_vision_and_color(void)
{
    dak_mobile_vision_request_v1 vision = {0};
    dak_mobile_color_profile_v1 profile;

    vision.document_bytes = 1024u;
    vision.max_document_bytes = DAK_MOBILE_VISION_MAX_DOCUMENT_BYTES;
    vision.model_ready = 1u;
    vision.local_only = 1u;
    assert(dak_mobile_vision_admit(&vision) == DAK_MOBILE_OK);
    vision.local_only = 0u;
    assert(dak_mobile_vision_admit(&vision) == DAK_MOBILE_STATE_CONFLICT);
    vision.local_only = 1u;
    vision.document_bytes = DAK_MOBILE_VISION_MAX_DOCUMENT_BYTES + 1u;
    assert(dak_mobile_vision_admit(&vision) == DAK_MOBILE_OUT_OF_RANGE);

    assert(dak_mobile_color_evaluate(5u, 1200u, 1000u, &profile) == DAK_MOBILE_OK);
    assert(profile.warmth_permille > 0u);
    assert(profile.white_luma_permille <= 1000u);
    assert(profile.black_luma_permille >= 10u);
    assert(profile.contrast_trim_permille <= 160u);
    assert(dak_mobile_color_evaluate(5u, 1440u, 1000u, &profile) == DAK_MOBILE_OUT_OF_RANGE);
}

static void test_sandbox_hibernation_subscription_and_simplicity(void)
{
    dak_mobile_sandbox_request_v1 sandbox = {0};
    dak_mobile_sandbox_result_v1 sandbox_result;
    dak_mobile_hibernation_request_v1 hibernation = {0};
    dak_mobile_simplicity_request_v1 simplicity = {0};
    dak_mobile_simplicity_result_v1 simplicity_result;
    uint32_t value = 0u;

    sandbox.requested_capabilities = DAK_SANDBOX_CAP_FILES_READ | DAK_SANDBOX_CAP_NETWORK;
    sandbox.policy_capabilities = DAK_SANDBOX_CAP_FILES_READ;
    sandbox.user_approved_capabilities = DAK_SANDBOX_CAP_FILES_READ | DAK_SANDBOX_CAP_NETWORK;
    assert(dak_mobile_sandbox_evaluate(&sandbox, &sandbox_result) == DAK_MOBILE_NOT_READY);
    sandbox.isolation_ready = 1u;
    assert(dak_mobile_sandbox_evaluate(&sandbox, &sandbox_result) == DAK_MOBILE_OK);
    assert(sandbox_result.launch_allowed == 1u);
    assert(sandbox_result.granted_capabilities == DAK_SANDBOX_CAP_FILES_READ);

    hibernation.now_utc_seconds = 20u * 86400u;
    hibernation.last_foreground_utc_seconds = 6u * 86400u;
    hibernation.state_saved = 1u;
    assert(dak_mobile_hibernation_evaluate(&hibernation, &value) == DAK_MOBILE_OK);
    assert(value == 1u);
    hibernation.active_call = 1u;
    assert(dak_mobile_hibernation_evaluate(&hibernation, &value) == DAK_MOBILE_OK);
    assert(value == 0u);

    assert(dak_mobile_subscription_reminder_due(100u, 100u + 172800u, 1u, &value) == DAK_MOBILE_OK);
    assert(value == 1u);
    assert(dak_mobile_subscription_reminder_due(100u, 100u + 172801u, 1u, &value) == DAK_MOBILE_OK);
    assert(value == 0u);
    assert(dak_mobile_subscription_reminder_due(100u, 200u, 0u, &value) == DAK_MOBILE_OK);
    assert(value == 0u);

    simplicity.manual_enabled = 1u;
    simplicity.selected_app_count = 9u;
    assert(dak_mobile_simplicity_evaluate(&simplicity, &simplicity_result) == DAK_MOBILE_OK);
    assert(simplicity_result.enabled == 1u);
    assert(simplicity_result.visible_app_count == 6u);
    assert(simplicity_result.hide_badges == 1u);
    assert(simplicity_result.large_text == 1u);

    simplicity.selected_app_count = 3u;
    assert(dak_mobile_simplicity_evaluate(&simplicity, &simplicity_result) == DAK_MOBILE_OUT_OF_RANGE);
    simplicity.selected_app_count = 4u;
    assert(dak_mobile_simplicity_evaluate(&simplicity, &simplicity_result) == DAK_MOBILE_OK);
    assert(simplicity_result.visible_app_count == 4u);
}

int main(void)
{
    test_context_hysteresis();
    test_outbox_cancel_and_send_boundary();
    test_power_budgets();
    test_ghost_collections();
    test_one_hand_and_privacy_audit();
    test_focus_calls();
    test_local_vision_and_color();
    test_sandbox_hibernation_subscription_and_simplicity();
    (void)puts("DAK Mobile Policy v1: all tests passed");
    return 0;
}
