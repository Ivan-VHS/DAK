#include "reaper/intrinsics.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    size_t calls;
    ReaperSystemOperation last_operation;
} MockHost;

static int mock_dispatch(
    void *context,
    ReaperSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
) {
    MockHost *mock = (MockHost *)context;
    const uint64_t timestamp = UINT64_C(123456789);

    (void)input;
    (void)input_size;
    if (mock == NULL || output_size == NULL ||
        operation != REAPER_SYSTEM_CLOCK_MONOTONIC_NS ||
        output == NULL || output_capacity < sizeof timestamp) {
        return -1;
    }
    mock->calls += 1U;
    mock->last_operation = operation;
    (void)memcpy(output, &timestamp, sizeof timestamp);
    *output_size = sizeof timestamp;
    return 0;
}

static ReaperIntrinsicRequest clock_request(void) {
    const ReaperIntrinsicRequest request = {
        "clock.now",
        0U,
        0U,
        REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_CLOCK,
        REAPER_INTRINSIC_CAP_CLOCK
    };
    return request;
}

static void authorized_clock_intrinsic_dispatches_once(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        REAPER_SYSTEM_CAP_CLOCK,
        &mock,
        mock_dispatch
    };
    ReaperIntrinsicRequest request = clock_request();
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    uint64_t result = 0U;
    size_t result_size = 99U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof result, &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_OK);
    assert(result == UINT64_C(123456789));
    assert(result_size == sizeof result);
    assert(mock.calls == 1U);
    assert(mock.last_operation == REAPER_SYSTEM_CLOCK_MONOTONIC_NS);
    assert(system_error.status == REAPER_SYSTEM_OK);
    assert(intrinsic_error.code == REAPER_INTRINSIC_OK);
}

static void host_capability_is_checked_after_intrinsic_authorization(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        0U,
        &mock,
        mock_dispatch
    };
    ReaperIntrinsicRequest request = clock_request();
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    uint64_t result = 0U;
    size_t result_size = 77U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof result, &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_HOST_FAILURE);
    assert(result_size == 0U);
    assert(mock.calls == 0U);
    assert(system_error.status == REAPER_SYSTEM_ACCESS_DENIED);
    assert(intrinsic_error.code == REAPER_INTRINSIC_HOST_FAILURE);
}

static void adapter_only_intrinsic_is_not_sent_to_host(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        REAPER_SYSTEM_CAP_FS_HANDLE,
        &mock,
        mock_dispatch
    };
    const ReaperIntrinsicRequest request = {
        "mem.alloc", 1U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_ALLOCATE | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
        REAPER_INTRINSIC_CAP_MEMORY_ALLOC
    };
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    size_t result_size = 13U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, NULL, 0U, &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_NOT_EXECUTABLE);
    assert(result_size == 0U);
    assert(mock.calls == 0U);
}


static int security_mock_dispatch(
    void *context,
    ReaperSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
) {
    MockHost *mock = (MockHost *)context;
    uint32_t encoded = (uint32_t)operation;
    (void)input;
    (void)input_size;
    if (mock == NULL || output_size == NULL || output == NULL ||
        output_capacity < sizeof(encoded) ||
        (operation != REAPER_SYSTEM_PROCESS_SPAWN_ISOLATED &&
         operation != REAPER_SYSTEM_FS_WATCH_DIRECTORY &&
         operation != REAPER_SYSTEM_FS_INOTIFY_EXEC &&
         operation != REAPER_SYSTEM_PROCESS_ENVIRONMENT_NAMES &&
         operation != REAPER_SYSTEM_FS_ATOMIC_REPLACE)) {
        return -1;
    }
    ++mock->calls;
    mock->last_operation = operation;
    (void)memcpy(output, &encoded, sizeof(encoded));
    *output_size = sizeof(encoded);
    return 0;
}

static void isolated_spawn_checks_intrinsic_and_host_capabilities(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        REAPER_SYSTEM_CAP_PROCESS_CONTROL,
        &mock,
        security_mock_dispatch
    };
    ReaperIntrinsicRequest request = {
        "process.spawn_isolated", 4U, 0U,
        REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_PROCESS | REAPER_INTRINSIC_EFFECT_IO,
        REAPER_INTRINSIC_CAP_PROCESS_CONTROL | REAPER_INTRINSIC_CAP_PROCESS_ISOLATE
    };
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    uint32_t result = 0U;
    size_t result_size = 99U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof(result), &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_HOST_FAILURE);
    assert(result_size == 0U);
    assert(mock.calls == 0U);
    assert(system_error.status == REAPER_SYSTEM_ACCESS_DENIED);

    host.granted_capabilities |= REAPER_SYSTEM_CAP_PROCESS_ISOLATE;
    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof(result), &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_OK);
    assert(result_size == sizeof(result));
    assert(result == (uint32_t)REAPER_SYSTEM_PROCESS_SPAWN_ISOLATED);
    assert(mock.calls == 1U);
    assert(mock.last_operation == REAPER_SYSTEM_PROCESS_SPAWN_ISOLATED);
}

static void inotify_exec_checks_watch_and_isolation_capabilities(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        REAPER_SYSTEM_CAP_FS_HANDLE | REAPER_SYSTEM_CAP_FS_WATCH |
            REAPER_SYSTEM_CAP_PROCESS_CONTROL,
        &mock,
        security_mock_dispatch
    };
    ReaperIntrinsicRequest request = {
        "io.inotify_exec", 5U, 0U,
        REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_IO | REAPER_INTRINSIC_EFFECT_PROCESS,
        REAPER_INTRINSIC_CAP_FS_HANDLE | REAPER_INTRINSIC_CAP_FS_WATCH |
            REAPER_INTRINSIC_CAP_PROCESS_CONTROL | REAPER_INTRINSIC_CAP_PROCESS_ISOLATE
    };
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    uint32_t result = 0U;
    size_t result_size = 77U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof(result), &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_HOST_FAILURE);
    assert(result_size == 0U);
    assert(mock.calls == 0U);
    assert(system_error.status == REAPER_SYSTEM_ACCESS_DENIED);

    host.granted_capabilities |= REAPER_SYSTEM_CAP_PROCESS_ISOLATE;
    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof(result), &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_OK);
    assert(result == (uint32_t)REAPER_SYSTEM_FS_INOTIFY_EXEC);
    assert(mock.calls == 1U);
    assert(mock.last_operation == REAPER_SYSTEM_FS_INOTIFY_EXEC);
}

static void watch_directory_checks_watch_capability(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        REAPER_SYSTEM_CAP_FS_HANDLE,
        &mock,
        security_mock_dispatch
    };
    ReaperIntrinsicRequest request = {
        "io.watch_directory", 3U, 0U,
        REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_IO,
        REAPER_INTRINSIC_CAP_FS_HANDLE | REAPER_INTRINSIC_CAP_FS_WATCH
    };
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    uint32_t result = 0U;
    size_t result_size = 77U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof(result), &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_HOST_FAILURE);
    assert(result_size == 0U);
    assert(mock.calls == 0U);
    host.granted_capabilities |= REAPER_SYSTEM_CAP_FS_WATCH;
    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof(result), &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_OK);
    assert(result == (uint32_t)REAPER_SYSTEM_FS_WATCH_DIRECTORY);
    assert(mock.calls == 1U);
}


static void process_environment_names_uses_inspection_capability_only(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        REAPER_SYSTEM_CAP_PROCESS_INSPECT,
        &mock,
        security_mock_dispatch
    };
    ReaperIntrinsicRequest request = {
        "process.environment_names", 1U, 0U,
        REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_PROCESS | REAPER_INTRINSIC_EFFECT_IO,
        REAPER_INTRINSIC_CAP_PROCESS_INSPECT
    };
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    uint32_t result = 0U;
    size_t result_size = 0U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof(result), &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_OK);
    assert(result == (uint32_t)REAPER_SYSTEM_PROCESS_ENVIRONMENT_NAMES);
    assert(mock.calls == 1U);
    assert(mock.last_operation == REAPER_SYSTEM_PROCESS_ENVIRONMENT_NAMES);
}


static void atomic_replace_requires_filesystem_write_authority(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        0U,
        &mock,
        security_mock_dispatch
    };
    ReaperIntrinsicRequest request = {
        "io.atomic_replace", 4U, 0U,
        REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_IO | REAPER_INTRINSIC_EFFECT_MEMORY_READ,
        REAPER_INTRINSIC_CAP_FS_WRITE | REAPER_INTRINSIC_CAP_MEMORY_ACCESS
    };
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    uint32_t result = 0U;
    size_t result_size = 0U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof(result), &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_HOST_FAILURE);
    assert(result_size == 0U);
    assert(mock.calls == 0U);

    host.granted_capabilities |= REAPER_SYSTEM_CAP_FS_WRITE;
    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof(result), &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_OK);
    assert(result == (uint32_t)REAPER_SYSTEM_FS_ATOMIC_REPLACE);
    assert(mock.calls == 1U);
}

int main(void) {
    authorized_clock_intrinsic_dispatches_once();
    host_capability_is_checked_after_intrinsic_authorization();
    adapter_only_intrinsic_is_not_sent_to_host();
    isolated_spawn_checks_intrinsic_and_host_capabilities();
    watch_directory_checks_watch_capability();
    inotify_exec_checks_watch_and_isolation_capabilities();
    process_environment_names_uses_inspection_capability_only();
    atomic_replace_requires_filesystem_write_authority();
    puts("intrinsic host dispatch: 8 test groups passed");
    return 0;
}
