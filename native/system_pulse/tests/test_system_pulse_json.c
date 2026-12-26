#include "dak/system/pulse_json.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\\n", \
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
    snapshot.flags = DAK_SYSTEM_PULSE_FLAG_STALE_SERVICE |
        DAK_SYSTEM_PULSE_FLAG_REQUIRED_LAYER_UNINTEGRATED;
    snapshot.observed_ticks = UINT64_C(1844674407370955161);
    snapshot.services_seen = 3u;
    snapshot.services_online = 1u;
    snapshot.services_transitioning = 1u;
    snapshot.services_failed = 1u;
    snapshot.services_stale = 1u;
    snapshot.required_services_unavailable = 1u;
    snapshot.layers_seen = 4u;
    snapshot.layers_integrated = 3u;
    snapshot.layers_target_tested = 2u;
    snapshot.required_layers_unintegrated = 1u;
    return snapshot;
}

static int test_sizing_and_deterministic_encoding(void)
{
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char encoded[1024];
    size_t required = 0u;
    size_t written;

    CHECK(dak_system_pulse_json_encode_v1(&snapshot, NULL, 0u, &required) ==
        DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL);
    CHECK(required > 1u && required < sizeof(encoded));

    CHECK(dak_system_pulse_json_encode_v1(&snapshot, encoded,
        sizeof(encoded), &written) == DAK_SYSTEM_PULSE_JSON_OK);
    CHECK(written == required);
    CHECK(encoded[written - 2u] == '}');
    CHECK(encoded[written - 1u] == '\0');
    CHECK(strstr(encoded, "\"schema\":\"dak.system-pulse.v1\"") != NULL);
    CHECK(strstr(encoded, "\"health\":\"degraded\"") != NULL);
    CHECK(strstr(encoded, "\"observed_ticks\":1844674407370955161") != NULL);
    CHECK(strstr(encoded, "\"services\":{\"seen\":3,\"online\":1") != NULL);
    CHECK(strstr(encoded, "\"required_unintegrated\":1") != NULL);
    CHECK(strcmp(dak_system_pulse_json_status_name(
        DAK_SYSTEM_PULSE_JSON_OK), "ok") == 0);
    return 1;
}

static int test_short_buffer_is_not_modified(void)
{
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char buffer[16] = "leave-me-alone";
    char before[sizeof(buffer)];
    size_t required = 0u;
    (void)memcpy(before, buffer, sizeof(buffer));

    CHECK(dak_system_pulse_json_encode_v1(&snapshot, buffer, 4u, &required) ==
        DAK_SYSTEM_PULSE_JSON_BUFFER_TOO_SMALL);
    CHECK(required > 4u);
    CHECK(memcmp(buffer, before, sizeof(buffer)) == 0);
    return 1;
}

static int test_invalid_snapshots_and_arguments_fail_closed(void)
{
    dak_system_pulse_snapshot_v1 snapshot = make_snapshot();
    char buffer[32] = "untouched";
    char before[sizeof(buffer)];
    size_t required = 99u;
    (void)memcpy(before, buffer, sizeof(buffer));

    snapshot.version += 1u;
    CHECK(dak_system_pulse_json_encode_v1(&snapshot, buffer,
        sizeof(buffer), &required) == DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);
    CHECK(required == 0u);
    CHECK(memcmp(buffer, before, sizeof(buffer)) == 0);

    snapshot = make_snapshot();
    snapshot.services_online = 0u;
    CHECK(dak_system_pulse_json_encode_v1(&snapshot, buffer,
        sizeof(buffer), &required) == DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);
    CHECK(memcmp(buffer, before, sizeof(buffer)) == 0);
    CHECK(dak_system_pulse_json_encode_v1(&snapshot, buffer,
        sizeof(buffer), NULL) == DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_json_encode_v1(&snapshot, NULL, 1u,
        &required) == DAK_SYSTEM_PULSE_JSON_INVALID_ARGUMENT);
    CHECK(dak_system_pulse_json_encode_v1(NULL, buffer,
        sizeof(buffer), &required) == DAK_SYSTEM_PULSE_JSON_INVALID_SNAPSHOT);
    return 1;
}

int main(void)
{
    if (!test_sizing_and_deterministic_encoding() ||
        !test_short_buffer_is_not_modified() ||
        !test_invalid_snapshots_and_arguments_fail_closed()) {
        return 1;
    }
    puts("DAK System Pulse JSON tests passed");
    return 0;
}
