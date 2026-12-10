#include "dak/graphics/gpu_runtime.h"

#include <string.h>

static bool valid_resource_state(DakGpuResourceState state)
{
    return state >= DAK_GPU_STATE_COMMON && state <= DAK_GPU_STATE_ACCELERATION_STRUCTURE;
}

static bool command_list_valid(const DakGpuCommandList *list)
{
    return list != NULL &&
        list->abi_version == DAK_GPU_ABI_VERSION &&
        list->struct_size == (uint32_t)sizeof(*list) &&
        list->command_count <= DAK_GPU_MAX_COMMANDS &&
        list->queue >= DAK_GPU_QUEUE_GRAPHICS &&
        list->queue <= DAK_GPU_QUEUE_COPY;
}

static DakGpuStatus observe_backend_status(DakGpuRuntime *runtime, DakGpuStatus status)
{
    if (runtime != NULL && status == DAK_GPU_DEVICE_LOST) runtime->device_lost = true;
    return status;
}

static DakGpuResource *find_resource_mutable(DakGpuRuntime *runtime, uint32_t resource_id)
{
    uint32_t index;
    if (runtime == NULL || resource_id == 0U) return NULL;
    for (index = 0U; index < DAK_GPU_MAX_RESOURCES; ++index) {
        if (runtime->resources[index].alive &&
            runtime->resources[index].resource_id == resource_id) {
            return &runtime->resources[index];
        }
    }
    return NULL;
}

const DakGpuResource *dak_gpu_resource_find(
    const DakGpuRuntime *runtime, uint32_t resource_id
)
{
    uint32_t index;
    if (runtime == NULL || resource_id == 0U || !runtime->initialized) return NULL;
    for (index = 0U; index < DAK_GPU_MAX_RESOURCES; ++index) {
        if (runtime->resources[index].alive &&
            runtime->resources[index].resource_id == resource_id) {
            return &runtime->resources[index];
        }
    }
    return NULL;
}

static DakGpuResourceState effective_resource_state(
    const DakGpuRuntime *runtime, const DakGpuCommandList *list, uint32_t resource_id
)
{
    uint32_t index = list->command_count;
    while (index > 0U) {
        const DakGpuCommand *command = &list->commands[--index];
        if (command->kind == DAK_GPU_COMMAND_BARRIER &&
            command->resource_id == resource_id) {
            return command->after_state;
        }
    }
    {
        const DakGpuResource *resource = dak_gpu_resource_find(runtime, resource_id);
        return resource != NULL ? resource->state : DAK_GPU_STATE_UNDEFINED;
    }
}

static DakGpuResourceState resource_state_before_command(
    const DakGpuRuntime *runtime, const DakGpuCommandList *list,
    uint32_t resource_id, uint32_t command_index
)
{
    const DakGpuResource *resource = dak_gpu_resource_find(runtime, resource_id);
    DakGpuResourceState state = resource != NULL ? resource->state : DAK_GPU_STATE_UNDEFINED;
    uint32_t index;
    for (index = 0U; index < command_index; ++index) {
        const DakGpuCommand *command = &list->commands[index];
        if (command->kind == DAK_GPU_COMMAND_BARRIER &&
            command->resource_id == resource_id) state = command->after_state;
    }
    return state;
}

static DakGpuStatus append_command(DakGpuCommandList *list, const DakGpuCommand *command)
{
    if (!command_list_valid(list) || command == NULL) return DAK_GPU_ABI_MISMATCH;
    if (list->command_count >= DAK_GPU_MAX_COMMANDS) return DAK_GPU_CAPACITY;
    list->commands[list->command_count++] = *command;
    return DAK_GPU_OK;
}

static bool description_valid(
    const DakGpuRuntime *runtime, const DakGpuResourceDesc *description
)
{
    if (runtime == NULL || description == NULL) return false;
    if (description->kind < DAK_GPU_RESOURCE_BUFFER ||
        description->kind > DAK_GPU_RESOURCE_ACCELERATION_STRUCTURE ||
        description->byte_size == 0U || description->byte_size > DAK_GPU_MAX_RESOURCE_BYTES ||
        description->mip_levels == 0U ||
        description->sample_count == 0U) return false;
    if (description->kind != DAK_GPU_RESOURCE_BUFFER &&
        (description->width == 0U || description->height == 0U ||
         description->width > runtime->device.max_texture_dimension ||
         description->height > runtime->device.max_texture_dimension)) return false;
    if (description->kind == DAK_GPU_RESOURCE_TEXTURE_3D &&
        (description->depth == 0U ||
         description->depth > runtime->device.max_texture_dimension)) return false;
    if (description->kind == DAK_GPU_RESOURCE_ACCELERATION_STRUCTURE &&
        (runtime->device.feature_bits & (DAK_GPU_FEATURE_HARDWARE_RAY_TRACING |
                                         DAK_GPU_FEATURE_BVH_BLAS)) !=
            (DAK_GPU_FEATURE_HARDWARE_RAY_TRACING | DAK_GPU_FEATURE_BVH_BLAS)) return false;
    return true;
}

DakGpuStatus dak_gpu_runtime_init(
    DakGpuRuntime *runtime, const DakGpuDeviceInfo *device,
    const DakGpuBackendOps *operations, void *backend_user_data
)
{
    if (runtime == NULL || device == NULL || operations == NULL) return DAK_GPU_INVALID_ARGUMENT;
    if (device->abi_version != DAK_GPU_ABI_VERSION ||
        device->struct_size != (uint32_t)sizeof(*device) ||
        operations->abi_version != DAK_GPU_ABI_VERSION ||
        operations->struct_size != (uint32_t)sizeof(*operations)) return DAK_GPU_ABI_MISMATCH;
    if (device->backend < DAK_GPU_BACKEND_DX12 || device->backend > DAK_GPU_BACKEND_REFERENCE ||
        device->queue_count == 0U || device->max_texture_dimension == 0U ||
        device->max_texture_dimension > DAK_GPU_MAX_TEXTURE_DIMENSION ||
        device->max_dispatch_groups[0] == 0U || device->max_dispatch_groups[1] == 0U ||
        device->max_dispatch_groups[2] == 0U || operations->create_resource == NULL ||
        operations->destroy_resource == NULL || operations->submit == NULL ||
        operations->wait_fence == NULL) return DAK_GPU_INVALID_ARGUMENT;

    (void)memset(runtime, 0, sizeof(*runtime));
    runtime->abi_version = DAK_GPU_ABI_VERSION;
    runtime->struct_size = (uint32_t)sizeof(*runtime);
    runtime->device = *device;
    runtime->operations = *operations;
    runtime->backend_user_data = backend_user_data;
    runtime->next_resource_id = 1U;
    runtime->initialized = true;
    return DAK_GPU_OK;
}

bool dak_gpu_device_supports(const DakGpuRuntime *runtime, uint64_t required_features)
{
    return runtime != NULL && runtime->initialized && !runtime->device_lost &&
        required_features != 0U &&
        runtime->device.capabilities_verified &&
        (runtime->device.feature_bits & required_features) == required_features;
}

DakGpuStatus dak_gpu_resource_create(
    DakGpuRuntime *runtime, const DakGpuResourceDesc *description, DakGpuResource *resource
)
{
    uint32_t index;
    uint64_t backend_handle = 0U;
    DakGpuResource *slot = NULL;
    DakGpuStatus status;
    if (runtime == NULL || resource == NULL || !runtime->initialized) return DAK_GPU_INVALID_ARGUMENT;
    if (runtime->device_lost) return DAK_GPU_DEVICE_LOST;
    if (description != NULL && description->kind == DAK_GPU_RESOURCE_ACCELERATION_STRUCTURE &&
        (runtime->device.feature_bits & (DAK_GPU_FEATURE_HARDWARE_RAY_TRACING |
                                         DAK_GPU_FEATURE_BVH_BLAS)) !=
            (DAK_GPU_FEATURE_HARDWARE_RAY_TRACING | DAK_GPU_FEATURE_BVH_BLAS)) {
        return DAK_GPU_CAPABILITY_DENIED;
    }
    if (!description_valid(runtime, description)) return DAK_GPU_INVALID_ARGUMENT;
    for (index = 0U; index < DAK_GPU_MAX_RESOURCES; ++index) {
        if (!runtime->resources[index].alive) { slot = &runtime->resources[index]; break; }
    }
    if (slot == NULL || runtime->next_resource_id == UINT32_MAX) return DAK_GPU_CAPACITY;
    status = runtime->operations.create_resource(runtime->backend_user_data, description, &backend_handle);
    if (status != DAK_GPU_OK) return observe_backend_status(runtime, status);
    if (backend_handle == 0U) return DAK_GPU_BACKEND_ERROR;
    (void)memset(slot, 0, sizeof(*slot));
    slot->resource_id = runtime->next_resource_id++;
    slot->generation = 1U;
    slot->backend_handle = backend_handle;
    slot->description = *description;
    slot->state = DAK_GPU_STATE_COMMON;
    slot->alive = true;
    *resource = *slot;
    return DAK_GPU_OK;
}

DakGpuStatus dak_gpu_resource_destroy(DakGpuRuntime *runtime, uint32_t resource_id)
{
    DakGpuResource *resource;
    DakGpuStatus status;
    if (runtime == NULL || !runtime->initialized) return DAK_GPU_INVALID_ARGUMENT;
    if (runtime->device_lost) return DAK_GPU_DEVICE_LOST;
    resource = find_resource_mutable(runtime, resource_id);
    if (resource == NULL) return DAK_GPU_NOT_FOUND;
    status = runtime->operations.destroy_resource(runtime->backend_user_data, resource->backend_handle);
    if (status != DAK_GPU_OK) return observe_backend_status(runtime, status);
    (void)memset(resource, 0, sizeof(*resource));
    return DAK_GPU_OK;
}

void dak_gpu_command_list_init(DakGpuCommandList *list, DakGpuQueueKind queue)
{
    if (list == NULL) return;
    (void)memset(list, 0, sizeof(*list));
    list->abi_version = DAK_GPU_ABI_VERSION;
    list->struct_size = (uint32_t)sizeof(*list);
    list->queue = queue;
}

DakGpuStatus dak_gpu_command_barrier(
    const DakGpuRuntime *runtime, DakGpuCommandList *list, uint32_t resource_id,
    DakGpuResourceState before_state, DakGpuResourceState after_state
)
{
    DakGpuCommand command;
    const DakGpuResource *resource;
    if (runtime == NULL || !runtime->initialized || !command_list_valid(list) ||
        !valid_resource_state(before_state) || !valid_resource_state(after_state) ||
        before_state == after_state) return DAK_GPU_INVALID_ARGUMENT;
    if (runtime->device_lost) return DAK_GPU_DEVICE_LOST;
    resource = dak_gpu_resource_find(runtime, resource_id);
    if (resource == NULL) return DAK_GPU_NOT_FOUND;
    if (effective_resource_state(runtime, list, resource_id) != before_state) return DAK_GPU_INVALID_STATE;
    (void)memset(&command, 0, sizeof(command));
    command.kind = DAK_GPU_COMMAND_BARRIER;
    command.resource_id = resource_id;
    command.before_state = before_state;
    command.after_state = after_state;
    return append_command(list, &command);
}

DakGpuStatus dak_gpu_command_dispatch(
    const DakGpuRuntime *runtime, DakGpuCommandList *list, uint32_t resource_id,
    uint32_t groups_x, uint32_t groups_y, uint32_t groups_z
)
{
    DakGpuCommand command;
    if (runtime == NULL || !command_list_valid(list) ||
        groups_x == 0U || groups_y == 0U || groups_z == 0U) return DAK_GPU_INVALID_ARGUMENT;
    if (!dak_gpu_device_supports(runtime, DAK_GPU_FEATURE_COMPUTE |
                                          DAK_GPU_FEATURE_COMMAND_QUEUES)) return DAK_GPU_CAPABILITY_DENIED;
    if (list->queue != DAK_GPU_QUEUE_COMPUTE) return DAK_GPU_INVALID_STATE;
    if (groups_x > runtime->device.max_dispatch_groups[0] ||
        groups_y > runtime->device.max_dispatch_groups[1] ||
        groups_z > runtime->device.max_dispatch_groups[2]) return DAK_GPU_CAPACITY;
    if (resource_id != 0U) {
        if (dak_gpu_resource_find(runtime, resource_id) == NULL) return DAK_GPU_NOT_FOUND;
        if (effective_resource_state(runtime, list, resource_id) != DAK_GPU_STATE_UNORDERED_ACCESS)
            return DAK_GPU_INVALID_STATE;
    }
    (void)memset(&command, 0, sizeof(command));
    command.kind = DAK_GPU_COMMAND_DISPATCH;
    command.resource_id = resource_id;
    command.x = groups_x; command.y = groups_y; command.z = groups_z;
    return append_command(list, &command);
}

DakGpuStatus dak_gpu_command_copy(
    const DakGpuRuntime *runtime, DakGpuCommandList *list,
    uint32_t source_resource_id, uint32_t destination_resource_id,
    uint64_t byte_count
)
{
    DakGpuCommand command;
    const DakGpuResource *source;
    const DakGpuResource *destination;
    if (runtime == NULL || !runtime->initialized || !command_list_valid(list) ||
        source_resource_id == 0U || destination_resource_id == 0U ||
        source_resource_id == destination_resource_id || byte_count == 0U)
        return DAK_GPU_INVALID_ARGUMENT;
    if (runtime->device_lost) return DAK_GPU_DEVICE_LOST;
    if (!dak_gpu_device_supports(runtime, DAK_GPU_FEATURE_COMMAND_QUEUES))
        return DAK_GPU_CAPABILITY_DENIED;
    if (list->queue != DAK_GPU_QUEUE_COPY) return DAK_GPU_INVALID_STATE;
    source = dak_gpu_resource_find(runtime, source_resource_id);
    destination = dak_gpu_resource_find(runtime, destination_resource_id);
    if (source == NULL || destination == NULL) return DAK_GPU_NOT_FOUND;
    if (byte_count > source->description.byte_size ||
        byte_count > destination->description.byte_size) return DAK_GPU_CAPACITY;
    if (effective_resource_state(runtime, list, source_resource_id) != DAK_GPU_STATE_COPY_SOURCE ||
        effective_resource_state(runtime, list, destination_resource_id) != DAK_GPU_STATE_COPY_DESTINATION)
        return DAK_GPU_INVALID_STATE;
    (void)memset(&command, 0, sizeof(command));
    command.kind = DAK_GPU_COMMAND_COPY;
    command.resource_id = destination_resource_id;
    command.secondary_resource_id = source_resource_id;
    command.byte_count = byte_count;
    return append_command(list, &command);
}

DakGpuStatus dak_gpu_command_draw(
    const DakGpuRuntime *runtime, DakGpuCommandList *list, uint32_t resource_id,
    uint32_t vertex_count, uint32_t instance_count
)
{
    DakGpuCommand command;
    if (runtime == NULL || !command_list_valid(list) ||
        vertex_count == 0U || instance_count == 0U) return DAK_GPU_INVALID_ARGUMENT;
    if (!dak_gpu_device_supports(runtime, DAK_GPU_FEATURE_GRAPHICS |
                                          DAK_GPU_FEATURE_COMMAND_QUEUES)) return DAK_GPU_CAPABILITY_DENIED;
    if (list->queue != DAK_GPU_QUEUE_GRAPHICS) return DAK_GPU_INVALID_STATE;
    if (resource_id != 0U) {
        if (dak_gpu_resource_find(runtime, resource_id) == NULL) return DAK_GPU_NOT_FOUND;
        if (effective_resource_state(runtime, list, resource_id) != DAK_GPU_STATE_RENDER_TARGET)
            return DAK_GPU_INVALID_STATE;
    }
    (void)memset(&command, 0, sizeof(command));
    command.kind = DAK_GPU_COMMAND_DRAW;
    command.resource_id = resource_id;
    command.x = vertex_count; command.y = instance_count;
    return append_command(list, &command);
}

DakGpuStatus dak_gpu_command_trace_rays(
    const DakGpuRuntime *runtime, DakGpuCommandList *list, uint32_t acceleration_structure_id,
    uint32_t width, uint32_t height, uint32_t depth
)
{
    DakGpuCommand command;
    const DakGpuResource *resource;
    const uint64_t required = DAK_GPU_FEATURE_HARDWARE_RAY_TRACING |
        DAK_GPU_FEATURE_BVH_TLAS | DAK_GPU_FEATURE_BVH_BLAS |
        DAK_GPU_FEATURE_INTERSECTION_SHADER | DAK_GPU_FEATURE_CLOSEST_HIT_SHADER |
        DAK_GPU_FEATURE_MISS_SHADER | DAK_GPU_FEATURE_SHADER_BINDING_TABLE;
    if (runtime == NULL || !command_list_valid(list) || acceleration_structure_id == 0U ||
        width == 0U || height == 0U || depth == 0U) return DAK_GPU_INVALID_ARGUMENT;
    if (!dak_gpu_device_supports(runtime, required)) return DAK_GPU_CAPABILITY_DENIED;
    if (list->queue != DAK_GPU_QUEUE_GRAPHICS) return DAK_GPU_INVALID_STATE;
    resource = dak_gpu_resource_find(runtime, acceleration_structure_id);
    if (resource == NULL) return DAK_GPU_NOT_FOUND;
    if (resource->description.kind != DAK_GPU_RESOURCE_ACCELERATION_STRUCTURE ||
        effective_resource_state(runtime, list, acceleration_structure_id) != DAK_GPU_STATE_ACCELERATION_STRUCTURE)
        return DAK_GPU_INVALID_STATE;
    (void)memset(&command, 0, sizeof(command));
    command.kind = DAK_GPU_COMMAND_TRACE_RAYS;
    command.resource_id = acceleration_structure_id;
    command.x = width; command.y = height; command.z = depth;
    return append_command(list, &command);
}

static bool command_list_resources_valid(
    const DakGpuRuntime *runtime, const DakGpuCommandList *list
)
{
    uint32_t index;
    for (index = 0U; index < list->command_count; ++index) {
        const DakGpuCommand *command = &list->commands[index];
        const DakGpuResource *resource;
        if (command->kind < DAK_GPU_COMMAND_BARRIER || command->kind > DAK_GPU_COMMAND_TRACE_RAYS)
            return false;
        if (command->kind == DAK_GPU_COMMAND_BARRIER) {
            resource = dak_gpu_resource_find(runtime, command->resource_id);
            if (resource == NULL || !valid_resource_state(command->before_state) ||
                !valid_resource_state(command->after_state) ||
                command->before_state == command->after_state ||
                resource_state_before_command(runtime, list, command->resource_id, index) !=
                    command->before_state) return false;
        } else if (command->kind == DAK_GPU_COMMAND_DISPATCH) {
            if (list->queue != DAK_GPU_QUEUE_COMPUTE || command->x == 0U ||
                command->y == 0U || command->z == 0U ||
                command->x > runtime->device.max_dispatch_groups[0] ||
                command->y > runtime->device.max_dispatch_groups[1] ||
                command->z > runtime->device.max_dispatch_groups[2] ||
                (runtime->device.feature_bits & DAK_GPU_FEATURE_COMPUTE) == 0U) return false;
            if (command->resource_id != 0U &&
                resource_state_before_command(runtime, list, command->resource_id, index) !=
                    DAK_GPU_STATE_UNORDERED_ACCESS) return false;
        } else if (command->kind == DAK_GPU_COMMAND_DRAW) {
            if (list->queue != DAK_GPU_QUEUE_GRAPHICS || command->x == 0U ||
                command->y == 0U ||
                (runtime->device.feature_bits & DAK_GPU_FEATURE_GRAPHICS) == 0U) return false;
            if (command->resource_id != 0U &&
                resource_state_before_command(runtime, list, command->resource_id, index) !=
                    DAK_GPU_STATE_RENDER_TARGET) return false;
        } else if (command->kind == DAK_GPU_COMMAND_COPY) {
            const DakGpuResource *destination = dak_gpu_resource_find(runtime, command->resource_id);
            const DakGpuResource *source = dak_gpu_resource_find(runtime, command->secondary_resource_id);
            if (list->queue != DAK_GPU_QUEUE_COPY || destination == NULL || source == NULL ||
                command->byte_count == 0U ||
                command->byte_count > destination->description.byte_size ||
                command->byte_count > source->description.byte_size ||
                resource_state_before_command(runtime, list, command->resource_id, index) !=
                    DAK_GPU_STATE_COPY_DESTINATION ||
                resource_state_before_command(runtime, list, command->secondary_resource_id, index) !=
                    DAK_GPU_STATE_COPY_SOURCE) return false;
        } else if (command->kind == DAK_GPU_COMMAND_TRACE_RAYS) {
            const uint64_t required = DAK_GPU_FEATURE_HARDWARE_RAY_TRACING |
                DAK_GPU_FEATURE_BVH_TLAS | DAK_GPU_FEATURE_BVH_BLAS |
                DAK_GPU_FEATURE_INTERSECTION_SHADER | DAK_GPU_FEATURE_CLOSEST_HIT_SHADER |
                DAK_GPU_FEATURE_MISS_SHADER | DAK_GPU_FEATURE_SHADER_BINDING_TABLE;
            resource = dak_gpu_resource_find(runtime, command->resource_id);
            if (list->queue != DAK_GPU_QUEUE_GRAPHICS || resource == NULL ||
                resource->description.kind != DAK_GPU_RESOURCE_ACCELERATION_STRUCTURE ||
                command->x == 0U || command->y == 0U || command->z == 0U ||
                (runtime->device.feature_bits & required) != required ||
                resource_state_before_command(runtime, list, command->resource_id, index) !=
                    DAK_GPU_STATE_ACCELERATION_STRUCTURE) return false;
        }
    }
    return true;
}

DakGpuStatus dak_gpu_submit(
    DakGpuRuntime *runtime, const DakGpuCommandList *list, uint64_t *signal_fence_value
)
{
    uint64_t fence_value = 0U;
    uint32_t index;
    DakGpuStatus status;
    if (runtime == NULL || signal_fence_value == NULL || !runtime->initialized)
        return DAK_GPU_INVALID_ARGUMENT;
    if (runtime->device_lost) return DAK_GPU_DEVICE_LOST;
    if (!command_list_valid(list) || list->command_count == 0U) return DAK_GPU_ABI_MISMATCH;
    if (!dak_gpu_device_supports(runtime, DAK_GPU_FEATURE_COMMAND_QUEUES |
                                          DAK_GPU_FEATURE_FENCES)) return DAK_GPU_CAPABILITY_DENIED;
    if (!command_list_resources_valid(runtime, list)) return DAK_GPU_INVALID_STATE;
    status = runtime->operations.submit(runtime->backend_user_data, list, &fence_value);
    if (status != DAK_GPU_OK) return observe_backend_status(runtime, status);
    if (fence_value <= runtime->last_submitted_fence) {
        runtime->device_lost = true;
        return DAK_GPU_BACKEND_ERROR;
    }
    for (index = 0U; index < list->command_count; ++index) {
        const DakGpuCommand *command = &list->commands[index];
        if (command->kind == DAK_GPU_COMMAND_BARRIER) {
            DakGpuResource *resource = find_resource_mutable(runtime, command->resource_id);
            if (resource == NULL) {
                runtime->device_lost = true;
                return DAK_GPU_BACKEND_ERROR;
            }
            resource->state = command->after_state;
        }
    }
    runtime->last_submitted_fence = fence_value;
    *signal_fence_value = fence_value;
    return DAK_GPU_OK;
}

DakGpuStatus dak_gpu_wait_fence(DakGpuRuntime *runtime, uint64_t fence_value)
{
    if (runtime == NULL || !runtime->initialized || fence_value == 0U) return DAK_GPU_INVALID_ARGUMENT;
    if (runtime->device_lost) return DAK_GPU_DEVICE_LOST;
    if (fence_value > runtime->last_submitted_fence) return DAK_GPU_INVALID_STATE;
    return observe_backend_status(runtime,
        runtime->operations.wait_fence(runtime->backend_user_data, fence_value));
}

DakGpuStatus dak_gpu_descriptor_heap_init(
    const DakGpuRuntime *runtime, DakGpuDescriptorHeap *heap,
    uint32_t descriptor_type, uint32_t capacity
)
{
    if (runtime == NULL || heap == NULL || descriptor_type == 0U ||
        capacity == 0U || capacity > DAK_GPU_MAX_DESCRIPTOR_COUNT) return DAK_GPU_INVALID_ARGUMENT;
    if (!dak_gpu_device_supports(runtime, DAK_GPU_FEATURE_DESCRIPTOR_HEAPS))
        return DAK_GPU_CAPABILITY_DENIED;
    heap->capacity = capacity; heap->allocated = 0U; heap->descriptor_type = descriptor_type;
    return DAK_GPU_OK;
}

DakGpuStatus dak_gpu_descriptor_heap_allocate(
    DakGpuDescriptorHeap *heap, uint32_t count, uint32_t *first_index
)
{
    if (heap == NULL || first_index == NULL || count == 0U ||
        heap->capacity == 0U || heap->allocated > heap->capacity) return DAK_GPU_INVALID_ARGUMENT;
    if (count > heap->capacity - heap->allocated) return DAK_GPU_CAPACITY;
    *first_index = heap->allocated;
    heap->allocated += count;
    return DAK_GPU_OK;
}

DakGpuStatus dak_gpu_compile_shader(
    DakGpuRuntime *runtime, const DakGpuShaderRequest *request, DakGpuShaderBinary *binary
)
{
    uint64_t required;
    if (runtime == NULL || request == NULL || binary == NULL ||
        request->source == NULL || request->source_bytes == 0U ||
        request->source_bytes > DAK_GPU_MAX_SHADER_BYTES ||
        request->entry_point == NULL || request->entry_point[0] == '\0' ||
        request->profile == NULL || request->profile[0] == '\0' ||
        binary->bytes == NULL || binary->capacity == 0U) return DAK_GPU_INVALID_ARGUMENT;
    if (request->format == DAK_GPU_SHADER_DXIL) required = DAK_GPU_FEATURE_DXIL;
    else if (request->format == DAK_GPU_SHADER_SPIRV) required = DAK_GPU_FEATURE_SPIRV;
    else return DAK_GPU_UNSUPPORTED;
    if (runtime->device_lost) return DAK_GPU_DEVICE_LOST;
    if (!dak_gpu_device_supports(runtime, required)) return DAK_GPU_CAPABILITY_DENIED;
    if (runtime->operations.compile_shader == NULL) return DAK_GPU_UNSUPPORTED;
    if (binary->capacity > DAK_GPU_MAX_SHADER_BYTES) return DAK_GPU_CAPACITY;
    binary->format = request->format;
    binary->byte_count = 0U;
    binary->reflection_hash = 0U;
    {
        DakGpuStatus status = runtime->operations.compile_shader(
            runtime->backend_user_data, request, binary
        );
        if (status != DAK_GPU_OK) {
            binary->byte_count = 0U;
            binary->reflection_hash = 0U;
            return observe_backend_status(runtime, status);
        }
        if (binary->byte_count == 0U || binary->byte_count > binary->capacity ||
            binary->format != request->format) {
            binary->byte_count = 0U;
            binary->reflection_hash = 0U;
            return DAK_GPU_BACKEND_ERROR;
        }
    }
    return DAK_GPU_OK;
}

DakGpuStatus dak_gpu_ray_pipeline_create(
    DakGpuRuntime *runtime, const DakGpuRayPipelineDesc *description, uint64_t *pipeline_handle
)
{
    const uint64_t required = DAK_GPU_FEATURE_HARDWARE_RAY_TRACING |
        DAK_GPU_FEATURE_BVH_TLAS | DAK_GPU_FEATURE_BVH_BLAS |
        DAK_GPU_FEATURE_INTERSECTION_SHADER | DAK_GPU_FEATURE_CLOSEST_HIT_SHADER |
        DAK_GPU_FEATURE_MISS_SHADER | DAK_GPU_FEATURE_SHADER_BINDING_TABLE |
        DAK_GPU_FEATURE_ROOT_SIGNATURES;
    DakGpuStatus status;
    if (runtime == NULL || description == NULL || pipeline_handle == NULL ||
        description->ray_generation_count != 1U || description->miss_count == 0U ||
        description->hit_group_count == 0U || description->intersection_shader_count == 0U ||
        description->closest_hit_shader_count == 0U || description->sbt_record_count == 0U ||
        description->sbt_record_count > 4096U) return DAK_GPU_INVALID_ARGUMENT;
    if (runtime->device_lost) return DAK_GPU_DEVICE_LOST;
    if (!dak_gpu_device_supports(runtime, required)) return DAK_GPU_CAPABILITY_DENIED;
    if (runtime->operations.create_ray_pipeline == NULL) return DAK_GPU_UNSUPPORTED;
    *pipeline_handle = 0U;
    status = runtime->operations.create_ray_pipeline(
        runtime->backend_user_data, description, pipeline_handle
    );
    if (status != DAK_GPU_OK) return observe_backend_status(runtime, status);
    return *pipeline_handle != 0U ? DAK_GPU_OK : DAK_GPU_BACKEND_ERROR;
}

DakGpuStatus dak_gpu_swap_chain_validate(
    const DakGpuRuntime *runtime, const DakGpuSwapChainDesc *description
)
{
    uint64_t required = DAK_GPU_FEATURE_SWAP_CHAIN;
    if (runtime != NULL && runtime->device_lost) return DAK_GPU_DEVICE_LOST;
    if (runtime == NULL || description == NULL ||
        description->width == 0U || description->height == 0U ||
        description->width > DAK_GPU_MAX_TEXTURE_DIMENSION ||
        description->height > DAK_GPU_MAX_TEXTURE_DIMENSION ||
        description->buffer_count < 2U || description->buffer_count > 4U ||
        description->present_mode < DAK_GPU_PRESENT_FIFO ||
        description->present_mode > DAK_GPU_PRESENT_IMMEDIATE) return DAK_GPU_INVALID_ARGUMENT;
    if (description->request_vsync) required |= DAK_GPU_FEATURE_VSYNC;
    if (description->request_vrr) required |= DAK_GPU_FEATURE_VRR;
    if (description->color_space == DAK_GPU_COLORSPACE_REC2020_PQ)
        required |= DAK_GPU_FEATURE_HDR | DAK_GPU_FEATURE_REC2020_PQ;
    else if (description->color_space != DAK_GPU_COLORSPACE_SRGB) return DAK_GPU_UNSUPPORTED;
    return dak_gpu_device_supports(runtime, required) ? DAK_GPU_OK : DAK_GPU_CAPABILITY_DENIED;
}

DakGpuStatus dak_gpu_present(DakGpuRuntime *runtime, const DakGpuSwapChainDesc *description)
{
    DakGpuStatus status = dak_gpu_swap_chain_validate(runtime, description);
    if (status != DAK_GPU_OK) return status;
    if (runtime->operations.present == NULL) return DAK_GPU_UNSUPPORTED;
    return observe_backend_status(runtime, runtime->operations.present(
        runtime->backend_user_data,
        description->request_vsync ? 1U : 0U,
        description->request_vrr || description->present_mode == DAK_GPU_PRESENT_IMMEDIATE
    ));
}

DakGpuStatus dak_gpu_mark_device_removed(DakGpuRuntime *runtime)
{
    if (runtime == NULL || !runtime->initialized) return DAK_GPU_INVALID_ARGUMENT;
    runtime->device_lost = true;
    return DAK_GPU_OK;
}

DakGpuStatus dak_gpu_recover_device(DakGpuRuntime *runtime)
{
    uint32_t index;
    DakGpuStatus status;
    if (runtime == NULL || !runtime->initialized) return DAK_GPU_INVALID_ARGUMENT;
    if (!runtime->device_lost) return DAK_GPU_INVALID_STATE;
    if ((runtime->device.feature_bits & DAK_GPU_FEATURE_DEVICE_REMOVED_RECOVERY) == 0U)
        return DAK_GPU_CAPABILITY_DENIED;
    if (runtime->operations.recover == NULL) return DAK_GPU_UNSUPPORTED;
    status = runtime->operations.recover(runtime->backend_user_data);
    if (status != DAK_GPU_OK) return status;
    for (index = 0U; index < DAK_GPU_MAX_RESOURCES; ++index)
        (void)memset(&runtime->resources[index], 0, sizeof(runtime->resources[index]));
    runtime->last_submitted_fence = 0U;
    runtime->device_lost = false;
    return DAK_GPU_OK;
}

const char *dak_gpu_status_name(DakGpuStatus status)
{
    switch (status) {
        case DAK_GPU_OK: return "ok";
        case DAK_GPU_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_GPU_ABI_MISMATCH: return "abi-mismatch";
        case DAK_GPU_CAPABILITY_DENIED: return "capability-denied";
        case DAK_GPU_CAPACITY: return "capacity";
        case DAK_GPU_NOT_FOUND: return "not-found";
        case DAK_GPU_INVALID_STATE: return "invalid-state";
        case DAK_GPU_DEVICE_LOST: return "device-lost";
        case DAK_GPU_BACKEND_ERROR: return "backend-error";
        case DAK_GPU_UNSUPPORTED: return "unsupported";
        default: return "unknown";
    }
}
