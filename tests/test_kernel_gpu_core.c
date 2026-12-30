#include "gpu_core.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct fake_backend {
    uint64_t next_token;
    uint64_t fail_release_token;
    uint64_t last_sequence;
    uint32_t release_attempts;
    uint32_t released_count;
    uint32_t submit_calls;
    uint32_t completed_calls;
    int completion_state;
    int fail_allocate;
    int fail_submit;
} fake_backend;

static int fake_allocate(void *context, uint64_t size_bytes,
                         uint32_t usage, uint64_t *token)
{
    fake_backend *backend = (fake_backend *)context;
    assert(size_bytes != 0u);
    assert(usage != 0u);
    if (backend->fail_allocate != 0) return -1;
    *token = ++backend->next_token;
    return 0;
}

static int fake_release(void *context, uint64_t token)
{
    fake_backend *backend = (fake_backend *)context;
    ++backend->release_attempts;
    if (token == backend->fail_release_token) return -1;
    ++backend->released_count;
    return 0;
}

static int fake_submit(void *context, const dak_gpu_buffer *buffers,
                       size_t buffer_count, const dak_gpu_command *commands,
                       size_t command_count, uint64_t sequence)
{
    fake_backend *backend = (fake_backend *)context;
    assert(buffers != NULL);
    assert(buffer_count != 0u);
    assert(commands != NULL);
    assert(command_count != 0u);
    assert(sequence != 0u);
    ++backend->submit_calls;
    if (backend->fail_submit != 0) return -1;
    backend->last_sequence = sequence;
    return 0;
}

static int fake_completed(void *context, uint64_t sequence)
{
    fake_backend *backend = (fake_backend *)context;
    assert(sequence != 0u);
    ++backend->completed_calls;
    return backend->completion_state;
}

static dak_gpu_backend make_backend(fake_backend *state)
{
    dak_gpu_backend backend;
    memset(&backend, 0, sizeof(backend));
    backend.context = state;
    backend.max_buffer_bytes = 1024u;
    backend.allocate = fake_allocate;
    backend.release = fake_release;
    backend.submit = fake_submit;
    backend.completed = fake_completed;
    return backend;
}

static void init_device(dak_gpu_device *device, dak_gpu_buffer *storage,
                        size_t capacity, fake_backend *state)
{
    const dak_gpu_backend backend = make_backend(state);
    assert(dak_gpu_device_init(device, storage, capacity, &backend) == DAK_GPU_OK);
}

static dak_gpu_buffer_handle create_buffer(dak_gpu_device *device, uint32_t usage)
{
    dak_gpu_buffer_handle handle;
    assert(dak_gpu_buffer_create(device, 128u, usage, &handle) == DAK_GPU_OK);
    return handle;
}

static dak_gpu_command make_clear(dak_gpu_buffer_handle handle, uint64_t length)
{
    dak_gpu_command command;
    memset(&command, 0, sizeof(command));
    command.opcode = DAK_GPU_OP_CLEAR;
    command.destination_slot = handle.slot;
    command.destination_generation = handle.generation;
    command.source_slot = UINT32_MAX;
    command.length = length;
    command.value = 0x10203040u;
    return command;
}

static void test_init_and_argument_validation(void)
{
    dak_gpu_device device;
    dak_gpu_buffer storage[2];
    fake_backend state;
    dak_gpu_backend backend;

    memset(&device, 0, sizeof(device));
    memset(&state, 0, sizeof(state));
    backend = make_backend(&state);
    assert(dak_gpu_device_init(NULL, storage, 2u, &backend) == DAK_GPU_INVALID_ARGUMENT);
    assert(dak_gpu_device_init(&device, NULL, 2u, &backend) == DAK_GPU_INVALID_ARGUMENT);
    assert(dak_gpu_device_init(&device, storage, 0u, &backend) == DAK_GPU_INVALID_ARGUMENT);
    assert(dak_gpu_device_init(&device, storage, DAK_GPU_MAX_BUFFERS + 1u,
                               &backend) == DAK_GPU_INVALID_ARGUMENT);
    backend.completed = NULL;
    assert(dak_gpu_device_init(&device, storage, 2u, &backend) == DAK_GPU_INVALID_ARGUMENT);
    backend = make_backend(&state);
    init_device(&device, storage, 2u, &state);

    assert(dak_gpu_device_shutdown(NULL) == DAK_GPU_INVALID_ARGUMENT);
    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_OK);
    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_NOT_INITIALIZED);
}

static void test_create_destroy_and_generation_handles(void)
{
    dak_gpu_device device;
    dak_gpu_buffer storage[2];
    fake_backend state;
    dak_gpu_buffer_handle first;
    dak_gpu_buffer_handle second;

    memset(&state, 0, sizeof(state));
    init_device(&device, storage, 2u, &state);
    assert(dak_gpu_buffer_create(&device, 0u, DAK_GPU_BUFFER_WRITE, &first) ==
           DAK_GPU_INVALID_ARGUMENT);
    assert(dak_gpu_buffer_create(&device, 1025u, DAK_GPU_BUFFER_WRITE, &first) ==
           DAK_GPU_INVALID_ARGUMENT);
    assert(dak_gpu_buffer_create(&device, 32u, 0u, &first) == DAK_GPU_INVALID_ARGUMENT);
    assert(dak_gpu_buffer_create(&device, 32u, 0x80000000u, &first) ==
           DAK_GPU_INVALID_ARGUMENT);

    first = create_buffer(&device, DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE);
    assert(dak_gpu_buffer_destroy(&device, first) == DAK_GPU_OK);
    second = create_buffer(&device, DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE);
    assert(second.slot == first.slot);
    assert(second.generation != first.generation);
    assert(dak_gpu_buffer_destroy(&device, first) == DAK_GPU_STALE_HANDLE);
    assert(dak_gpu_buffer_destroy(&device, second) == DAK_GPU_OK);
    assert(state.released_count == 2u);
    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_OK);
}

static void test_submit_bounds_and_backend_failure(void)
{
    dak_gpu_device device;
    dak_gpu_buffer storage[2];
    fake_backend state;
    dak_gpu_buffer_handle handle;
    dak_gpu_command command;
    uint64_t sequence = 77u;

    memset(&state, 0, sizeof(state));
    init_device(&device, storage, 2u, &state);
    handle = create_buffer(&device, DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE);

    command = make_clear(handle, 129u);
    assert(dak_gpu_submit(&device, &command, 1u, &sequence) == DAK_GPU_OUT_OF_RANGE);
    assert(sequence == 0u);
    command = make_clear(handle, 64u);
    command.reserved = 1u;
    assert(dak_gpu_submit(&device, &command, 1u, &sequence) == DAK_GPU_INVALID_ARGUMENT);
    command = make_clear(handle, 64u);
    state.fail_submit = 1;
    assert(dak_gpu_submit(&device, &command, 1u, &sequence) == DAK_GPU_BACKEND_FAILURE);
    assert(sequence == 0u);
    assert(device.last_submitted_sequence == 0u);
    state.fail_submit = 0;
    assert(dak_gpu_submit(&device, &command, 1u, &sequence) == DAK_GPU_OK);
    assert(sequence == 1u);
    assert(device.buffers[handle.slot].last_use_sequence == sequence);
    state.completion_state = 1;
    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_OK);
}

static void test_shutdown_busy_is_non_destructive(void)
{
    dak_gpu_device device;
    dak_gpu_buffer storage[3];
    fake_backend state;
    dak_gpu_buffer_handle untouched;
    dak_gpu_buffer_handle in_flight;
    dak_gpu_command command;
    uint64_t sequence;

    memset(&state, 0, sizeof(state));
    state.completion_state = 0;
    init_device(&device, storage, 3u, &state);
    untouched = create_buffer(&device, DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE);
    in_flight = create_buffer(&device, DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE);
    command = make_clear(in_flight, 64u);
    assert(dak_gpu_submit(&device, &command, 1u, &sequence) == DAK_GPU_OK);

    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_BUSY);
    assert(device.initialized == DAK_GPU_DEVICE_STATE_SHUTTING_DOWN);
    assert(device.buffers[untouched.slot].active == 1u);
    assert(device.buffers[in_flight.slot].active == 1u);
    assert(state.release_attempts == 0u);
    assert(state.released_count == 0u);
    {
        dak_gpu_buffer_handle rejected;
        assert(dak_gpu_buffer_create(&device, 32u,
                   DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE, &rejected) == DAK_GPU_BUSY);
        assert(dak_gpu_buffer_destroy(&device, untouched) == DAK_GPU_BUSY);
        assert(dak_gpu_submit(&device, &command, 1u, &sequence) == DAK_GPU_BUSY);
    }

    state.completion_state = 1;
    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_OK);
    assert(state.released_count == 2u);
    assert(device.initialized == 0u);
}

static void test_shutdown_backend_completion_error_is_non_destructive(void)
{
    dak_gpu_device device;
    dak_gpu_buffer storage[2];
    fake_backend state;
    dak_gpu_buffer_handle handle;
    dak_gpu_command command;
    uint64_t sequence;

    memset(&state, 0, sizeof(state));
    state.completion_state = -1;
    init_device(&device, storage, 2u, &state);
    handle = create_buffer(&device, DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE);
    command = make_clear(handle, 32u);
    assert(dak_gpu_submit(&device, &command, 1u, &sequence) == DAK_GPU_OK);

    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_BACKEND_FAILURE);
    assert(device.initialized == DAK_GPU_DEVICE_STATE_SHUTTING_DOWN);
    assert(device.buffers[handle.slot].active == 1u);
    assert(state.release_attempts == 0u);
    assert(state.released_count == 0u);
    assert(dak_gpu_buffer_create(&device, 32u,
               DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE, &handle) == DAK_GPU_BUSY);
    state.completion_state = 1;
    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_OK);
}

static void test_shutdown_release_failure_can_be_retried(void)
{
    dak_gpu_device device;
    dak_gpu_buffer storage[3];
    fake_backend state;
    dak_gpu_buffer_handle first;
    dak_gpu_buffer_handle second;

    memset(&state, 0, sizeof(state));
    state.fail_release_token = 2u;
    init_device(&device, storage, 3u, &state);
    first = create_buffer(&device, DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE);
    second = create_buffer(&device, DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE);
    assert(first.slot < second.slot);

    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_BACKEND_FAILURE);
    assert(device.initialized == DAK_GPU_DEVICE_STATE_SHUTTING_DOWN);
    assert(device.buffers[first.slot].active == 0u);
    assert(device.buffers[second.slot].active == 1u);
    assert(state.released_count == 1u);
    assert(state.release_attempts == 2u);
    {
        dak_gpu_buffer_handle rejected;
        assert(dak_gpu_buffer_create(&device, 32u,
                   DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_STORAGE, &rejected) == DAK_GPU_BUSY);
    }

    state.fail_release_token = 0u;
    assert(dak_gpu_device_shutdown(&device) == DAK_GPU_OK);
    assert(device.initialized == 0u);
    assert(state.released_count == 2u);
    assert(state.release_attempts == 3u);
}

int main(void)
{
    test_init_and_argument_validation();
    test_create_destroy_and_generation_handles();
    test_submit_bounds_and_backend_failure();
    test_shutdown_busy_is_non_destructive();
    test_shutdown_backend_completion_error_is_non_destructive();
    test_shutdown_release_failure_can_be_retried();
    puts("Duck kernel GPU core lifecycle contracts: OK");
    return 0;
}
