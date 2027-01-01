#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/reaper/system.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t calls;
    DakSystemOperation last_operation;
} MockHost;

static int mock_dispatch(void *context, DakSystemOperation operation,
                         const void *input, size_t input_size,
                         void *output, size_t output_capacity,
                         size_t *output_size)
{
    MockHost *mock = (MockHost *)context;
    uint32_t encoded_operation = (uint32_t)operation;
    (void)input;
    (void)input_size;
    ++mock->calls;
    mock->last_operation = operation;
    if (output == NULL || output_capacity < sizeof(encoded_operation) ||
        output_size == NULL) {
        return -1;
    }
    memcpy(output, &encoded_operation, sizeof(encoded_operation));
    *output_size = sizeof(encoded_operation);
    return 0;
}

static void test_operation_catalog(void)
{
    const DakSystemOperationInfo *isolated =
        dak_system_operation_find(DAK_SYSTEM_PROCESS_SPAWN_ISOLATED);
    const DakSystemOperationInfo *watch =
        dak_system_operation_find(DAK_SYSTEM_FS_WATCH_DIRECTORY);
    const DakSystemOperationInfo *inotify =
        dak_system_operation_find(DAK_SYSTEM_FS_INOTIFY_EXEC);
    const DakSystemOperationInfo *environment =
        dak_system_operation_find(DAK_SYSTEM_PROCESS_ENVIRONMENT_NAMES);

    assert(isolated != NULL);
    assert(strcmp(isolated->name, "process.spawn_isolated") == 0);
    assert(isolated->required_capabilities ==
           (DAK_SYSTEM_CAP_PROCESS_CONTROL | DAK_SYSTEM_CAP_PROCESS_ISOLATE));

    assert(watch != NULL);
    assert(strcmp(watch->name, "fs.watch_directory") == 0);
    assert(watch->required_capabilities ==
           (DAK_SYSTEM_CAP_FS_HANDLE | DAK_SYSTEM_CAP_FS_WATCH));

    assert(environment != NULL);
    assert(strcmp(environment->name, "process.environment_names") == 0);
    assert(environment->required_capabilities == DAK_SYSTEM_CAP_PROCESS_INSPECT);

    assert(inotify != NULL);
    assert(strcmp(inotify->name, "fs.inotify_exec") == 0);
    assert(inotify->required_capabilities ==
           (DAK_SYSTEM_CAP_FS_HANDLE | DAK_SYSTEM_CAP_FS_WATCH |
            DAK_SYSTEM_CAP_PROCESS_CONTROL | DAK_SYSTEM_CAP_PROCESS_ISOLATE));
}

static void test_isolated_spawn_requires_independent_capability(void)
{
    MockHost mock = {0U, DAK_SYSTEM_OP_INVALID};
    DakSystemHost host = {
        DAK_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(DakSystemHost),
        DAK_SYSTEM_CAP_PROCESS_CONTROL,
        &mock,
        mock_dispatch
    };
    DakSystemError error = {0};
    uint32_t result = 0U;
    size_t result_size = 0U;

    assert(dak_system_invoke(&host, DAK_SYSTEM_PROCESS_SPAWN_ISOLATED,
        NULL, 0U, &result, sizeof(result), &result_size, &error)
        == DAK_SYSTEM_ACCESS_DENIED);
    assert(mock.calls == 0U);

    host.granted_capabilities |= DAK_SYSTEM_CAP_PROCESS_ISOLATE;
    assert(dak_system_invoke(&host, DAK_SYSTEM_PROCESS_SPAWN_ISOLATED,
        NULL, 0U, &result, sizeof(result), &result_size, &error)
        == DAK_SYSTEM_OK);
    assert(mock.calls == 1U);
    assert(mock.last_operation == DAK_SYSTEM_PROCESS_SPAWN_ISOLATED);
    assert(result == (uint32_t)DAK_SYSTEM_PROCESS_SPAWN_ISOLATED);
    assert(result_size == sizeof(result));
}

static void test_inotify_exec_requires_watch_and_isolation_capabilities(void)
{
    MockHost mock = {0U, DAK_SYSTEM_OP_INVALID};
    DakSystemHost host = {
        DAK_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(DakSystemHost),
        DAK_SYSTEM_CAP_FS_HANDLE | DAK_SYSTEM_CAP_FS_WATCH |
            DAK_SYSTEM_CAP_PROCESS_CONTROL,
        &mock,
        mock_dispatch
    };
    DakSystemError error = {0};
    uint32_t result = 0U;
    size_t result_size = 0U;

    assert(dak_system_invoke(&host, DAK_SYSTEM_FS_INOTIFY_EXEC,
        NULL, 0U, &result, sizeof(result), &result_size, &error)
        == DAK_SYSTEM_ACCESS_DENIED);
    assert(mock.calls == 0U);

    host.granted_capabilities |= DAK_SYSTEM_CAP_PROCESS_ISOLATE;
    assert(dak_system_invoke(&host, DAK_SYSTEM_FS_INOTIFY_EXEC,
        NULL, 0U, &result, sizeof(result), &result_size, &error)
        == DAK_SYSTEM_OK);
    assert(mock.calls == 1U);
    assert(mock.last_operation == DAK_SYSTEM_FS_INOTIFY_EXEC);
    assert(result == (uint32_t)DAK_SYSTEM_FS_INOTIFY_EXEC);
}

static void test_missing_provider_fails_closed(void)
{
    DakSystemHost host = {
        DAK_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(DakSystemHost),
        DAK_SYSTEM_CAP_FS_HANDLE | DAK_SYSTEM_CAP_FS_WATCH |
            DAK_SYSTEM_CAP_PROCESS_CONTROL | DAK_SYSTEM_CAP_PROCESS_ISOLATE,
        NULL,
        NULL
    };
    DakSystemError error = {0};
    uint32_t result = 0U;
    size_t result_size = 0U;

    assert(dak_system_invoke(&host, DAK_SYSTEM_FS_INOTIFY_EXEC,
        NULL, 0U, &result, sizeof(result), &result_size, &error)
        == DAK_SYSTEM_ADAPTER_UNAVAILABLE);
    assert(result_size == 0U);
}

int main(void)
{
    test_operation_catalog();
    test_isolated_spawn_requires_independent_capability();
    test_inotify_exec_requires_watch_and_isolation_capabilities();
    test_missing_provider_fails_closed();
    puts("DAK Reaper security operation ABI tests passed");
    return 0;
}
