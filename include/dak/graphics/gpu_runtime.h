#ifndef DAK_GRAPHICS_GPU_RUNTIME_H
#define DAK_GRAPHICS_GPU_RUNTIME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GPU_ABI_VERSION 1U
#define DAK_GPU_MAX_RESOURCES 128U
#define DAK_GPU_MAX_COMMANDS 256U
#define DAK_GPU_MAX_DESCRIPTOR_COUNT 65536U
#define DAK_GPU_MAX_SHADER_BYTES (16U * 1024U * 1024U)
#define DAK_GPU_MAX_RESOURCE_BYTES (UINT64_C(1) << 40U)
#define DAK_GPU_MAX_TEXTURE_DIMENSION 32768U

#define DAK_GPU_FEATURE_COMPUTE                (UINT64_C(1) << 0U)
#define DAK_GPU_FEATURE_GRAPHICS               (UINT64_C(1) << 1U)
#define DAK_GPU_FEATURE_TENSOR_OPS             (UINT64_C(1) << 2U)
#define DAK_GPU_FEATURE_FP16                   (UINT64_C(1) << 3U)
#define DAK_GPU_FEATURE_INT8                   (UINT64_C(1) << 4U)
#define DAK_GPU_FEATURE_FP8                    (UINT64_C(1) << 5U)
#define DAK_GPU_FEATURE_TEMPORAL_ACCUMULATION  (UINT64_C(1) << 6U)
#define DAK_GPU_FEATURE_MOTION_VECTORS         (UINT64_C(1) << 7U)
#define DAK_GPU_FEATURE_DEPTH_BUFFER           (UINT64_C(1) << 8U)
#define DAK_GPU_FEATURE_SUPER_RESOLUTION       (UINT64_C(1) << 9U)
#define DAK_GPU_FEATURE_FRAME_GENERATION       (UINT64_C(1) << 10U)
#define DAK_GPU_FEATURE_DENOISER               (UINT64_C(1) << 11U)
#define DAK_GPU_FEATURE_HARDWARE_RAY_TRACING   (UINT64_C(1) << 12U)
#define DAK_GPU_FEATURE_BVH_TLAS               (UINT64_C(1) << 13U)
#define DAK_GPU_FEATURE_BVH_BLAS               (UINT64_C(1) << 14U)
#define DAK_GPU_FEATURE_INTERSECTION_SHADER    (UINT64_C(1) << 15U)
#define DAK_GPU_FEATURE_CLOSEST_HIT_SHADER     (UINT64_C(1) << 16U)
#define DAK_GPU_FEATURE_MISS_SHADER            (UINT64_C(1) << 17U)
#define DAK_GPU_FEATURE_SHADER_BINDING_TABLE   (UINT64_C(1) << 18U)
#define DAK_GPU_FEATURE_DXIL                   (UINT64_C(1) << 19U)
#define DAK_GPU_FEATURE_SPIRV                  (UINT64_C(1) << 20U)
#define DAK_GPU_FEATURE_ROOT_SIGNATURES        (UINT64_C(1) << 21U)
#define DAK_GPU_FEATURE_DESCRIPTOR_HEAPS       (UINT64_C(1) << 22U)
#define DAK_GPU_FEATURE_COMMAND_QUEUES         (UINT64_C(1) << 23U)
#define DAK_GPU_FEATURE_FENCES                 (UINT64_C(1) << 24U)
#define DAK_GPU_FEATURE_COMMITTED_RESOURCES    (UINT64_C(1) << 25U)
#define DAK_GPU_FEATURE_PLACED_RESOURCES       (UINT64_C(1) << 26U)
#define DAK_GPU_FEATURE_SWAP_CHAIN             (UINT64_C(1) << 27U)
#define DAK_GPU_FEATURE_VSYNC                  (UINT64_C(1) << 28U)
#define DAK_GPU_FEATURE_VRR                    (UINT64_C(1) << 29U)
#define DAK_GPU_FEATURE_RTV                    (UINT64_C(1) << 30U)
#define DAK_GPU_FEATURE_DSV                    (UINT64_C(1) << 31U)
#define DAK_GPU_FEATURE_SRV                    (UINT64_C(1) << 32U)
#define DAK_GPU_FEATURE_UAV                    (UINT64_C(1) << 33U)
#define DAK_GPU_FEATURE_MESH_SHADER            (UINT64_C(1) << 34U)
#define DAK_GPU_FEATURE_AMPLIFICATION_SHADER   (UINT64_C(1) << 35U)
#define DAK_GPU_FEATURE_VRS                    (UINT64_C(1) << 36U)
#define DAK_GPU_FEATURE_DIRECT_STORAGE         (UINT64_C(1) << 37U)
#define DAK_GPU_FEATURE_MULTITHREADED_RECORDING (UINT64_C(1) << 38U)
#define DAK_GPU_FEATURE_TIMESTAMP_QUERIES      (UINT64_C(1) << 39U)
#define DAK_GPU_FEATURE_GPU_POWER_TELEMETRY    (UINT64_C(1) << 40U)
#define DAK_GPU_FEATURE_TENSOR_RT_AFFINITY     (UINT64_C(1) << 41U)
#define DAK_GPU_FEATURE_HDR                    (UINT64_C(1) << 42U)
#define DAK_GPU_FEATURE_REC2020_PQ             (UINT64_C(1) << 43U)
#define DAK_GPU_FEATURE_TONE_MAPPING           (UINT64_C(1) << 44U)
#define DAK_GPU_FEATURE_POST_PROCESSING        (UINT64_C(1) << 45U)
#define DAK_GPU_FEATURE_GLOBAL_ILLUMINATION    (UINT64_C(1) << 46U)
#define DAK_GPU_FEATURE_RAY_REFLECTIONS        (UINT64_C(1) << 47U)
#define DAK_GPU_FEATURE_RAY_SHADOWS            (UINT64_C(1) << 48U)
#define DAK_GPU_FEATURE_FRUSTUM_CULLING        (UINT64_C(1) << 49U)
#define DAK_GPU_FEATURE_OCCLUSION_CULLING      (UINT64_C(1) << 50U)
#define DAK_GPU_FEATURE_TEXTURE_STREAMING      (UINT64_C(1) << 51U)
#define DAK_GPU_FEATURE_SAMPLER_FEEDBACK       (UINT64_C(1) << 52U)
#define DAK_GPU_FEATURE_BCN_COMPRESSION        (UINT64_C(1) << 53U)
#define DAK_GPU_FEATURE_ASTC_COMPRESSION       (UINT64_C(1) << 54U)
#define DAK_GPU_FEATURE_ASYNC_COMPUTE          (UINT64_C(1) << 55U)
#define DAK_GPU_FEATURE_LOW_LATENCY            (UINT64_C(1) << 56U)
#define DAK_GPU_FEATURE_MULTI_GPU              (UINT64_C(1) << 57U)
#define DAK_GPU_FEATURE_HARDWARE_VIDEO_ENCODE  (UINT64_C(1) << 58U)
#define DAK_GPU_FEATURE_SHADER_REFLECTION      (UINT64_C(1) << 59U)
#define DAK_GPU_FEATURE_PSO_CACHE              (UINT64_C(1) << 60U)
#define DAK_GPU_FEATURE_DEVICE_REMOVED_RECOVERY (UINT64_C(1) << 61U)
#define DAK_GPU_FEATURE_DEBUG_LAYER            (UINT64_C(1) << 62U)
#define DAK_GPU_FEATURE_PIX_TIMING             (UINT64_C(1) << 63U)

typedef enum DakGpuStatus {
    DAK_GPU_OK = 0,
    DAK_GPU_INVALID_ARGUMENT = -1,
    DAK_GPU_ABI_MISMATCH = -2,
    DAK_GPU_CAPABILITY_DENIED = -3,
    DAK_GPU_CAPACITY = -4,
    DAK_GPU_NOT_FOUND = -5,
    DAK_GPU_INVALID_STATE = -6,
    DAK_GPU_DEVICE_LOST = -7,
    DAK_GPU_BACKEND_ERROR = -8,
    DAK_GPU_UNSUPPORTED = -9
} DakGpuStatus;

typedef enum DakGpuBackendKind {
    DAK_GPU_BACKEND_NONE = 0,
    DAK_GPU_BACKEND_DX12 = 1,
    DAK_GPU_BACKEND_VULKAN = 2,
    DAK_GPU_BACKEND_REFERENCE = 3
} DakGpuBackendKind;

typedef enum DakGpuQueueKind {
    DAK_GPU_QUEUE_GRAPHICS = 1,
    DAK_GPU_QUEUE_COMPUTE = 2,
    DAK_GPU_QUEUE_COPY = 3
} DakGpuQueueKind;

typedef enum DakGpuResourceKind {
    DAK_GPU_RESOURCE_BUFFER = 1,
    DAK_GPU_RESOURCE_TEXTURE_2D = 2,
    DAK_GPU_RESOURCE_TEXTURE_3D = 3,
    DAK_GPU_RESOURCE_ACCELERATION_STRUCTURE = 4
} DakGpuResourceKind;

typedef enum DakGpuResourceState {
    DAK_GPU_STATE_UNDEFINED = 0,
    DAK_GPU_STATE_COMMON = 1,
    DAK_GPU_STATE_COPY_SOURCE = 2,
    DAK_GPU_STATE_COPY_DESTINATION = 3,
    DAK_GPU_STATE_SHADER_RESOURCE = 4,
    DAK_GPU_STATE_UNORDERED_ACCESS = 5,
    DAK_GPU_STATE_RENDER_TARGET = 6,
    DAK_GPU_STATE_DEPTH_WRITE = 7,
    DAK_GPU_STATE_PRESENT = 8,
    DAK_GPU_STATE_ACCELERATION_STRUCTURE = 9
} DakGpuResourceState;

typedef enum DakGpuCommandKind {
    DAK_GPU_COMMAND_BARRIER = 1,
    DAK_GPU_COMMAND_DISPATCH = 2,
    DAK_GPU_COMMAND_DRAW = 3,
    DAK_GPU_COMMAND_COPY = 4,
    DAK_GPU_COMMAND_TRACE_RAYS = 5
} DakGpuCommandKind;

typedef enum DakGpuShaderFormat {
    DAK_GPU_SHADER_DXIL = 1,
    DAK_GPU_SHADER_SPIRV = 2
} DakGpuShaderFormat;

typedef enum DakGpuColorSpace {
    DAK_GPU_COLORSPACE_SRGB = 1,
    DAK_GPU_COLORSPACE_REC2020_PQ = 2
} DakGpuColorSpace;

typedef enum DakGpuPresentMode {
    DAK_GPU_PRESENT_FIFO = 1,
    DAK_GPU_PRESENT_MAILBOX = 2,
    DAK_GPU_PRESENT_IMMEDIATE = 3
} DakGpuPresentMode;

typedef struct DakGpuDeviceInfo {
    uint32_t abi_version;
    uint32_t struct_size;
    DakGpuBackendKind backend;
    uint32_t vendor_id;
    uint32_t device_id;
    uint32_t queue_count;
    uint32_t max_texture_dimension;
    uint32_t max_dispatch_groups[3];
    uint64_t dedicated_vram_bytes;
    uint64_t feature_bits;
    bool capabilities_verified;
    char driver_version[64];
} DakGpuDeviceInfo;

typedef struct DakGpuResourceDesc {
    DakGpuResourceKind kind;
    uint32_t format;
    uint32_t width;
    uint32_t height;
    uint32_t depth;
    uint32_t mip_levels;
    uint32_t sample_count;
    uint32_t usage_flags;
    uint64_t byte_size;
} DakGpuResourceDesc;

typedef struct DakGpuResource {
    uint32_t resource_id;
    uint32_t generation;
    uint64_t backend_handle;
    DakGpuResourceDesc description;
    DakGpuResourceState state;
    bool alive;
} DakGpuResource;

typedef struct DakGpuCommand {
    DakGpuCommandKind kind;
    uint32_t resource_id;
    uint32_t secondary_resource_id;
    uint64_t byte_count;
    DakGpuResourceState before_state;
    DakGpuResourceState after_state;
    uint32_t x;
    uint32_t y;
    uint32_t z;
    uint32_t auxiliary;
} DakGpuCommand;

typedef struct DakGpuCommandList {
    uint32_t abi_version;
    uint32_t struct_size;
    DakGpuQueueKind queue;
    uint32_t command_count;
    DakGpuCommand commands[DAK_GPU_MAX_COMMANDS];
} DakGpuCommandList;

typedef struct DakGpuShaderRequest {
    DakGpuShaderFormat format;
    const char *source;
    size_t source_bytes;
    const char *entry_point;
    const char *profile;
} DakGpuShaderRequest;

typedef struct DakGpuShaderBinary {
    DakGpuShaderFormat format;
    size_t byte_count;
    uint8_t *bytes;
    size_t capacity;
    uint64_t reflection_hash;
} DakGpuShaderBinary;

typedef struct DakGpuRayPipelineDesc {
    uint32_t ray_generation_count;
    uint32_t miss_count;
    uint32_t hit_group_count;
    uint32_t intersection_shader_count;
    uint32_t closest_hit_shader_count;
    uint32_t sbt_record_count;
} DakGpuRayPipelineDesc;

typedef struct DakGpuSwapChainDesc {
    uint32_t width;
    uint32_t height;
    uint32_t buffer_count;
    DakGpuPresentMode present_mode;
    DakGpuColorSpace color_space;
    bool request_vsync;
    bool request_vrr;
} DakGpuSwapChainDesc;

typedef struct DakGpuDescriptorHeap {
    uint32_t capacity;
    uint32_t allocated;
    uint32_t descriptor_type;
} DakGpuDescriptorHeap;

typedef struct DakGpuRuntime DakGpuRuntime;

typedef struct DakGpuBackendOps {
    uint32_t abi_version;
    uint32_t struct_size;
    DakGpuStatus (*create_resource)(
        void *user_data, const DakGpuResourceDesc *description,
        uint64_t *backend_handle
    );
    DakGpuStatus (*destroy_resource)(void *user_data, uint64_t backend_handle);
    DakGpuStatus (*submit)(
        void *user_data, const DakGpuCommandList *commands,
        uint64_t *signal_fence_value
    );
    DakGpuStatus (*wait_fence)(void *user_data, uint64_t fence_value);
    DakGpuStatus (*compile_shader)(
        void *user_data, const DakGpuShaderRequest *request,
        DakGpuShaderBinary *binary
    );
    DakGpuStatus (*create_ray_pipeline)(
        void *user_data, const DakGpuRayPipelineDesc *description,
        uint64_t *pipeline_handle
    );
    DakGpuStatus (*present)(
        void *user_data, uint32_t sync_interval, bool allow_tearing
    );
    DakGpuStatus (*recover)(void *user_data);
} DakGpuBackendOps;

struct DakGpuRuntime {
    uint32_t abi_version;
    uint32_t struct_size;
    DakGpuDeviceInfo device;
    DakGpuBackendOps operations;
    void *backend_user_data;
    DakGpuResource resources[DAK_GPU_MAX_RESOURCES];
    uint32_t next_resource_id;
    uint64_t last_submitted_fence;
    bool initialized;
    bool device_lost;
};

DakGpuStatus dak_gpu_runtime_init(
    DakGpuRuntime *runtime, const DakGpuDeviceInfo *device,
    const DakGpuBackendOps *operations, void *backend_user_data
);
bool dak_gpu_device_supports(const DakGpuRuntime *runtime, uint64_t required_features);
DakGpuStatus dak_gpu_resource_create(
    DakGpuRuntime *runtime, const DakGpuResourceDesc *description,
    DakGpuResource *resource
);
DakGpuStatus dak_gpu_resource_destroy(DakGpuRuntime *runtime, uint32_t resource_id);
const DakGpuResource *dak_gpu_resource_find(const DakGpuRuntime *runtime, uint32_t resource_id);

void dak_gpu_command_list_init(DakGpuCommandList *list, DakGpuQueueKind queue);
DakGpuStatus dak_gpu_command_barrier(
    const DakGpuRuntime *runtime, DakGpuCommandList *list, uint32_t resource_id,
    DakGpuResourceState before_state, DakGpuResourceState after_state
);
DakGpuStatus dak_gpu_command_dispatch(
    const DakGpuRuntime *runtime, DakGpuCommandList *list, uint32_t resource_id,
    uint32_t groups_x, uint32_t groups_y, uint32_t groups_z
);
DakGpuStatus dak_gpu_command_copy(
    const DakGpuRuntime *runtime, DakGpuCommandList *list,
    uint32_t source_resource_id, uint32_t destination_resource_id,
    uint64_t byte_count
);
DakGpuStatus dak_gpu_command_draw(
    const DakGpuRuntime *runtime, DakGpuCommandList *list, uint32_t resource_id,
    uint32_t vertex_count, uint32_t instance_count
);
DakGpuStatus dak_gpu_command_trace_rays(
    const DakGpuRuntime *runtime, DakGpuCommandList *list, uint32_t acceleration_structure_id,
    uint32_t width, uint32_t height, uint32_t depth
);
DakGpuStatus dak_gpu_submit(
    DakGpuRuntime *runtime, const DakGpuCommandList *list, uint64_t *signal_fence_value
);
DakGpuStatus dak_gpu_wait_fence(DakGpuRuntime *runtime, uint64_t fence_value);
DakGpuStatus dak_gpu_descriptor_heap_init(
    const DakGpuRuntime *runtime, DakGpuDescriptorHeap *heap,
    uint32_t descriptor_type, uint32_t capacity
);
DakGpuStatus dak_gpu_descriptor_heap_allocate(
    DakGpuDescriptorHeap *heap, uint32_t count, uint32_t *first_index
);
DakGpuStatus dak_gpu_compile_shader(
    DakGpuRuntime *runtime, const DakGpuShaderRequest *request, DakGpuShaderBinary *binary
);
DakGpuStatus dak_gpu_ray_pipeline_create(
    DakGpuRuntime *runtime, const DakGpuRayPipelineDesc *description, uint64_t *pipeline_handle
);
DakGpuStatus dak_gpu_swap_chain_validate(
    const DakGpuRuntime *runtime, const DakGpuSwapChainDesc *description
);
DakGpuStatus dak_gpu_present(DakGpuRuntime *runtime, const DakGpuSwapChainDesc *description);
DakGpuStatus dak_gpu_mark_device_removed(DakGpuRuntime *runtime);
DakGpuStatus dak_gpu_recover_device(DakGpuRuntime *runtime);
const char *dak_gpu_status_name(DakGpuStatus status);

#ifdef __cplusplus
}
#endif

#endif
