#ifndef DUCK_GPU_SERVICE_H
#define DUCK_GPU_SERVICE_H

#include "../../core/capability_ledger.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_GPU_SERVICE_VERSION 1u
#define DUCK_GPU_MAX_DEVICES 16u
#define DUCK_GPU_MAX_RESOURCES 256u
#define DUCK_GPU_MAX_FENCES 128u
#define DUCK_GPU_MAX_COMMAND_BYTES 65536u
#define DUCK_GPU_MAX_SUBMIT_RESOURCES 64u
#define DUCK_GPU_MAX_RESOURCE_BYTES UINT64_C(1073741824)

typedef struct {
    uint32_t slot;
    uint32_t reserved;
    uint64_t generation;
} duck_gpu_device_handle;

typedef struct {
    uint32_t slot;
    uint32_t reserved;
    uint64_t generation;
} duck_gpu_resource_handle;

typedef struct {
    uint32_t slot;
    uint32_t reserved;
    uint64_t generation;
} duck_gpu_fence_handle;

typedef enum {
    DUCK_GPU_PROVIDER_VULKAN = 1u,
    DUCK_GPU_PROVIDER_CUDA = 2u,
    DUCK_GPU_PROVIDER_D3D12 = 3u,
    DUCK_GPU_PROVIDER_D3D12_WARP = 4u,
    DUCK_GPU_PROVIDER_VULKAN_CPU = 5u,
    DUCK_GPU_PROVIDER_CPU_SIMD = 6u,
    DUCK_GPU_PROVIDER_HIP = 7u
} duck_gpu_provider;

typedef enum {
    DUCK_GPU_DEVICE_DISCRETE = 1u,
    DUCK_GPU_DEVICE_INTEGRATED = 2u,
    DUCK_GPU_DEVICE_VIRTUAL = 3u,
    DUCK_GPU_DEVICE_CPU_SOFTWARE = 4u
} duck_gpu_device_type;

enum {
    DUCK_GPU_FEATURE_GRAPHICS = 1u << 0,
    DUCK_GPU_FEATURE_COMPUTE = 1u << 1,
    DUCK_GPU_FEATURE_PRESENT = 1u << 2,
    DUCK_GPU_FEATURE_STORAGE = 1u << 3,
    DUCK_GPU_FEATURE_COPY = 1u << 4
};

enum {
    DUCK_GPU_USAGE_VERTEX = 1u << 0,
    DUCK_GPU_USAGE_INDEX = 1u << 1,
    DUCK_GPU_USAGE_STORAGE = 1u << 2,
    DUCK_GPU_USAGE_UNIFORM = 1u << 3,
    DUCK_GPU_USAGE_TRANSFER_SOURCE = 1u << 4,
    DUCK_GPU_USAGE_TRANSFER_DESTINATION = 1u << 5
};

typedef enum {
    DUCK_GPU_OK = 0,
    DUCK_GPU_INVALID_ARGUMENT = -1,
    DUCK_GPU_NOT_INITIALIZED = -2,
    DUCK_GPU_ACCESS_DENIED = -3,
    DUCK_GPU_STALE_DEVICE = -4,
    DUCK_GPU_STALE_RESOURCE = -5,
    DUCK_GPU_DEVICE_UNAVAILABLE = -6,
    DUCK_GPU_CAPACITY = -7,
    DUCK_GPU_BUDGET = -8,
    DUCK_GPU_HOST_FAILURE = -9,
    DUCK_GPU_SEQUENCE = -10,
    DUCK_GPU_UNSUPPORTED = -11,
    DUCK_GPU_STATE = -12
} duck_gpu_status;

typedef struct {
    uint64_t stable_id;
    uint64_t generation;
    uint32_t provider;
    uint32_t device_type;
    uint32_t feature_bits;
    uint32_t hardware_accelerated;
    uint64_t device_memory_bytes;
    char name[128];
} duck_gpu_device_info;

typedef struct {
    /* These callbacks must validate the caller's address space before copying. */
    duck_gpu_status (*copy_from_user)(
        void *context,
        dak_capability_principal caller,
        void *kernel_destination,
        const void *user_source,
        size_t bytes
    );
    duck_gpu_status (*copy_to_user)(
        void *context,
        dak_capability_principal caller,
        void *user_destination,
        const void *kernel_source,
        size_t bytes
    );
    duck_gpu_status (*create_buffer)(
        void *context,
        const duck_gpu_device_info *device,
        uint64_t size_bytes,
        uint32_t usage,
        uint64_t *native_resource
    );
    duck_gpu_status (*destroy_buffer)(
        void *context,
        const duck_gpu_device_info *device,
        uint64_t native_resource
    );
    duck_gpu_status (*submit_commands)(
        void *context,
        const duck_gpu_device_info *device,
        const uint64_t *native_resources,
        size_t resource_count,
        const void *commands,
        size_t command_bytes,
        uint64_t sequence,
        uint64_t *fence_id
    );
    duck_gpu_status (*wait_fence)(
        void *context,
        const duck_gpu_device_info *device,
        uint64_t fence_id,
        uint64_t timeout_ns
    );
    void *context;
} duck_gpu_host_ops;

typedef struct {
    uint32_t active;
    uint32_t state;
    uint64_t generation;
    duck_gpu_device_info info;
} duck_gpu_device_slot;

typedef struct {
    uint32_t active;
    uint32_t state;
    uint32_t usage;
    uint32_t reserved;
    uint64_t generation;
    dak_capability_principal owner;
    uint32_t device_slot;
    uint32_t device_reserved;
    uint64_t device_generation;
    uint64_t native_resource;
    uint64_t size_bytes;
} duck_gpu_resource_slot;

typedef struct {
    uint32_t active;
    uint32_t device_slot;
    uint64_t generation;
    dak_capability_principal owner;
    uint64_t device_generation;
    uint64_t native_fence;
} duck_gpu_fence_slot;

/*
 * Internal OS-service state. All entry points are serialized by the GPU
 * service worker; the host adapter must not re-enter this service.
 */
typedef struct {
    uint32_t version;
    uint32_t initialized;
    dak_capability_principal authority;
    dak_capability_ledger *capabilities;
    duck_gpu_host_ops host;
    duck_gpu_device_slot devices[DUCK_GPU_MAX_DEVICES];
    duck_gpu_resource_slot resources[DUCK_GPU_MAX_RESOURCES];
    duck_gpu_fence_slot fences[DUCK_GPU_MAX_FENCES];
    duck_gpu_resource_handle resource_scratch[DUCK_GPU_MAX_SUBMIT_RESOURCES];
    uint8_t command_scratch[DUCK_GPU_MAX_COMMAND_BYTES];
} duck_gpu_service;

duck_gpu_status duck_gpu_service_init(
    duck_gpu_service *service,
    dak_capability_ledger *capabilities,
    dak_capability_principal kernel_authority,
    const duck_gpu_host_ops *host
);

/* Only the kernel authority may publish or retire a discovered provider. */
duck_gpu_status duck_gpu_service_publish_device(
    duck_gpu_service *service,
    dak_capability_principal caller,
    const duck_gpu_device_info *info,
    duck_gpu_device_handle *out_handle
);
duck_gpu_status duck_gpu_service_retire_device(
    duck_gpu_service *service,
    dak_capability_principal caller,
    duck_gpu_device_handle handle
);

/* Process-owned resource lifecycle and bounded command dispatch. */
duck_gpu_status duck_gpu_service_create_buffer(
    duck_gpu_service *service,
    dak_capability_principal caller,
    dak_capability_handle capability,
    duck_gpu_device_handle device,
    uint64_t sequence,
    uint64_t now,
    uint64_t size_bytes,
    uint32_t usage,
    duck_gpu_resource_handle *out_resource
);
duck_gpu_status duck_gpu_service_destroy_buffer(
    duck_gpu_service *service,
    dak_capability_principal caller,
    dak_capability_handle capability,
    duck_gpu_resource_handle resource,
    uint64_t sequence,
    uint64_t now
);
duck_gpu_status duck_gpu_service_submit(
    duck_gpu_service *service,
    dak_capability_principal caller,
    dak_capability_handle capability,
    duck_gpu_device_handle device,
    const duck_gpu_resource_handle *resources,
    size_t resource_count,
    const void *commands,
    size_t command_bytes,
    uint64_t sequence,
    uint64_t now,
    duck_gpu_fence_handle *out_fence
);
duck_gpu_status duck_gpu_service_wait_fence(
    duck_gpu_service *service,
    dak_capability_principal caller,
    dak_capability_handle capability,
    duck_gpu_device_handle device,
    duck_gpu_fence_handle fence,
    uint64_t sequence,
    uint64_t now,
    uint64_t timeout_ns
);

const char *duck_gpu_status_name(duck_gpu_status status);

#ifdef __cplusplus
}
#endif

#endif
