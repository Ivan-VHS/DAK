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

static dak_system_pulse_snapshot_v1 make_snapshot(void)
{
    dak_system_pulse_snapshot_v1 snapshot = {0};

    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    snapshot.health = DAK_SYSTEM_PULSE_DEGRADED;
    snapshot.flags = DAK_SYSTEM_PULSE_FLAG_OPTIONAL_SERVICE_UNAVAILABLE |
        DAK_SYSTEM_PULSE_FLAG_HARDWARE_NOT_QUALIFIED;
    snapshot.observed_ticks = UINT64_C(9876543210);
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
    snapshot.required_layers_unintegrated = 1u;
    return snapshot;
}

static int test_stable_json_shape(void)
{
    const char expected[] =
        "{\"schema\":\"dak.system.pulse.snapshot.v1\",\"version\":1,"
        "\"observed_ticks\":9876543210,\"health\":\"degraded\",\"flags\":68,"
        "\"services\":{\"seen\":4,\"online\":2,\"transitioning\":1,"
        "\"stopped\":0,\"failed\":1,\"quarantined\":0,\"stale\":1,"
        "\"required_unavailable\":0},"
        "\"layers\":{\"seen\":3,\"integrated\":2,\"target_tested\":1,"
        "\"hardware_qualified\":0,\"required_unintegrated\":1}}";
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char buffer[DAK_SYSTEM_PULSE_JSON_MAX_BYTES];
    size_t written = 0u;

    CHECK(dak_system_pulse_json_encode(
        &snapshot, buffer, sizeof(buffer), &written) == DAK_SYSTEM_PULSE_JSON_OK);
    CHECK(strcmp(buffer, expected) == 0);
    CHECK(written == strlen(expected));
    CHECK(buffer[written] == '\0');
    return 1;
}

static int test_buffer_failure_is_transactional(void)
{
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char buffer[8];
    char original[sizeof(buffer)];
    size_t written = 123u;

    (void)memset(buffer, 'Q', sizeof(buffer));
    (void)memcpy(original, buffer, sizeof(buffer));

    CHECK(dak_system_pulse_json_encode(
        &snapshot, buffer, sizeof(buffer), &written) ==
        DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL);
    CHECK(memcmp(buffer, original, sizeof(buffer)) == 0);
    CHECK(written == 123u);
    return 1;
}

static int test_invalid_snapshot_is_rejected(void)
{
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char buffer[DAK_SYSTEM_PULSE_JSON_MAX_BYTES];
    char original[sizeof(buffer)];
    size_t written = 77u;

    (void)memset(buffer, 'R', sizeof(buffer));
    (void)memcpy(original, buffer, sizeof(buffer));

    snapshot.struct_size = 0u;
    CHECK(dak_system_pulse_json_encode(
        &snapshot, buffer, sizeof(buffer), &written) ==
        DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);
    CHECK(memcmp(buffer, original, sizeof(buffer)) == 0);
    CHECK(written == 77u);

    snapshot = make_snapshot();
    snapshot.version = DAK_SYSTEM_PULSE_JSON_ABI_VERSION + 1u;
    CHECK(dak_system_pulse_json_encode(
        &snapshot, buffer, sizeof(buffer), &written) ==
        DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);

    snapshot = make_snapshot();
    snapshot.health = UINT32_MAX;
    CHECK(dak_system_pulse_json_encode(
        &snapshot, buffer, sizeof(buffer), &written) ==
        DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);

    snapshot = make_snapshot();
    snapshot.services_online = 9u;
    CHECK(dak_system_pulse_json_encode(
        &snapshot, buffer, sizeof(buffer), &written) ==
        DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);

    snapshot = make_snapshot();
    snapshot.layers_integrated = snapshot.layers_seen + 1u;
    CHECK(dak_system_pulse_json_encode(
        &snapshot, buffer, sizeof(buffer), &written) ==
        DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);
    return 1;
}

static int test_empty_snapshot_and_arguments(void)
{
    dak_system_pulse_snapshot_v1 snapshot = {0};
    char buffer[DAK_SYSTEM_PULSE_JSON_MAX_BYTES];
    size_t written = 0u;

    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    snapshot.health = DAK_SYSTEM_PULSE_HEALTHY;

    CHECK(dak_system_pulse_json_encode(
        &snapshot, buffer, sizeof(buffer), &written) == DAK_SYSTEM_PULSE_JSON_OK);
    CHECK(strstr(buffer, "\"services\":{\"seen\":0") != NULL);
    CHECK(strstr(buffer, "\"layers\":{\"seen\":0") != NULL);
    CHECK(dak_system_pulse_json_encode(
        NULL, buffer, sizeof(buffer), &written) ==
        DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_json_encode(
        &snapshot, NULL, sizeof(buffer), &written) ==
        DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_json_encode(
        &snapshot, buffer, sizeof(buffer), NULL) ==
        DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT);
    CHECK(strcmp(dak_system_pulse_json_status_name(
        DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL), "buffer-too-small") == 0);
    return 1;
}

int main(void)
{
    if (!test_stable_json_shape() ||
        !test_buffer_failure_is_transactional() ||
        !test_invalid_snapshot_is_rejected() ||
        !test_empty_snapshot_and_arguments()) {
        return 1;
    }

    (void)puts("DAK System Pulse JSON tests passed");
    return 0;
}
