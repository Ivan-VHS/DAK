#ifndef DAK_PLATFORM_FABRIC_H
#define DAK_PLATFORM_FABRIC_H

#include <stddef.h>
#include <stdint.h>

#include "capability_ledger.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PLATFORM_FABRIC_ABI 1u
#define DAK_PLATFORM_FABRIC_MAGIC UINT32_C(0x44465031)
#define DAK_PLATFORM_MAX_TRANSFER_BYTES 65536u
#define DAK_PLATFORM_DEFAULT_TRANSFER_BYTES 16384u
#define DAK_PLATFORM_OPERATION_COUNT 87u

typedef enum dak_platform_status {
    DAK_PLATFORM_OK = 0,
    DAK_PLATFORM_INVALID_ARGUMENT = -1,
    DAK_PLATFORM_ABI_MISMATCH = -2,
    DAK_PLATFORM_UNKNOWN_OPERATION = -3,
    DAK_PLATFORM_CAPABILITY_DENIED = -4,
    DAK_PLATFORM_RESOURCE_MISMATCH = -5,
    DAK_PLATFORM_TRANSFER_LIMIT = -6,
    DAK_PLATFORM_PROVIDER_UNAVAILABLE = -7,
    DAK_PLATFORM_PROVIDER_FAILURE = -8,
    DAK_PLATFORM_PROVIDER_CONTRACT_VIOLATION = -9,
    DAK_PLATFORM_LEDGER_FAILURE = -10,
    DAK_PLATFORM_QUOTA_EXCEEDED = -11,
    DAK_PLATFORM_STALE_SEQUENCE = -12
} dak_platform_status;

typedef enum dak_platform_operation {
    DAK_PLATFORM_CLOCK_MONOTONIC = 1,
    DAK_PLATFORM_RTC_READ,
    DAK_PLATFORM_PROCESS_CREATE,
    DAK_PLATFORM_PROCESS_EXIT,
    DAK_PLATFORM_PROCESS_WAIT,
    DAK_PLATFORM_THREAD_CREATE,
    DAK_PLATFORM_THREAD_JOIN,
    DAK_PLATFORM_THREAD_SET_PRIORITY,
    DAK_PLATFORM_SCHEDULER_YIELD,
    DAK_PLATFORM_TASK_SUBMIT,
    DAK_PLATFORM_TASK_CANCEL,
    DAK_PLATFORM_VM_MAP,
    DAK_PLATFORM_VM_UNMAP,
    DAK_PLATFORM_VM_PROTECT,
    DAK_PLATFORM_FILE_OPEN,
    DAK_PLATFORM_FILE_READ,
    DAK_PLATFORM_FILE_WRITE,
    DAK_PLATFORM_FILE_CLOSE,
    DAK_PLATFORM_FILESYSTEM_MOUNT,
    DAK_PLATFORM_FILESYSTEM_SYNC,
    DAK_PLATFORM_SOCKET_OPEN,
    DAK_PLATFORM_SOCKET_CONNECT,
    DAK_PLATFORM_SOCKET_SEND,
    DAK_PLATFORM_SOCKET_RECEIVE,
    DAK_PLATFORM_SOCKET_CLOSE,
    DAK_PLATFORM_IPC_CREATE,
    DAK_PLATFORM_IPC_SEND,
    DAK_PLATFORM_IPC_RECEIVE,
    DAK_PLATFORM_IPC_CLOSE,
    DAK_PLATFORM_SERVICE_REGISTER,
    DAK_PLATFORM_SERVICE_START,
    DAK_PLATFORM_SERVICE_STOP,
    DAK_PLATFORM_CONFIG_READ,
    DAK_PLATFORM_CONFIG_WRITE,
    DAK_PLATFORM_DEVICE_ENUMERATE,
    DAK_PLATFORM_DEVICE_OPEN,
    DAK_PLATFORM_DRIVER_BIND,
    DAK_PLATFORM_MMIO_READ,
    DAK_PLATFORM_MMIO_WRITE,
    DAK_PLATFORM_DMA_MAP,
    DAK_PLATFORM_DMA_UNMAP,
    DAK_PLATFORM_IRQ_BIND,
    DAK_PLATFORM_IRQ_ACK,
    DAK_PLATFORM_GPU_BUFFER_CREATE,
    DAK_PLATFORM_GPU_BUFFER_DESTROY,
    DAK_PLATFORM_GPU_SUBMIT,
    DAK_PLATFORM_SHADER_COMPILE,
    DAK_PLATFORM_AUDIO_STREAM_OPEN,
    DAK_PLATFORM_AUDIO_SUBMIT,
    DAK_PLATFORM_AUDIO_STREAM_CLOSE,
    DAK_PLATFORM_VIDEO_DECODE,
    DAK_PLATFORM_CRYPTO_HASH,
    DAK_PLATFORM_SIGNATURE_VERIFY,
    DAK_PLATFORM_SECURE_BOOT_VERIFY,
    DAK_PLATFORM_LIBRARY_LOAD,
    DAK_PLATFORM_SYMBOL_RESOLVE,
    DAK_PLATFORM_DEBUG_SYMBOLIZE,
    DAK_PLATFORM_STACK_TRACE,
    DAK_PLATFORM_LOG_APPEND,
    DAK_PLATFORM_TELEMETRY_EMIT,
    DAK_PLATFORM_PROFILE_MARK,
    DAK_PLATFORM_POWER_QUERY,
    DAK_PLATFORM_POWER_REQUEST,
    DAK_PLATFORM_SENSOR_READ,
    DAK_PLATFORM_BIOMETRIC_AUTH,
    DAK_PLATFORM_SMARTCARD_READ,
    DAK_PLATFORM_VM_CREATE,
    DAK_PLATFORM_VM_START,
    DAK_PLATFORM_CONTAINER_NAMESPACE_CREATE,
    DAK_PLATFORM_PACKAGE_INSTALL,
    DAK_PLATFORM_PACKAGE_UPDATE,
    DAK_PLATFORM_BACKUP_CREATE,
    DAK_PLATFORM_BACKUP_RESTORE,
    DAK_PLATFORM_CLIPBOARD_READ,
    DAK_PLATFORM_CLIPBOARD_WRITE,
    DAK_PLATFORM_DRAG_DROP_READ,
    DAK_PLATFORM_NOTIFICATION_POST,
    DAK_PLATFORM_ACCESSIBILITY_QUERY,
    DAK_PLATFORM_DISPLAY_ENUMERATE,
    DAK_PLATFORM_DISPLAY_MODE_SET,
    DAK_PLATFORM_WINDOW_CREATE,
    DAK_PLATFORM_WINDOW_DESTROY,
    DAK_PLATFORM_INPUT_POLL,
    DAK_PLATFORM_TRAY_REGISTER,
    DAK_PLATFORM_FONT_GLYPH,
    DAK_PLATFORM_DPI_QUERY,
    DAK_PLATFORM_UTF8_NORMALIZE
} dak_platform_operation;

typedef struct dak_platform_operation_info {
    dak_platform_operation operation;
    const char *name;
    uint32_t resource_type;
    uint64_t required_rights;
} dak_platform_operation_info;

/* Kernel-internal only: caller and capability must be resolved from trusted task/handle tables, never copied from user memory. */
typedef struct dak_platform_request {
    uint32_t operation;
    uint32_t flags;
    dak_capability_handle capability;
    dak_capability_principal caller;
    uint32_t resource_type;
    uint32_t reserved;
    uint64_t object_id;
    uint64_t object_generation;
    uint64_t range_begin;
    uint64_t range_bytes;
    uint64_t sequence;
    uint64_t now;
    uint64_t arg0;
    uint64_t arg1;
    const void *input;
    uint32_t input_size;
    void *output;
    uint32_t output_capacity;
} dak_platform_request;

typedef struct dak_platform_host_request {
    dak_platform_operation operation;
    uint32_t flags;
    uint64_t object_id;
    uint64_t object_generation;
    uint64_t range_begin;
    uint64_t arg0;
    uint64_t arg1;
    const void *input;
    uint32_t input_size;
    void *output;
    uint32_t output_capacity;
} dak_platform_host_request;

typedef struct dak_platform_host_response {
    int64_t result;
    uint64_t bytes_used;
    uint32_t output_size;
    uint32_t flags;
} dak_platform_host_response;

typedef int32_t (*dak_platform_provider_fn)(
    void *context,
    const dak_platform_host_request *request,
    dak_platform_host_response *response
);

typedef struct dak_platform_response {
    int64_t result;
    uint64_t bytes_committed;
    uint32_t output_size;
    uint32_t flags;
} dak_platform_response;

typedef struct dak_platform_metrics {
    uint64_t calls_total;
    uint64_t calls_denied;
    uint64_t calls_failed;
    uint64_t bytes_committed;
} dak_platform_metrics;

typedef struct dak_platform_fabric {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t magic;
    uint32_t max_transfer_bytes;
    uint32_t initialized;
    uint32_t reserved;
    dak_capability_ledger *ledger;
    dak_platform_provider_fn provider;
    void *provider_context;
    dak_platform_metrics metrics;
} dak_platform_fabric;

/*
 * The provider is trusted kernel/driver code. It must validate operation-specific
 * arguments, treat buffers as borrowed for this call only, and never retain them.
 * Calls into one fabric context are serialized by its owning kernel service.
 */
dak_platform_status dak_platform_fabric_init(
    dak_platform_fabric *fabric,
    dak_capability_ledger *ledger,
    dak_platform_provider_fn provider,
    void *provider_context,
    uint32_t max_transfer_bytes
);

dak_platform_status dak_platform_invoke(
    dak_platform_fabric *fabric,
    const dak_platform_request *request,
    dak_platform_response *response
);

size_t dak_platform_operation_count(void);
const dak_platform_operation_info *dak_platform_operation_at(size_t index);
const dak_platform_operation_info *dak_platform_operation_find(uint32_t operation);
const char *dak_platform_status_name(dak_platform_status status);

#ifdef __cplusplus
}
#endif
#endif
