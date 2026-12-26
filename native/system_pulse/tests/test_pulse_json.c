#include "dak/system/pulse_json.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static dak_system_pulse_snapshot_v1 make_snapshot(void) {
    dak_system_pulse_snapshot_v1 snapshot = {0};
    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    snapshot.health = (uint32_t)DAK_SYSTEM_PULSE_DEGRADED;
    snapshot.flags = DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE;
    snapshot.observed_ticks = UINT64_C(1234567890123);
    snapshot.services_seen = 4u;
    snapshot.services_online = 2u;
    snapshot.services_transitioning = 1u;
    snapshot.services_stopped = 0u;
    snapshot.services_failed = 1u;
    snapshot.services_quarantined = 0u;
    snapshot.services_stale = 1u;
    snapshot.required_services_unavailable = 0u;
    snapshot.layers_seen = 3u;
    snapshot.layers_integrated = 2u;
    snapshot.layers_target_tested = 1u;
    snapshot.layers_hardware_qualified = 0u;
    snapshot.required_layers_unintegrated = 0u;
    return snapshot;
}

static int test_json_contains_stable_schema_and_all_counters(void) {
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char output[DAK_SYSTEM_PULSE_JSON_MAX_BYTES];
    size_t required_size = 0u;

    CHECK(dak_system_pulse_json_format(&snapshot, output, sizeof(output),
        &required_size) == DAK_SYSTEM_PULSE_JSON_OK);
    CHECK(required_size == strlen(output) + 1u);
    CHECK(strstr(output, "\"schema\": \"dak.system-pulse.v1\"") != NULL);
    CHECK(strstr(output, "\"health\": \"degraded\"") != NULL);
    CHECK(strstr(output, "\"observed_ticks\": 1234567890123") != NULL);
    CHECK(strstr(output, "\"online\": 2") != NULL);
    CHECK(strstr(output, "\"failed\": 1") != NULL);
    CHECK(strstr(output, "\"target_tested\": 1") != NULL);
    CHECK(output[required_size - 2u] == '\n');
    CHECK(output[required_size - 1u] == '\0');
    CHECK(strcmp(dak_system_pulse_json_status_name(
        DAK_SYSTEM_PULSE_JSON_OK), "ok") == 0);
    return 1;
}

static int test_small_buffer_is_not_partially_modified(void) {
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char output[16];
    char original[sizeof(output)];
    size_t required_size = 0u;

    (void)memset(output, 'Q', sizeof(output));
    (void)memcpy(original, output, sizeof(output));
    CHECK(dak_system_pulse_json_format(&snapshot, output, sizeof(output),
        &required_size) == DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL);
    CHECK(required_size > sizeof(output));
    CHECK(memcmp(output, original, sizeof(output)) == 0);
    return 1;
}

static int test_invalid_snapshot_does_not_change_outputs(void) {
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char output[32];
    char original[sizeof(output)];
    size_t required_size = 77u;

    (void)memset(output, 'R', sizeof(output));
    (void)memcpy(original, output, sizeof(output));
    snapshot.health = UINT32_MAX;
    CHECK(dak_system_pulse_json_format(&snapshot, output, sizeof(output),
        &required_size) == DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);
    CHECK(required_size == 77u);
    CHECK(memcmp(output, original, sizeof(output)) == 0);

    snapshot = make_snapshot();
    snapshot.struct_size = 0u;
    CHECK(dak_system_pulse_json_format(&snapshot, output, sizeof(output),
        &required_size) == DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);
    CHECK(required_size == 77u);
    CHECK(memcmp(output, original, sizeof(output)) == 0);
    return 1;
}

static int test_invalid_arguments_are_rejected(void) {
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char output[8];
    size_t required_size = 0u;

    CHECK(dak_system_pulse_json_format(NULL, output, sizeof(output),
        &required_size) == DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_json_format(&snapshot, NULL, sizeof(output),
        &required_size) == DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_json_format(&snapshot, output, sizeof(output),
        NULL) == DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_json_format(&snapshot, output, 0u,
        &required_size) == DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT);
    return 1;
}

int main(void) {
    if (!test_json_contains_stable_schema_and_all_counters() ||
        !test_small_buffer_is_not_partially_modified() ||
        !test_invalid_snapshot_does_not_change_outputs() ||
        !test_invalid_arguments_are_rejected()) {
        return 1;
    }

    puts("DAK System Pulse JSON tests passed");
    return 0;
}
