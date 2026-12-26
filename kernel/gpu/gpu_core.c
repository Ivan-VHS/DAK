#include "gpu_core.h"
#include <string.h>
#define DAK_GPU_KNOWN_USAGE (DAK_GPU_BUFFER_READ | DAK_GPU_BUFFER_WRITE | \
    DAK_GPU_BUFFER_VERTEX | DAK_GPU_BUFFER_INDEX | DAK_GPU_BUFFER_UNIFORM | \
    DAK_GPU_BUFFER_STORAGE | DAK_GPU_BUFFER_COPY_SOURCE | DAK_GPU_BUFFER_COPY_DESTINATION)
static dak_gpu_buffer *resolve(dak_gpu_device *device, uint32_t slot, uint32_t generation) {
    dak_gpu_buffer *buffer;
    if (slot >= device->buffer_capacity) return NULL;
    buffer = &device->buffers[slot];
    if (buffer->active == 0u || buffer->handle.generation != generation) return NULL;
    return buffer;
}
dak_gpu_status dak_gpu_device_init(
    dak_gpu_device *device, dak_gpu_buffer *storage, size_t capacity,
    const dak_gpu_backend *backend) {
    if (device == NULL || storage == NULL || backend == NULL ||
        capacity == 0u || capacity > DAK_GPU_MAX_BUFFERS ||
        backend->max_buffer_bytes == 0u || backend->allocate == NULL ||
        backend->release == NULL || backend->submit == NULL ||
        backend->completed == NULL) return DAK_GPU_INVALID_ARGUMENT;
    memset(storage, 0, capacity * sizeof(*storage));
    device->buffers = storage;
    device->buffer_capacity = capacity;
    device->next_generation = 1u;
    device->last_submitted_sequence = 0u;
    device->initialized = DAK_GPU_DEVICE_STATE_READY;
    
    device->backend = *backend;
    return DAK_GPU_OK;
}
dak_gpu_status dak_gpu_buffer_create(
    dak_gpu_device *device, uint64_t size_bytes, uint32_t usage,
    dak_gpu_buffer_handle *handle) {
    size_t index;
    uint64_t token = 0u;
    if (device == NULL || handle == NULL || device->initialized == 0u)
        return DAK_GPU_INVALID_ARGUMENT;
    if (device->initialized == DAK_GPU_DEVICE_STATE_SHUTTING_DOWN) return DAK_GPU_BUSY;
    if (size_bytes == 0u || size_bytes > device->backend.max_buffer_bytes ||
        usage == 0u || (usage & ~DAK_GPU_KNOWN_USAGE) != 0u)
        return DAK_GPU_INVALID_ARGUMENT;
    handle->slot = UINT32_MAX;
    handle->generation = 0u;
    for (index = 0u; index < device->buffer_capacity; ++index)
        if (device->buffers[index].active == 0u) break;
    if (index == device->buffer_capacity) return DAK_GPU_LIMIT;
    if (device->backend.allocate(device->backend.context, size_bytes, usage, &token) != 0)
        return DAK_GPU_BACKEND_FAILURE;
    if (device->next_generation == 0u || device->next_generation == UINT32_MAX) {
        (void)device->backend.release(device->backend.context, token);
        return DAK_GPU_SEQUENCE_ERROR;
    }
    device->buffers[index].handle.slot = (uint32_t)index;
    device->buffers[index].handle.generation = device->next_generation++;
    device->buffers[index].size_bytes = size_bytes;
    device->buffers[index].backend_token = token;
    device->buffers[index].usage = usage;
    device->buffers[index].active = 1u;
    *handle = device->buffers[index].handle;
    return DAK_GPU_OK;
}
dak_gpu_status dak_gpu_buffer_destroy(
    dak_gpu_device *device, dak_gpu_buffer_handle handle) {
    dak_gpu_buffer *buffer;
    if (device == NULL || device->initialized == 0u) return DAK_GPU_NOT_INITIALIZED;
    if (device->initialized == DAK_GPU_DEVICE_STATE_SHUTTING_DOWN) return DAK_GPU_BUSY;
    buffer = resolve(device, handle.slot, handle.generation);
    if (buffer == NULL) return DAK_GPU_STALE_HANDLE;
    if (buffer->last_use_sequence != 0u) {
        const int completed = device->backend.completed(
            device->backend.context, buffer->last_use_sequence);
        if (completed < 0) return DAK_GPU_BACKEND_FAILURE;
        if (completed == 0) return DAK_GPU_BUSY;
    }
    if (device->backend.release(device->backend.context, buffer->backend_token) != 0)
        return DAK_GPU_BACKEND_FAILURE;
    memset(buffer, 0, sizeof(*buffer));
    return DAK_GPU_OK;
}
static dak_gpu_status validate_commands(
    dak_gpu_device *device, const dak_gpu_command *commands, size_t command_count) {
    size_t index;
    for (index = 0u; index < command_count; ++index) {
        const dak_gpu_command *command = &commands[index];
        dak_gpu_buffer *destination;
        dak_gpu_buffer *source;
        if (command->reserved != 0u) return DAK_GPU_INVALID_ARGUMENT;
        if (command->opcode == DAK_GPU_OP_BARRIER) {
            if (command->destination_slot != UINT32_MAX ||
                command->source_slot != UINT32_MAX ||
                command->destination_generation != 0u ||
                command->source_generation != 0u ||
                command->destination_offset != 0u ||
                command->source_offset != 0u ||
                command->length != 0u || command->value != 0u)
                return DAK_GPU_INVALID_ARGUMENT;
            continue;
        }
        if (command->length == 0u) return DAK_GPU_INVALID_ARGUMENT;
        destination = resolve(device, command->destination_slot,
                              command->destination_generation);
        if (destination == NULL) return DAK_GPU_STALE_HANDLE;
        if (command->destination_offset > destination->size_bytes ||
            command->length > destination->size_bytes - command->destination_offset)
            return DAK_GPU_OUT_OF_RANGE;
        if ((destination->usage & DAK_GPU_BUFFER_WRITE) == 0u)
            return DAK_GPU_ACCESS_DENIED;
        if (command->opcode == DAK_GPU_OP_CLEAR) {
            if ((destination->usage & (DAK_GPU_BUFFER_STORAGE | DAK_GPU_BUFFER_COPY_DESTINATION)) == 0u)
                return DAK_GPU_ACCESS_DENIED;
        } else if (command->opcode == DAK_GPU_OP_COPY) {
            source = resolve(device, command->source_slot, command->source_generation);
            if (source == NULL) return DAK_GPU_STALE_HANDLE;
            if (command->source_offset > source->size_bytes ||
                command->length > source->size_bytes - command->source_offset)
                return DAK_GPU_OUT_OF_RANGE;
            if ((source->usage & (DAK_GPU_BUFFER_READ | DAK_GPU_BUFFER_COPY_SOURCE)) == 0u ||
                (destination->usage & DAK_GPU_BUFFER_COPY_DESTINATION) == 0u)
                return DAK_GPU_ACCESS_DENIED;
        } else {
            return DAK_GPU_INVALID_ARGUMENT;
        }
    }
    return DAK_GPU_OK;
}
dak_gpu_status dak_gpu_submit(
    dak_gpu_device *device, const dak_gpu_command *commands,
    size_t command_count, uint64_t *sequence) {
    uint64_t assigned;
    dak_gpu_status status;
    if (sequence != NULL) *sequence = 0u;
    if (device == NULL || device->initialized == 0u) return DAK_GPU_NOT_INITIALIZED;
    if (device->initialized == DAK_GPU_DEVICE_STATE_SHUTTING_DOWN) return DAK_GPU_BUSY;
    if (commands == NULL || command_count == 0u ||
        command_count > DAK_GPU_MAX_COMMANDS || sequence == NULL)
        return DAK_GPU_INVALID_ARGUMENT;
    status = validate_commands(device, commands, command_count);
    if (status != DAK_GPU_OK) return status;
    if (device->last_submitted_sequence == UINT64_MAX)
        return DAK_GPU_SEQUENCE_ERROR;
    assigned = device->last_submitted_sequence + 1u;
    if (device->backend.submit(device->backend.context, device->buffers,
                               device->buffer_capacity, commands,
                               command_count, assigned) != 0)
        return DAK_GPU_BACKEND_FAILURE;
    device->last_submitted_sequence = assigned;
    {
        size_t index;
        for (index = 0u; index < command_count; ++index) {
            const dak_gpu_command *command = &commands[index];
            dak_gpu_buffer *destination;
            if (command->opcode == DAK_GPU_OP_BARRIER) continue;
            destination = resolve(device, command->destination_slot,
                                  command->destination_generation);
            if (destination != NULL) destination->last_use_sequence = assigned;
            if (command->opcode == DAK_GPU_OP_COPY) {
                dak_gpu_buffer *source = resolve(device, command->source_slot,
                                                 command->source_generation);
                if (source != NULL) source->last_use_sequence = assigned;
            }
        }
    }
    *sequence = assigned;
    return DAK_GPU_OK;
}
dak_gpu_status dak_gpu_device_shutdown(dak_gpu_device *device) {
    size_t index;

    if (device == NULL) return DAK_GPU_INVALID_ARGUMENT;
    if (device->initialized == 0u) return DAK_GPU_NOT_INITIALIZED;
    device->initialized = DAK_GPU_DEVICE_STATE_SHUTTING_DOWN;

    /* Preflight every fence before releasing anything. A busy device remains
     * fully intact so its owner can wait and retry without losing resources. */
    for (index = 0u; index < device->buffer_capacity; ++index) {
        const dak_gpu_buffer *buffer = &device->buffers[index];
        int completed;

        if (buffer->active == 0u || buffer->last_use_sequence == 0u) continue;
        completed = device->backend.completed(
            device->backend.context, buffer->last_use_sequence);
        if (completed < 0) return DAK_GPU_BACKEND_FAILURE;
        if (completed == 0) return DAK_GPU_BUSY;
    }

    /* Backend release is not assumed to be atomic. Clear each successful slot
     * immediately, allowing a later retry without double-releasing its token. */
    for (index = 0u; index < device->buffer_capacity; ++index) {
        dak_gpu_buffer *buffer = &device->buffers[index];
        if (buffer->active == 0u) continue;
        if (device->backend.release(
                device->backend.context, buffer->backend_token) != 0) {
            return DAK_GPU_BACKEND_FAILURE;
        }
        memset(buffer, 0, sizeof(*buffer));
    }

    device->buffers = NULL;
    device->buffer_capacity = 0u;
    device->next_generation = 0u;
    device->last_submitted_sequence = 0u;
    
    device->initialized = DAK_GPU_DEVICE_STATE_INACTIVE;
    memset(&device->backend, 0, sizeof(device->backend));
    return DAK_GPU_OK;
}

dak_gpu_status dak_gpu_fence_complete(
    dak_gpu_device *device, uint64_t sequence, int *complete) {
    if (complete != NULL) *complete = 0;
    if (device == NULL || complete == NULL || device->initialized == 0u)
        return DAK_GPU_INVALID_ARGUMENT;
    if (sequence == 0u || sequence > device->last_submitted_sequence)
        return DAK_GPU_SEQUENCE_ERROR;
    {
        const int state = device->backend.completed(device->backend.context, sequence);
        if (state < 0) return DAK_GPU_BACKEND_FAILURE;
        *complete = state > 0;
    }
    return DAK_GPU_OK;
}
const char *dak_gpu_status_name(dak_gpu_status status) {
    switch (status) {
        case DAK_GPU_OK: return "ok";
        case DAK_GPU_INVALID_ARGUMENT: return "invalid argument";
        case DAK_GPU_NOT_INITIALIZED: return "not initialized";
        case DAK_GPU_LIMIT: return "limit";
        case DAK_GPU_STALE_HANDLE: return "stale handle";
        case DAK_GPU_BUSY: return "resource busy";
        case DAK_GPU_ACCESS_DENIED: return "access denied";
        case DAK_GPU_OUT_OF_RANGE: return "out of range";
        case DAK_GPU_BACKEND_FAILURE: return "backend failure";
        case DAK_GPU_SEQUENCE_ERROR: return "sequence error";
        default: return "unknown GPU status";
    }
}
