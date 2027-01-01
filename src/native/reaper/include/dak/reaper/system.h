#ifndef DAK_SYSTEM_H
#define DAK_SYSTEM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_ABI_VERSION 1U
#define DAK_SYSTEM_MAX_IO_BYTES (1024U * 1024U)

#define DAK_SYSTEM_CAP_PROCESS_INSPECT (UINT64_C(1) << 0)
#define DAK_SYSTEM_CAP_PROCESS_CONTROL (UINT64_C(1) << 1)
#define DAK_SYSTEM_CAP_THREAD_CONTROL (UINT64_C(1) << 2)
#define DAK_SYSTEM_CAP_SYNC (UINT64_C(1) << 3)
#define DAK_SYSTEM_CAP_FS_HANDLE (UINT64_C(1) << 4)
#define DAK_SYSTEM_CAP_FS_READ (UINT64_C(1) << 5)
#define DAK_SYSTEM_CAP_FS_WRITE (UINT64_C(1) << 6)
#define DAK_SYSTEM_CAP_CLOCK (UINT64_C(1) << 7)
#define DAK_SYSTEM_CAP_NETWORK (UINT64_C(1) << 8)
#define DAK_SYSTEM_CAP_CRYPTO (UINT64_C(1) << 9)
#define DAK_SYSTEM_CAP_DESKTOP_DISPLAY_READ (UINT64_C(1) << 10)
#define DAK_SYSTEM_CAP_DESKTOP_WINDOW_CREATE (UINT64_C(1) << 11)
#define DAK_SYSTEM_CAP_DESKTOP_WINDOW_CONTROL (UINT64_C(1) << 12)
#define DAK_SYSTEM_CAP_DESKTOP_SURFACE_PRESENT (UINT64_C(1) << 13)
#define DAK_SYSTEM_CAP_DESKTOP_INPUT_READ (UINT64_C(1) << 14)
#define DAK_SYSTEM_CAP_DESKTOP_SESSION_CONTROL (UINT64_C(1) << 15)
#define DAK_SYSTEM_CAP_DESKTOP_NOTIFICATION_POST (UINT64_C(1) << 16)
#define DAK_SYSTEM_CAP_GPU_INFO (UINT64_C(1) << 17)
#define DAK_SYSTEM_CAP_GPU_RESOURCE (UINT64_C(1) << 18)
#define DAK_SYSTEM_CAP_GPU_SUBMIT (UINT64_C(1) << 19)
#define DAK_SYSTEM_CAP_AUDIO_DEVICE (UINT64_C(1) << 20)
#define DAK_SYSTEM_CAP_CONSOLE_WRITE (UINT64_C(1) << 21)
/* Added for security-runtime v1; these are separate grants, not implied by process/fs access. */
#define DAK_SYSTEM_CAP_PROCESS_ISOLATE (UINT64_C(1) << 22)
#define DAK_SYSTEM_CAP_FS_WATCH (UINT64_C(1) << 23)
#define DAK_SYSTEM_CAP_KNOWN_MASK ((UINT64_C(1) << 24) - UINT64_C(1))

typedef enum {
    DAK_SYSTEM_DOMAIN_INVALID = 0,
    DAK_SYSTEM_DOMAIN_PROCESS,
    DAK_SYSTEM_DOMAIN_THREAD,
    DAK_SYSTEM_DOMAIN_SYNC,
    DAK_SYSTEM_DOMAIN_FILESYSTEM,
    DAK_SYSTEM_DOMAIN_CLOCK,
    DAK_SYSTEM_DOMAIN_NETWORK,
    DAK_SYSTEM_DOMAIN_CRYPTO,
    DAK_SYSTEM_DOMAIN_DESKTOP,
    DAK_SYSTEM_DOMAIN_GPU,
    DAK_SYSTEM_DOMAIN_AUDIO,
    DAK_SYSTEM_DOMAIN_CONSOLE
} DakSystemDomain;

typedef enum {
    DAK_SYSTEM_OP_INVALID = 0,
    DAK_SYSTEM_PROCESS_SPAWN = 0x1001,
    DAK_SYSTEM_PROCESS_WAIT = 0x1002,
    DAK_SYSTEM_PROCESS_SIGNAL = 0x1003,
    DAK_SYSTEM_PROCESS_EXIT = 0x1004,
    DAK_SYSTEM_PROCESS_CURRENT_ID = 0x1005,
    DAK_SYSTEM_PROCESS_PARENT_ID = 0x1006,
    DAK_SYSTEM_PROCESS_SPAWN_ISOLATED = 0x1007,
    DAK_SYSTEM_PROCESS_ENVIRONMENT_NAMES = 0x1008,
    DAK_SYSTEM_THREAD_SPAWN = 0x2001,
    DAK_SYSTEM_THREAD_JOIN = 0x2002,
    DAK_SYSTEM_THREAD_DETACH = 0x2003,
    DAK_SYSTEM_THREAD_YIELD = 0x2004,
    DAK_SYSTEM_THREAD_SLEEP = 0x2005,
    DAK_SYSTEM_THREAD_SET_PRIORITY = 0x2006,
    DAK_SYSTEM_SYNC_MUTEX_CREATE = 0x3001,
    DAK_SYSTEM_SYNC_MUTEX_LOCK = 0x3002,
    DAK_SYSTEM_SYNC_MUTEX_UNLOCK = 0x3003,
    DAK_SYSTEM_SYNC_SEMAPHORE_POST = 0x3004,
    DAK_SYSTEM_SYNC_SEMAPHORE_WAIT = 0x3005,
    DAK_SYSTEM_SYNC_EVENT_SIGNAL = 0x3006,
    DAK_SYSTEM_FS_OPEN = 0x4001,
    DAK_SYSTEM_FS_READ = 0x4002,
    DAK_SYSTEM_FS_WRITE = 0x4003,
    DAK_SYSTEM_FS_SEEK = 0x4004,
    DAK_SYSTEM_FS_STAT = 0x4005,
    DAK_SYSTEM_FS_CLOSE = 0x4006,
    DAK_SYSTEM_FS_SYNC = 0x4007,
    DAK_SYSTEM_FS_SYNC_DIRECTORY = 0x4008,
    DAK_SYSTEM_FS_ATOMIC_REPLACE = 0x4009,
    DAK_SYSTEM_FS_WATCH_DIRECTORY = 0x400A,
    DAK_SYSTEM_FS_INOTIFY_EXEC = 0x400B,
    DAK_SYSTEM_CLOCK_MONOTONIC_NS = 0x5001,
    DAK_SYSTEM_CLOCK_REALTIME_NS = 0x5002,
    DAK_SYSTEM_TIMER_CREATE = 0x5003,
    DAK_SYSTEM_TIMER_WAIT = 0x5004,
    DAK_SYSTEM_SLEEP_UNTIL = 0x5005,
    DAK_SYSTEM_DEADLINE_AFTER = 0x5006,
    DAK_SYSTEM_NET_SOCKET_OPEN = 0x6001,
    DAK_SYSTEM_NET_CONNECT = 0x6002,
    DAK_SYSTEM_NET_SEND = 0x6003,
    DAK_SYSTEM_NET_RECEIVE = 0x6004,
    DAK_SYSTEM_NET_SHUTDOWN = 0x6005,
    DAK_SYSTEM_NET_RESOLVE = 0x6006,
    DAK_SYSTEM_CRYPTO_RANDOM_FILL = 0x7001,
    DAK_SYSTEM_CRYPTO_SHA256 = 0x7002,
    DAK_SYSTEM_CRYPTO_HMAC_SHA256 = 0x7003,
    DAK_SYSTEM_CRYPTO_CONSTANT_TIME_EQUAL = 0x7004,
    DAK_SYSTEM_CRYPTO_ZEROIZE = 0x7005,
    DAK_SYSTEM_CRYPTO_KEY_IMPORT = 0x7006,
    DAK_SYSTEM_DESKTOP_OUTPUT_ENUMERATE = 0x8001,
    DAK_SYSTEM_DESKTOP_SURFACE_CREATE = 0x8002,
    DAK_SYSTEM_DESKTOP_SURFACE_COMMIT = 0x8003,
    DAK_SYSTEM_DESKTOP_WINDOW_CREATE = 0x8004,
    DAK_SYSTEM_DESKTOP_WINDOW_CONFIGURE = 0x8005,
    DAK_SYSTEM_DESKTOP_WINDOW_DESTROY = 0x8006,
    DAK_SYSTEM_DESKTOP_WINDOW_FOCUS = 0x8007,
    DAK_SYSTEM_DESKTOP_INPUT_READ = 0x8008,
    DAK_SYSTEM_DESKTOP_SESSION_SWITCH = 0x8009,
    DAK_SYSTEM_DESKTOP_NOTIFICATION_POST = 0x800A,
    DAK_SYSTEM_GPU_DEVICE_ENUMERATE = 0x9001,
    DAK_SYSTEM_GPU_RESOURCE_CREATE = 0x9002,
    DAK_SYSTEM_GPU_RESOURCE_DESTROY = 0x9003,
    DAK_SYSTEM_GPU_COMMAND_SUBMIT = 0x9004,
    DAK_SYSTEM_GPU_FENCE_WAIT = 0x9005,
    DAK_SYSTEM_AUDIO_DEVICE_ENUMERATE = 0xA001,
    DAK_SYSTEM_AUDIO_STREAM_OPEN = 0xA002,
    DAK_SYSTEM_AUDIO_STREAM_START = 0xA003,
    DAK_SYSTEM_AUDIO_STREAM_PAUSE = 0xA004,
    DAK_SYSTEM_AUDIO_STREAM_SUBMIT = 0xA005,
    DAK_SYSTEM_AUDIO_STREAM_DRAIN = 0xA006,
    DAK_SYSTEM_AUDIO_STREAM_CLOSE = 0xA007,
    DAK_SYSTEM_CONSOLE_WRITE = 0xB001
} DakSystemOperation;

typedef enum {
    DAK_SYSTEM_OK = 0,
    DAK_SYSTEM_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_UNSUPPORTED_ABI = -2,
    DAK_SYSTEM_UNKNOWN_OPERATION = -3,
    DAK_SYSTEM_ACCESS_DENIED = -4,
    DAK_SYSTEM_IO_LIMIT = -5,
    DAK_SYSTEM_HOST_FAILURE = -6,
    DAK_SYSTEM_HOST_CONTRACT_VIOLATION = -7,
    DAK_SYSTEM_DOMAIN_MISMATCH = -8,
    DAK_SYSTEM_ADAPTER_UNAVAILABLE = -9
} DakSystemStatus;

typedef struct {
    DakSystemOperation operation;
    DakSystemDomain domain;
    const char *name;
    uint64_t required_capabilities;
    const char *effect;
} DakSystemOperationInfo;

/*
 * The host is trusted platform code: DAK, an OS adapter, a simulator or a
 * reviewed system library. Reaper validates the ABI, operation, capability
 * grant and bounded buffers before entering the adapter. The adapter must
 * validate operation-specific payloads and must not retain input/output
 * pointers after dispatch returns.
 */
typedef int (*DakSystemDispatch)(
    void *context,
    DakSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
);

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t granted_capabilities;
    void *context;
    DakSystemDispatch dispatch;
} DakSystemHost;

typedef struct {
    DakSystemStatus status;
    DakSystemOperation operation;
    char message[160];
} DakSystemError;

size_t dak_system_operation_count(void);
const DakSystemOperationInfo *dak_system_operation_at(size_t index);
const DakSystemOperationInfo *dak_system_operation_find(
    DakSystemOperation operation
);

DakSystemStatus dak_system_host_validate(
    const DakSystemHost *host,
    DakSystemError *error
);

DakSystemStatus dak_system_invoke(
    const DakSystemHost *host,
    DakSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size,
    DakSystemError *error
);

const char *dak_system_status_name(DakSystemStatus status);

#ifdef __cplusplus
}
#endif

#endif
