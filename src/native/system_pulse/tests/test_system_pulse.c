#include "dak/system/pulse.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static dak_system_pulse_service_v1 make_service(
    uint32_t id,
    uint32_t state,
    uint32_t flags,
    uint64_t last_transition
) {
    dak_system_pulse_service_v1 service = {0};
    service.struct_size = (uint32_t)sizeof(service);
    service.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    service.service_id = id;
    service.generation = 1u;
    service.state = state;
    service.flags = flags;
    service.last_transition_ticks = last_transition;
    return service;
}

static dak_system_pulse_layer_v1 make_layer(
    dak_layer_id id,
    dak_layer_maturity maturity,
    uint32_t flags
) {
    dak_system_pulse_layer_v1 layer = {0};
    layer.struct_size = (uint32_t)sizeof(layer);
    layer.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    layer.assessment.struct_size = (uint32_t)sizeof(layer.assessment);
    layer.assessment.version = DAK_LAYER_MATRIX_VERSION;
    layer.assessment.id = id;
    layer.assessment.maturity = maturity;
    layer.flags = flags;
    return layer;
}

static int test_healthy_snapshot_uses_supplied_evidence(void) {
    dak_system_pulse_service_v1 ready_services[2];
    dak_system_pulse_layer_v1 layers[2];
    dak_system_pulse_input_v1 input = {0};
    dak_system_pulse_snapshot_v1 snapshot = {0};

    ready_services[0] = make_service(1u, DAK_SYSTEM_PULSE_SERVICE_ONLINE,
        DAK_SYSTEM_PULSE_SERVICE_REQUIRED, 100u);
    ready_services[1] = make_service(2u, DAK_SYSTEM_PULSE_SERVICE_ONLINE, 0u, 120u);
    layers[0] = make_layer(DAK_LAYER_PROCESSES_SERVICES,
        DAK_LAYER_MATURITY_TARGET_TESTED, DAK_SYSTEM_PULSE_LAYER_REQUIRED);
    layers[1] = make_layer(DAK_LAYER_MORA_DESKTOP,
        DAK_LAYER_MATURITY_TARGET_TESTED, 0u);

    input.struct_size = (uint32_t)sizeof(input);
    input.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    input.observed_ticks = 200u;
    input.stale_after_ticks = 100u;
    input.services = ready_services;
    input.service_count = 2u;
    input.layers = layers;
    input.layer_count = 2u;

    CHECK(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    CHECK(snapshot.health == DAK_SYSTEM_PULSE_HEALTHY);
    CHECK(snapshot.services_seen == 2u && snapshot.services_online == 2u);
    CHECK(snapshot.layers_seen == 2u && snapshot.layers_integrated == 2u);
    CHECK(snapshot.layers_target_tested == 2u);
    CHECK(snapshot.observed_ticks == 200u);
    CHECK(strcmp(dak_system_pulse_health_name(snapshot.health), "healthy") == 0);
    return 1;
}

static int test_optional_failure_degrades_but_required_failure_blocks(void) {
    dak_system_pulse_service_v1 services[2];
    dak_system_pulse_input_v1 input = {0};
    dak_system_pulse_snapshot_v1 snapshot = {0};

    services[0] = make_service(1u, DAK_SYSTEM_PULSE_SERVICE_FAILED, 0u, 100u);
    input.struct_size = (uint32_t)sizeof(input);
    input.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    input.observed_ticks = 120u;
    input.services = services;
    input.service_count = 1u;
    CHECK(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    CHECK(snapshot.health == DAK_SYSTEM_PULSE_DEGRADED);
    CHECK(snapshot.services_failed == 1u);
    CHECK((snapshot.flags & DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE) != 0u);

    services[1] = make_service(2u, DAK_SYSTEM_PULSE_SERVICE_QUARANTINED,
        DAK_SYSTEM_PULSE_SERVICE_REQUIRED, 110u);
    input.service_count = 2u;
    CHECK(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    CHECK(snapshot.health == DAK_SYSTEM_PULSE_BLOCKED);
    CHECK(snapshot.services_quarantined == 1u);
    CHECK(snapshot.required_services_unavailable == 1u);
    return 1;
}

static int test_required_layer_and_hardware_gates_are_visible(void) {
    dak_system_pulse_layer_v1 layers[2];
    dak_system_pulse_input_v1 input = {0};
    dak_system_pulse_snapshot_v1 snapshot = {0};

    layers[0] = make_layer(DAK_LAYER_SCHEDULER,
        DAK_LAYER_MATURITY_SPECIFIED, DAK_SYSTEM_PULSE_LAYER_REQUIRED);
    layers[1] = make_layer(DAK_LAYER_BUS_STORAGE,
        DAK_LAYER_MATURITY_TARGET_TESTED, 0u);
    input.struct_size = (uint32_t)sizeof(input);
    input.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    input.observed_ticks = 10u;
    input.layers = layers;
    input.layer_count = 2u;

    CHECK(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    CHECK(snapshot.health == DAK_SYSTEM_PULSE_BLOCKED);
    CHECK(snapshot.required_layers_unintegrated == 1u);
    CHECK((snapshot.flags & DAK_SYSTEM_PULSE_FLAG_REQUIRED_LAYER_UNINTEGRATED) != 0u);
    CHECK((snapshot.flags & DAK_SYSTEM_PULSE_FLAG_HARDWARE_NOT_QUALIFIED) != 0u);
    CHECK(snapshot.layers_target_tested == 1u);
    return 1;
}

static int test_stale_required_service_is_blocking(void) {
    dak_system_pulse_service_v1 service = make_service(1u,
        DAK_SYSTEM_PULSE_SERVICE_ONLINE, DAK_SYSTEM_PULSE_SERVICE_REQUIRED, 10u);
    dak_system_pulse_input_v1 input = {0};
    dak_system_pulse_snapshot_v1 snapshot = {0};

    input.struct_size = (uint32_t)sizeof(input);
    input.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    input.observed_ticks = 100u;
    input.stale_after_ticks = 20u;
    input.services = &service;
    input.service_count = 1u;

    CHECK(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    CHECK(snapshot.health == DAK_SYSTEM_PULSE_BLOCKED);
    CHECK(snapshot.services_stale == 1u);
    CHECK(snapshot.required_services_unavailable == 1u);
    CHECK((snapshot.flags & DAK_SYSTEM_PULSE_FLAG_STALE_SERVICE) != 0u);
    return 1;
}

static int test_empty_observation_set_is_not_healthy(void) {
    dak_system_pulse_input_v1 input = {0};
    dak_system_pulse_snapshot_v1 snapshot = {0};
    input.struct_size = (uint32_t)sizeof(input);
    input.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    input.observed_ticks = 50u;
    CHECK(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    CHECK(snapshot.health == DAK_SYSTEM_PULSE_DEGRADED);
    CHECK((snapshot.flags & DAK_SYSTEM_PULSE_FLAG_NO_SERVICE_DATA) != 0u);
    CHECK((snapshot.flags & DAK_SYSTEM_PULSE_FLAG_NO_LAYER_DATA) != 0u);
    return 1;
}

static int test_invalid_or_duplicate_records_fail_without_mutating_output(void) {
    dak_system_pulse_service_v1 services[2];
    dak_system_pulse_input_v1 input = {0};
    dak_system_pulse_snapshot_v1 snapshot;
    dak_system_pulse_snapshot_v1 original;

    services[0] = make_service(1u, DAK_SYSTEM_PULSE_SERVICE_ONLINE, 0u, 10u);
    services[1] = make_service(1u, DAK_SYSTEM_PULSE_SERVICE_ONLINE, 0u, 10u);
    input.struct_size = (uint32_t)sizeof(input);
    input.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    input.observed_ticks = 20u;
    input.services = services;
    input.service_count = 2u;
    (void)memset(&snapshot, 0x5a, sizeof(snapshot));
    original = snapshot;

    CHECK(dak_system_pulse_build(&input, &snapshot) ==
        DAK_SYSTEM_PULSE_DUPLICATE_SERVICE);
    CHECK(memcmp(&snapshot, &original, sizeof(snapshot)) == 0);

    input.service_count = DAK_SYSTEM_PULSE_MAX_SERVICES + 1u;
    CHECK(dak_system_pulse_build(&input, &snapshot) ==
        DAK_SYSTEM_PULSE_LIMIT_EXCEEDED);
    CHECK(memcmp(&snapshot, &original, sizeof(snapshot)) == 0);

    input.service_count = 1u;
    services[0].generation = 0u;
    CHECK(dak_system_pulse_build(&input, &snapshot) ==
        DAK_SYSTEM_PULSE_INVALID_SERVICE);
    CHECK(memcmp(&snapshot, &original, sizeof(snapshot)) == 0);
    CHECK(dak_system_pulse_build(NULL, &snapshot) ==
        DAK_SYSTEM_PULSE_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_build(&input, NULL) ==
        DAK_SYSTEM_PULSE_INVALID_ARGUMENT);
    CHECK(strcmp(dak_system_pulse_status_name(DAK_SYSTEM_PULSE_OK), "ok") == 0);
    CHECK(strcmp(dak_system_pulse_status_name(DAK_SYSTEM_PULSE_OUTPUT_TOO_SMALL),
        "output-too-small") == 0);
    CHECK(strcmp(dak_system_pulse_status_name(DAK_SYSTEM_PULSE_INVALID_SNAPSHOT),
        "invalid-snapshot") == 0);
    return 1;
}


static int test_json_export_is_stable_and_bounded(void) {
    dak_system_pulse_snapshot_v1 snapshot = {0};
    char json[512];
    char small[16];
    size_t required = 0u;
    static const char expected[] =
        "{\"schema\":\"dak.system-pulse.snapshot.v1\","
        "\"abi_version\":1,"
        "\"observed_ticks\":200,"
        "\"health\":\"healthy\","
        "\"flags\":0,"
        "\"services\":{\"seen\":2,\"online\":2,"
            "\"transitioning\":0,\"stopped\":0,\"failed\":0,"
            "\"quarantined\":0,\"stale\":0,\"required_unavailable\":0},"
        "\"layers\":{\"seen\":2,\"integrated\":2,"
            "\"target_tested\":2,\"hardware_qualified\":0,"
            "\"required_unintegrated\":0}}";

    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    snapshot.health = DAK_SYSTEM_PULSE_HEALTHY;
    snapshot.observed_ticks = 200u;
    snapshot.services_seen = 2u;
    snapshot.services_online = 2u;
    snapshot.layers_seen = 2u;
    snapshot.layers_integrated = 2u;
    snapshot.layers_target_tested = 2u;

    CHECK(dak_system_pulse_write_json(&snapshot, NULL, 0u, &required) ==
        DAK_SYSTEM_PULSE_OK);
    CHECK(required == sizeof(expected));

    (void)memset(small, 'X', sizeof(small));
    CHECK(dak_system_pulse_write_json(&snapshot, small, sizeof(small), &required) ==
        DAK_SYSTEM_PULSE_OUTPUT_TOO_SMALL);
    for (size_t index = 0u; index < sizeof(small); ++index) {
        CHECK(small[index] == 'X');
    }

    CHECK(dak_system_pulse_write_json(&snapshot, json, sizeof(json), &required) ==
        DAK_SYSTEM_PULSE_OK);
    CHECK(strcmp(json, expected) == 0);
    CHECK(required == sizeof(expected));
    return 1;
}


static int test_json_export_handles_full_width_counter(void) {
    dak_system_pulse_snapshot_v1 snapshot = {0};
    char json[512];
    size_t required = 0u;

    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    snapshot.health = DAK_SYSTEM_PULSE_DEGRADED;
    snapshot.flags = DAK_SYSTEM_PULSE_FLAG_NO_SERVICE_DATA |
        DAK_SYSTEM_PULSE_FLAG_NO_LAYER_DATA;
    snapshot.observed_ticks = UINT64_MAX;

    CHECK(dak_system_pulse_write_json(&snapshot, NULL, 0u, &required) ==
        DAK_SYSTEM_PULSE_OK);
    CHECK(required > 1u && required < sizeof(json));
    CHECK(dak_system_pulse_write_json(&snapshot, json, sizeof(json), &required) ==
        DAK_SYSTEM_PULSE_OK);
    CHECK(strstr(json, "\"observed_ticks\":18446744073709551615") != NULL);
    return 1;
}

static int test_json_export_rejects_invalid_snapshots(void) {
    dak_system_pulse_snapshot_v1 snapshot = {0};
    char output[512];
    size_t required = 77u;

    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    snapshot.health = DAK_SYSTEM_PULSE_HEALTHY;
    snapshot.services_seen = 2u;
    snapshot.services_online = 1u;

    (void)memset(output, 'Y', sizeof(output));
    CHECK(dak_system_pulse_write_json(&snapshot, output, sizeof(output), &required) ==
        DAK_SYSTEM_PULSE_INVALID_SNAPSHOT);
    CHECK(required == 77u);
    for (size_t index = 0u; index < sizeof(output); ++index) {
        CHECK(output[index] == 'Y');
    }
    CHECK(dak_system_pulse_write_json(&snapshot, NULL, 1u, &required) ==
        DAK_SYSTEM_PULSE_INVALID_ARGUMENT);
    return 1;
}


static dak_system_pulse_snapshot_v1 make_json_snapshot(void) {
    dak_system_pulse_snapshot_v1 snapshot = {0};
    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    snapshot.health = DAK_SYSTEM_PULSE_DEGRADED;
    snapshot.flags = DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE;
    snapshot.observed_ticks = UINT64_C(18446744073709551615);
    snapshot.services_seen = 3u;
    snapshot.services_online = 2u;
    snapshot.services_failed = 1u;
    snapshot.services_stale = 1u;
    snapshot.layers_seen = 4u;
    snapshot.layers_integrated = 3u;
    snapshot.layers_target_tested = 2u;
    snapshot.layers_hardware_qualified = 1u;
    snapshot.required_layers_unintegrated = 1u;
    return snapshot;
}

static int test_json_export_is_deterministic_and_preserves_u64(void) {
    static const char expected[] =
        "{\"schema\":\"dak.system-pulse.snapshot.v1\",\"health\":\"degraded\","
        "\"flags\":4,\"observed_ticks\":\"18446744073709551615\","
        "\"services\":{\"seen\":3,\"online\":2,\"transitioning\":0,"
        "\"stopped\":0,\"failed\":1,\"quarantined\":0,\"stale\":1,"
        "\"required_unavailable\":0},\"layers\":{\"seen\":4,\"integrated\":3,"
        "\"target_tested\":2,\"hardware_qualified\":1,"
        "\"required_unintegrated\":1}}";
    dak_system_pulse_snapshot_v1 snapshot = make_json_snapshot();
    char output[DAK_SYSTEM_PULSE_JSON_MAX_SIZE];
    size_t required = 0u;

    CHECK(dak_system_pulse_format_json_v1(&snapshot, NULL, 0u, &required) ==
        DAK_SYSTEM_PULSE_OK);
    CHECK(required == sizeof(expected));
    CHECK(dak_system_pulse_format_json_v1(&snapshot, output, sizeof(output), &required) ==
        DAK_SYSTEM_PULSE_OK);
    CHECK(required == sizeof(expected));
    CHECK(strcmp(output, expected) == 0);
    return 1;
}

static int test_json_export_short_buffer_is_not_modified(void) {
    dak_system_pulse_snapshot_v1 snapshot = make_json_snapshot();
    char output[8];
    char original[sizeof(output)];
    size_t required = 0u;

    (void)memset(output, 'Q', sizeof(output));
    (void)memcpy(original, output, sizeof(output));
    CHECK(dak_system_pulse_format_json_v1(&snapshot, output, sizeof(output), &required) ==
        DAK_SYSTEM_PULSE_BUFFER_TOO_SMALL);
    CHECK(required > sizeof(output));
    CHECK(memcmp(output, original, sizeof(output)) == 0);
    CHECK(strcmp(dak_system_pulse_status_name(DAK_SYSTEM_PULSE_BUFFER_TOO_SMALL),
        "buffer-too-small") == 0);
    return 1;
}

static int test_json_export_rejects_wrapped_counters(void) {
    dak_system_pulse_snapshot_v1 snapshot = make_json_snapshot();
    char output[DAK_SYSTEM_PULSE_JSON_MAX_SIZE];
    size_t required = 0u;

    snapshot.services_seen = 1u;
    snapshot.services_online = UINT32_MAX;
    snapshot.services_transitioning = 2u;
    snapshot.services_failed = 0u;
    snapshot.services_stale = 0u;
    snapshot.required_services_unavailable = 0u;
    CHECK(dak_system_pulse_format_json_v1(&snapshot, output, sizeof(output), &required) ==
        DAK_SYSTEM_PULSE_INVALID_SNAPSHOT);

    snapshot = make_json_snapshot();
    snapshot.flags |= UINT32_C(1) << 31;
    CHECK(dak_system_pulse_format_json_v1(&snapshot, output, sizeof(output), &required) ==
        DAK_SYSTEM_PULSE_INVALID_SNAPSHOT);
    return 1;
}

static int test_json_export_rejects_bad_snapshots_atomically(void) {
    dak_system_pulse_snapshot_v1 snapshot = make_json_snapshot();
    char output[32];
    char original[sizeof(output)];
    size_t required = 777u;

    (void)memset(output, 'R', sizeof(output));
    (void)memcpy(original, output, sizeof(output));
    snapshot.health = UINT32_MAX;
    CHECK(dak_system_pulse_format_json_v1(&snapshot, output, sizeof(output), &required) ==
        DAK_SYSTEM_PULSE_INVALID_SNAPSHOT);
    CHECK(required == 777u);
    CHECK(memcmp(output, original, sizeof(output)) == 0);

    snapshot = make_json_snapshot();
    snapshot.struct_size = 0u;
    CHECK(dak_system_pulse_format_json_v1(&snapshot, output, sizeof(output), &required) ==
        DAK_SYSTEM_PULSE_INVALID_VERSION);
    CHECK(memcmp(output, original, sizeof(output)) == 0);
    CHECK(dak_system_pulse_format_json_v1(&snapshot, NULL, 1u, &required) ==
        DAK_SYSTEM_PULSE_INVALID_ARGUMENT);
    return 1;
}

int main(void) {
    if (!test_healthy_snapshot_uses_supplied_evidence() ||
        !test_optional_failure_degrades_but_required_failure_blocks() ||
        !test_required_layer_and_hardware_gates_are_visible() ||
        !test_stale_required_service_is_blocking() ||
        !test_empty_observation_set_is_not_healthy() ||
        !test_invalid_or_duplicate_records_fail_without_mutating_output() ||
        !test_json_export_is_stable_and_bounded() ||
        !test_json_export_handles_full_width_counter() ||
        !test_json_export_rejects_invalid_snapshots()) {
        return 1;
    }
    puts("DAK System Pulse tests passed");
    return 0;
}
