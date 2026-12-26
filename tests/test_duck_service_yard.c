#include "duck_service_yard.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

typedef struct service_fixture {
    int starts;
    int stops;
    int healthy;
    int fail_start;
} service_fixture;

static int start_service(void *context)
{
    service_fixture *fixture = (service_fixture *)context;
    ++fixture->starts;
    return fixture->fail_start;
}

static int stop_service(void *context)
{
    service_fixture *fixture = (service_fixture *)context;
    ++fixture->stops;
    return 0;
}

static int service_health(void *context)
{
    const service_fixture *fixture = (const service_fixture *)context;
    return fixture->healthy ? 0 : -1;
}

static void make_descriptor(
    duck_service_descriptor_v1 *descriptor,
    uint32_t id,
    const char *name,
    uint64_t capabilities,
    service_fixture *fixture
)
{
    (void)memset(descriptor, 0, sizeof(*descriptor));
    descriptor->abi_version = 1u;
    descriptor->struct_size = (uint32_t)sizeof(*descriptor);
    descriptor->service_id = id;
    descriptor->required_capabilities = capabilities;
    descriptor->restart_limit = 2u;
    (void)strncpy(descriptor->name, name, sizeof(descriptor->name) - 1u);
    descriptor->start = start_service;
    descriptor->stop = stop_service;
    descriptor->health = service_health;
    descriptor->context = fixture;
}

static int test_service_yard(void)
{
    duck_service_yard yard;
    duck_service_descriptor_v1 broker, files, missing, broken;
    service_fixture broker_fixture = {0,0,1,0};
    service_fixture files_fixture = {0,0,1,0};
    service_fixture broken_fixture = {0,0,1,1};
    duck_service_state state;
    uint32_t restarts;

    duck_service_yard_init(&yard);
    make_descriptor(&broker, 1u, "device-broker", UINT64_C(0x01), &broker_fixture);
    make_descriptor(&files, 2u, "file-service", UINT64_C(0x02), &files_fixture);
    files.dependency_count = 1u;
    files.dependencies[0] = 1u;

    CHECK(duck_service_register(&yard, &broker, 0u) == DUCK_SERVICE_CAPABILITY_DENIED);
    CHECK(duck_service_register(&yard, &broker, UINT64_C(0x01)) == DUCK_SERVICE_OK);
    CHECK(duck_service_register(&yard, &broker, UINT64_C(0x01)) == DUCK_SERVICE_DUPLICATE_ID);
    CHECK(duck_service_register(&yard, &files, UINT64_C(0x02)) == DUCK_SERVICE_OK);
    CHECK(duck_service_start(&yard, 2u) == DUCK_SERVICE_DEPENDENCY_NOT_READY);
    CHECK(duck_service_start(&yard, 1u) == DUCK_SERVICE_OK);
    CHECK(duck_service_start(&yard, 2u) == DUCK_SERVICE_OK);
    CHECK(duck_service_stop(&yard, 1u) == DUCK_SERVICE_DEPENDENTS_ACTIVE);
    CHECK(duck_service_health_check(&yard, 2u) == DUCK_SERVICE_OK);
    CHECK(duck_service_stop(&yard, 2u) == DUCK_SERVICE_OK);
    CHECK(duck_service_stop(&yard, 1u) == DUCK_SERVICE_OK);
    CHECK(broker_fixture.stops == 1 && files_fixture.stops == 1);

    CHECK(duck_service_register(&yard, &files, UINT64_C(0x02)) == DUCK_SERVICE_DUPLICATE_ID);
    make_descriptor(&missing, 3u, "orphan-service", 0u, &files_fixture);
    missing.dependency_count = 1u;
    missing.dependencies[0] = 99u;
    CHECK(duck_service_register(&yard, &missing, 0u) == DUCK_SERVICE_DEPENDENCY_MISSING);

    CHECK(duck_service_start(&yard, 1u) == DUCK_SERVICE_OK);
    files_fixture.healthy = 1;
    CHECK(duck_service_restart(&yard, 2u) == DUCK_SERVICE_OK);
    files_fixture.healthy = 0;
    CHECK(duck_service_health_check(&yard, 2u) == DUCK_SERVICE_HEALTH_FAILED);
    CHECK(duck_service_query(&yard, 2u, &state, &restarts) == DUCK_SERVICE_OK);
    CHECK(state == DUCK_SERVICE_FAILED && restarts == 1u);
    files_fixture.healthy = 1;
    CHECK(duck_service_start(&yard, 2u) == DUCK_SERVICE_OK);
    CHECK(duck_service_shutdown_all(&yard) == DUCK_SERVICE_OK);
    CHECK(duck_service_query(&yard, 1u, &state, &restarts) == DUCK_SERVICE_OK);
    CHECK(state == DUCK_SERVICE_STOPPED);
    CHECK(duck_service_yard_invariants_valid(&yard));

    make_descriptor(&broken, 4u, "broken-service", 0u, &broken_fixture);
    CHECK(duck_service_register(&yard, &broken, 0u) == DUCK_SERVICE_OK);
    CHECK(duck_service_start(&yard, 4u) == DUCK_SERVICE_CALLBACK_FAILED);
    CHECK(duck_service_query(&yard, 4u, &state, &restarts) == DUCK_SERVICE_OK);
    CHECK(state == DUCK_SERVICE_FAILED && restarts == 1u);
    CHECK(duck_service_start(&yard, 4u) == DUCK_SERVICE_CALLBACK_FAILED);
    CHECK(duck_service_start(&yard, 4u) == DUCK_SERVICE_RESTART_LIMIT);
    CHECK(duck_service_yard_invariants_valid(&yard));
    return 1;
}

int main(void)
{
    if (!test_service_yard()) return 1;
    puts("Duck Service Yard tests: ok");
    return 0;
}
