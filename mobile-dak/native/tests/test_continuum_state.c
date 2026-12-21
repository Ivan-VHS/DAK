#include <dak/continuum_state.h>
#include <dak/repository_adapters.h>
#include "reaper/ffi.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static dak_device_context_v1 make_device(uint32_t width_px, uint32_t dpi)
{
    dak_device_context_v1 device;
    memset(&device, 0, sizeof(device));
    device.struct_size = (uint32_t)sizeof(device);
    device.status = (uint32_t)DAK_PROVIDER_AVAILABLE;
    device.valid_fields =
        DAK_DEVICE_FIELD_DISPLAY |
        DAK_DEVICE_FIELD_DENSITY |
        DAK_DEVICE_FIELD_KEYBOARD |
        DAK_DEVICE_FIELD_POINTER |
        DAK_DEVICE_FIELD_EXTERNAL_DISPLAY |
        DAK_DEVICE_FIELD_BATTERY |
        DAK_DEVICE_FIELD_THERMAL |
        DAK_DEVICE_FIELD_REDUCED_MOTION;
    device.width_px = width_px;
    device.height_px = 900u;
    device.density_dpi = dpi;
    device.battery_percent = 80u;
    device.charging = 0u;
    device.thermal_state = (uint32_t)DAK_THERMAL_NORMAL;
    device.hardware_keyboard = 0u;
    device.pointing_device = 0u;
    device.external_display = 0u;
    device.reduce_motion = 0u;
    device.source_timestamp_ns = UINT64_C(1000);
    return device;
}

static void test_initial_state_and_layout(void)
{
    dak_global_state_store *store = dak_global_state_create(7u);
    dak_global_state_view view = {0};
    assert(store != NULL);
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->abi_version == DAK_CONTINUUM_ABI_VERSION);
    assert(view.snapshot->session_epoch == 7u);
    assert(view.snapshot->generation == 0u);
    assert(view.snapshot->processor.status == (uint32_t)DAK_PROVIDER_UNKNOWN);
    assert(view.snapshot->audio.status == (uint32_t)DAK_PROVIDER_UNKNOWN);
    assert(view.snapshot->math.status == (uint32_t)DAK_PROVIDER_UNKNOWN);
    assert(view.snapshot->evidence.status == (uint32_t)DAK_PROVIDER_UNKNOWN);
    assert(view.snapshot->policy.status == (uint32_t)DAK_PROVIDER_UNKNOWN);
    assert(view.snapshot->device.status == (uint32_t)DAK_PROVIDER_UNKNOWN);
    assert(view.snapshot->render_budget.complexity_permille == 1000u);
    assert(view.snapshot->render_budget.reason_mask == 0u);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    dak_device_context_v1 phone = make_device(440u, 160u);
    assert(dak_global_state_publish_device(store, &phone) == DAK_CONTINUUM_OK);
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->layout.form_factor == (uint32_t)DAK_FORM_FACTOR_PHONE);
    assert(view.snapshot->layout.max_expanded_k3_depth == 1u);
    assert(view.snapshot->layout.grid_columns == 2u);
    assert(view.snapshot->layout.touch_target_dp == 48u);
    assert(dak_layout_expands_k3_depth(&view.snapshot->layout, 1u) == 1);
    assert(dak_layout_expands_k3_depth(&view.snapshot->layout, 2u) == 0);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    dak_device_context_v1 tablet = make_device(1200u, 240u);
    assert(dak_global_state_publish_device(store, &tablet) == DAK_CONTINUUM_OK);
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->layout.form_factor == (uint32_t)DAK_FORM_FACTOR_TABLET);
    assert(view.snapshot->layout.max_expanded_k3_depth == 2u);
    assert(view.snapshot->layout.grid_columns == 3u);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    dak_device_context_v1 desktop = make_device(2560u, 160u);
    assert(dak_global_state_publish_device(store, &desktop) == DAK_CONTINUUM_OK);
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->layout.form_factor == (uint32_t)DAK_FORM_FACTOR_DESKTOP);
    assert(view.snapshot->layout.max_expanded_k3_depth == 4u);
    assert(view.snapshot->layout.grid_columns == 4u);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    dak_global_state_destroy(store);
}

static void test_processor_and_render_budget(void)
{
    dak_global_state_store *store = dak_global_state_create(1u);
    dak_global_state_view view = {0};
    dak_processor_snapshot_v1 processor;
    dak_device_context_v1 device = make_device(440u, 160u);

    assert(store != NULL);
    memset(&processor, 0, sizeof(processor));
    processor.struct_size = (uint32_t)sizeof(processor);
    processor.status = (uint32_t)DAK_PROVIDER_AVAILABLE;
    processor.valid_fields = DAK_PROCESSOR_FIELD_CPU_LOAD;
    processor.cpu_load_permille = 850u;
    processor.source_timestamp_ns = UINT64_C(2000);
    assert(dak_global_state_publish_processor(store, &processor) == DAK_CONTINUUM_OK);
    assert(dak_global_state_publish_device(store, &device) == DAK_CONTINUUM_OK);
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->render_budget.complexity_permille == 850u);
    assert(view.snapshot->render_budget.target_frame_rate_hz == 60u);
    assert((view.snapshot->render_budget.reason_mask & DAK_RENDER_REASON_CPU_PRESSURE) != 0u);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    device.thermal_state = (uint32_t)DAK_THERMAL_SERIOUS;
    device.battery_percent = 5u;
    assert(dak_global_state_publish_device(store, &device) == DAK_CONTINUUM_OK);
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->render_budget.complexity_permille == 650u);
    assert((view.snapshot->render_budget.reason_mask & DAK_RENDER_REASON_THERMAL) != 0u);
    assert((view.snapshot->render_budget.reason_mask & DAK_RENDER_REASON_LOW_BATTERY) != 0u);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    processor.cpu_load_permille = 1001u;
    assert(dak_global_state_publish_processor(store, &processor) == DAK_CONTINUUM_OUT_OF_RANGE);
    dak_global_state_destroy(store);
}

static void test_k3_depth_and_math_adapter(void)
{
    dak_global_state_store *store = dak_global_state_create(1u);
    dak_global_state_view view = {0};
    dak_math_snapshot_v1 math;

    assert(store != NULL);
    assert(dak_k3_depth_u64(0u) == 1u);
    assert(dak_k3_depth_u64(999u) == 1u);
    assert(dak_k3_depth_u64(1000u) == 2u);
    assert(dak_k3_depth_u64(999999u) == 2u);
    assert(dak_k3_depth_u64(1000000u) == 3u);
    assert(dak_k3_depth_i64(INT64_MIN) == 7u);

    memset(&math, 0, sizeof(math));
    math.struct_size = (uint32_t)sizeof(math);
    math.status = (uint32_t)DAK_PROVIDER_AVAILABLE;
    math.valid_fields = DAK_MATH_FIELD_VALUE_I64;
    math.radix = DAK_CONTINUUM_K3_RADIX;
    math.value_i64 = -1000000;
    math.source_timestamp_ns = UINT64_C(3000);
    assert(dak_global_state_publish_math(store, &math) == DAK_CONTINUUM_OK);
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->math.depth == 3u);
    assert(view.snapshot->math.coefficient_count == 3u);
    assert((view.snapshot->math.valid_fields & DAK_MATH_FIELD_STRUCTURE) != 0u);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    math.radix = 10u;
    assert(dak_global_state_publish_math(store, &math) == DAK_CONTINUUM_OUT_OF_RANGE);
    dak_global_state_destroy(store);
}

static void test_event_ring_reports_dropped_history(void)
{
    dak_global_state_store *store = dak_global_state_create(1u);
    dak_global_state_view view = {0};
    dak_continuum_event_v1 event;
    dak_continuum_event_v1 output[DAK_CONTINUUM_EVENT_CAPACITY];
    size_t count = 0u;
    uint64_t next_sequence = 0u;
    uint64_t dropped = 0u;

    assert(store != NULL);
    memset(&event, 0, sizeof(event));
    event.source = (uint32_t)DAK_PROVIDER_DAK;
    event.code = 100u;
    event.provider_status = (uint32_t)DAK_PROVIDER_AVAILABLE;

    for (uint64_t index = 1u; index <= 20u; ++index) {
        event.timestamp_ns = index * 100u;
        event.value_i64 = (int64_t)index;
        assert(dak_global_state_publish_event(store, &event) == DAK_CONTINUUM_OK);
    }

    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->event_count == DAK_CONTINUUM_EVENT_CAPACITY);
    assert(view.snapshot->last_event_sequence == 20u);
    assert(dak_global_state_read_events(
        view.snapshot, 0u, output, DAK_CONTINUUM_EVENT_CAPACITY,
        &count, &next_sequence, &dropped) == DAK_CONTINUUM_OK);
    assert(count == DAK_CONTINUUM_EVENT_CAPACITY);
    assert(dropped == 4u);
    assert(next_sequence == 20u);
    assert(output[0].sequence == 5u);
    assert(output[15].sequence == 20u);
    assert(output[15].value_i64 == 20);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);
    dak_global_state_destroy(store);
}

static void test_direct_view_and_layout_descriptor(void)
{
    dak_global_state_store *store = dak_global_state_create(11u);
    dak_global_state_view old_view = {0};
    dak_global_state_view new_view = {0};
    dak_device_context_v1 device = make_device(440u, 160u);
    uint32_t offsets[DAK_LAYOUT_OFFSET_COUNT];

    assert(store != NULL);
    assert(dak_global_state_acquire(store, &old_view) == DAK_CONTINUUM_OK);
    assert(dak_global_state_publish_device(store, &device) == DAK_CONTINUUM_OK);
    assert(old_view.snapshot->device.status == (uint32_t)DAK_PROVIDER_UNKNOWN);
    assert(dak_global_state_acquire(store, &new_view) == DAK_CONTINUUM_OK);
    assert(new_view.snapshot->device.status == (uint32_t)DAK_PROVIDER_AVAILABLE);
    assert(new_view.snapshot->generation == 1u);
    assert(dak_global_state_release(&new_view) == DAK_CONTINUUM_OK);
    assert(dak_global_state_release(&old_view) == DAK_CONTINUUM_OK);

    assert(dak_global_state_size() == sizeof(dak_global_state_v1));
    assert(dak_global_state_layout_offset_count() == (size_t)DAK_LAYOUT_OFFSET_COUNT);
    assert(dak_global_state_layout_offsets(offsets, DAK_LAYOUT_OFFSET_COUNT) == DAK_CONTINUUM_OK);
    assert(offsets[DAK_LAYOUT_OFFSET_STRUCT_SIZE] == (uint32_t)offsetof(dak_global_state_v1, struct_size));
    assert(offsets[DAK_LAYOUT_OFFSET_GENERATION] == (uint32_t)offsetof(dak_global_state_v1, generation));
    dak_global_state_destroy(store);
}


static void test_repository_adapters(void)
{
    dak_global_state_store *store = dak_global_state_create(29u);
    dak_global_state_view view = {0};
    int64_t value = INT64_C(-77);

    assert(store != NULL);
    assert(dak_continuum_refresh_pytyliki(store, UINT64_C(4000)) == DAK_CONTINUUM_OK);
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->processor.status == (uint32_t)DAK_PROVIDER_AVAILABLE);
    assert((view.snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_LOGICAL_CPUS) != 0u);
    assert(view.snapshot->processor.logical_cpu_count > 0u);
    /* Utilization and temperature are not reported by the current provider. */
    assert((view.snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_CPU_LOAD) == 0u);
    assert((view.snapshot->processor.valid_fields & DAK_PROCESSOR_FIELD_TEMPERATURE) == 0u);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    assert(dak_continuum_evaluate_k3_integer(
        store, "50k0k", UINT64_C(5000), &value) == DAK_CONTINUUM_OK);
    assert(value == INT64_C(50000000));
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->math.status == (uint32_t)DAK_PROVIDER_AVAILABLE);
    assert(view.snapshot->math.radix == DAK_CONTINUUM_K3_RADIX);
    assert(view.snapshot->math.depth == 3u);
    assert(view.snapshot->math.value_i64 == INT64_C(50000000));
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    assert(dak_continuum_evaluate_k3_integer(
        store, "5k00k", UINT64_C(6000), &value) == DAK_CONTINUUM_INVALID_ARGUMENT);
    assert(value == INT64_C(50000000));
    assert(dak_continuum_evaluate_k3_integer(
        store, "9k223k372k36k854k775k808", UINT64_C(7000), &value) ==
        DAK_CONTINUUM_OUT_OF_RANGE);

    dak_global_state_destroy(store);
}



static void test_oplague_snapshot_adapter(void)
{
    dak_global_state_store *store = dak_global_state_create(53u);
    dak_global_state_view view = {0};
    dak_oplage_snapshot_summary_v1 summary;
    uint8_t expected_digest[DAK_CONTINUUM_DIGEST_BYTES];

    assert(store != NULL);
    memset(&summary, 0, sizeof(summary));
    summary.struct_size = (uint32_t)sizeof(summary);
    summary.schema_version = 1u;
    summary.read_only_source = 1u;
    summary.total_devices = 4u;
    summary.ok_devices = 3u;
    summary.problem_devices = 1u;
    summary.other_status_devices = 0u;
    summary.devices_with_class = 3u;
    summary.devices_with_identity = 4u;
    summary.audited_packages = 2u;
    summary.valid_packages = 1u;
    summary.inspected_bytes = UINT64_C(1234567);
    summary.source_timestamp_ns = UINT64_C(11000);
    for (size_t index = 0u; index < sizeof(summary.snapshot_sha256); ++index) {
        summary.snapshot_sha256[index] = (uint8_t)(index + 1u);
        expected_digest[index] = (uint8_t)(index + 1u);
    }

    assert(dak_continuum_publish_oplage_snapshot(store, &summary) == DAK_CONTINUUM_OK);
    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->evidence.status == (uint32_t)DAK_PROVIDER_AVAILABLE);
    assert(view.snapshot->evidence.valid_fields ==
        (DAK_EVIDENCE_FIELD_COUNTS | DAK_EVIDENCE_FIELD_DIGEST));
    assert(view.snapshot->evidence.item_count == 6u);
    assert(view.snapshot->evidence.inspected_bytes == UINT64_C(1234567));
    assert(view.snapshot->evidence.source_timestamp_ns == UINT64_C(11000));
    assert(memcmp(view.snapshot->evidence.digest, expected_digest, sizeof(expected_digest)) == 0);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    assert(dak_continuum_publish_oplage_snapshot(store, NULL) == DAK_CONTINUUM_INVALID_ARGUMENT);

    summary.read_only_source = 0u;
    assert(dak_continuum_publish_oplage_snapshot(store, &summary) == DAK_CONTINUUM_INVALID_ARGUMENT);
    summary.read_only_source = 1u;

    summary.problem_devices = 0u;
    assert(dak_continuum_publish_oplage_snapshot(store, &summary) == DAK_CONTINUUM_INVALID_ARGUMENT);
    summary.problem_devices = 1u;

    summary.valid_packages = 3u;
    assert(dak_continuum_publish_oplage_snapshot(store, &summary) == DAK_CONTINUUM_OUT_OF_RANGE);
    summary.valid_packages = 1u;

    summary.total_devices = 10001u;
    assert(dak_continuum_publish_oplage_snapshot(store, &summary) == DAK_CONTINUUM_OUT_OF_RANGE);

    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    /* Rejected summaries must not partially mutate the published state. */
    assert(view.snapshot->generation == 1u);
    assert(view.snapshot->evidence.item_count == 6u);
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    dak_global_state_destroy(store);
}


static void test_reaper_i64_expression_adapter(void)
{
    dak_global_state_store *store = dak_global_state_create(41u);
    dak_global_state_view view = {0};
    const char expression[] = "(6 * 7) - 1";
    const char overflow[] = "9223372036854775807 + 1";
    const char invalid[] = "1 +";
    char diagnostic[256];
    int64_t value = INT64_C(-123);
    int32_t reaper_status = -1;

    assert(store != NULL);
    assert(dak_continuum_evaluate_reaper_i64(
        store,
        expression,
        (uint64_t)(sizeof(expression) - 1u),
        UINT64_C(8000),
        &value,
        &reaper_status,
        diagnostic,
        sizeof(diagnostic)) == DAK_CONTINUUM_OK);
    assert(reaper_status == REAPER_ABI_OK);
    assert(value == INT64_C(41));
    assert(diagnostic[0] == '\0');

    assert(dak_global_state_acquire(store, &view) == DAK_CONTINUUM_OK);
    assert(view.snapshot->last_event_sequence == 1u);
    assert(view.snapshot->events[0].source == (uint32_t)DAK_PROVIDER_REAPER);
    assert(view.snapshot->events[0].value_i64 == INT64_C(41));
    assert(dak_global_state_release(&view) == DAK_CONTINUUM_OK);

    value = INT64_C(-123);
    assert(dak_continuum_evaluate_reaper_i64(
        store,
        overflow,
        (uint64_t)(sizeof(overflow) - 1u),
        UINT64_C(9000),
        &value,
        &reaper_status,
        diagnostic,
        sizeof(diagnostic)) == DAK_CONTINUUM_OUT_OF_RANGE);
    assert(reaper_status == REAPER_ABI_ARITHMETIC_ERROR);
    assert(value == INT64_C(-123));
    assert(strstr(diagnostic, "overflow") != NULL);

    assert(dak_continuum_evaluate_reaper_i64(
        store,
        invalid,
        (uint64_t)(sizeof(invalid) - 1u),
        UINT64_C(10000),
        &value,
        &reaper_status,
        diagnostic,
        sizeof(diagnostic)) == DAK_CONTINUUM_INVALID_ARGUMENT);
    assert(reaper_status == REAPER_ABI_SYNTAX_ERROR);
    assert(value == INT64_C(-123));

    dak_global_state_destroy(store);
}


static void test_adaptive_grid_columns(void)
{
    dak_layout_policy_v1 policy = {0};

    policy.grid_columns = 4u;
    assert(dak_layout_grid_columns_for_width(NULL, 1200u, 248u, 16u) == 0u);
    assert(dak_layout_grid_columns_for_width(&policy, 1200u, 248u, 16u) == 0u);
    assert(dak_layout_grid_columns_for_width(&policy, 0u, 248u, 16u) == 0u);
    assert(dak_layout_grid_columns_for_width(&policy, 1200u, 0u, 16u) == 0u);

    assert(dak_layout_grid_columns_for_width(&policy, 1200u, 248u, 16u) == 4u);
    assert(dak_layout_grid_columns_for_width(&policy, 800u, 248u, 16u) == 3u);
    assert(dak_layout_grid_columns_for_width(&policy, 512u, 248u, 16u) == 2u);
    assert(dak_layout_grid_columns_for_width(&policy, 248u, 248u, 16u) == 1u);
    assert(dak_layout_grid_columns_for_width(&policy, 160u, 248u, 16u) == 1u);

    policy.grid_columns = 2u;
    assert(dak_layout_grid_columns_for_width(&policy, 1200u, 248u, 16u) == 2u);
}

int main(void)
{
    test_adaptive_grid_columns();
    test_initial_state_and_layout();
    test_processor_and_render_budget();
    test_k3_depth_and_math_adapter();
    test_event_ring_reports_dropped_history();
    test_direct_view_and_layout_descriptor();
    test_repository_adapters();
    test_reaper_i64_expression_adapter();
    test_oplague_snapshot_adapter();
    (void)puts("DAK Continuum State v1: all tests passed");
    return 0;
}
