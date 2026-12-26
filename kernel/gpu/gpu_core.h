#ifndef DAK_GPU_CORE_H
#define DAK_GPU_CORE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_GPU_MAX_BUFFERS 64u
#define DAK_GPU_MAX_COMMANDS 128u
#define DAK_GPU_DEVICE_STATE_INACTIVE 0u
#define DAK_GPU_DEVICE_STATE_READY 1u
#define DAK_GPU_DEVICE_STATE_SHUTTING_DOWN 2u
#define DAK_GPU_BUFFER_READ  (1u << 0u)
#define DAK_GPU_BUFFER_WRITE (1u << 1u)
#define DAK_GPU_BUFFER_VERTEX (1u << 2u)
#define DAK_GPU_BUFFER_INDEX (1u << 3u)
#define DAK_GPU_BUFFER_UNIFORM (1u << 4u)
#define DAK_GPU_BUFFER_STORAGE (1u << 5u)
#define DAK_GPU_BUFFER_COPY_SOURCE (1u << 6u)
#define DAK_GPU_BUFFER_COPY_DESTINATION (1u << 7u)
typedef enum dak_gpu_status {
    DAK_GPU_OK = 0, DAK_GPU_INVALID_ARGUMENT,
    DAK_GPU_NOT_INITIALIZED, DAK_GPU_LIMIT,
    DAK_GPU_STALE_HANDLE, DAK_GPU_BUSY, DAK_GPU_ACCESS_DENIED,
    DAK_GPU_OUT_OF_RANGE, DAK_GPU_BACKEND_FAILURE,
    DAK_GPU_SEQUENCE_ERROR
} dak_gpu_status;
typedef enum dak_gpu_opcode {
    DAK_GPU_OP_CLEAR = 1, DAK_GPU_OP_COPY = 2,
    DAK_GPU_OP_BARRIER = 3
} dak_gpu_opcode;
typedef struct dak_gpu_buffer_handle {
    uint32_t slot;
    uint32_t generation;
} dak_gpu_buffer_handle;
typedef struct dak_gpu_buffer {
    dak_gpu_buffer_handle handle;
    uint64_t size_bytes;
    uint64_t backend_token;
    uint64_t last_use_sequence;
    uint32_t usage;
    uint32_t active;
} dak_gpu_buffer;
typedef struct dak_gpu_command {
    uint32_t opcode;
    uint32_t destination_slot;
    uint32_t destination_generation;
    uint32_t source_slot;
    uint32_t source_generation;
    uint64_t destination_offset;
    uint64_t source_offset;
    uint64_t length;
    uint32_t value;
    uint32_t reserved;
} dak_gpu_command;
typedef struct dak_gpu_backend {
    void *context;
    uint64_t max_buffer_bytes;
    int (*allocate)(void *context, uint64_t size_bytes,
                    uint32_t usage, uint64_t *backend_token);
    int (*release)(void *context, uint64_t backend_token);
    int (*submit)(void *context, const dak_gpu_buffer *buffers,
                  size_t buffer_count, const dak_gpu_command *commands,
                  size_t command_count, uint64_t sequence);
    int (*completed)(void *context, uint64_t sequence);
} dak_gpu_backend;
typedef struct dak_gpu_device {
    dak_gpu_buffer *buffers;
    size_t buffer_capacity;
    uint32_t next_generation;
    uint64_t last_submitted_sequence;
    /* DAK_GPU_DEVICE_STATE_*; field retained to preserve struct layout. */
    uint32_t initialized;
    dak_gpu_backend backend;
} dak_gpu_device;
/* Backend callbacks must belong to a trusted, statically linked driver.
 * This layer validates resources/commands; it does not perform MMIO or DMA. */
dak_gpu_status dak_gpu_device_init(
    dak_gpu_device *device, dak_gpu_buffer *storage, size_t capacity,
    const dak_gpu_backend *backend);
/* Blocks new resource operations, verifies all in-flight work, and releases buffers.
 * Fence polling remains available while shutdown is pending. A BUSY/error result
 * before release leaves resources intact; a release failure may clear earlier slots,
 * and retrying shutdown releases only remaining slots. */
dak_gpu_status dak_gpu_device_shutdown(dak_gpu_device *device);
dak_gpu_status dak_gpu_buffer_create(
    dak_gpu_device *device, uint64_t size_bytes, uint32_t usage,
    dak_gpu_buffer_handle *handle);
dak_gpu_status dak_gpu_buffer_destroy(
    dak_gpu_device *device, dak_gpu_buffer_handle handle);
dak_gpu_status dak_gpu_submit(
    dak_gpu_device *device, const dak_gpu_command *commands,
    size_t command_count, uint64_t *sequence);
dak_gpu_status dak_gpu_fence_complete(
    dak_gpu_device *device, uint64_t sequence, int *complete);
const char *dak_gpu_status_name(dak_gpu_status status);
#ifdef __cplusplus
}
#endif
#endif
