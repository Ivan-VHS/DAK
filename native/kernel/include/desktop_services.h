#ifndef DAK_DESKTOP_SERVICES_H
#define DAK_DESKTOP_SERVICES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DESKTOP_SERVICE_ABI_VERSION 1u
#define DAK_DESKTOP_FEATURE_COUNT 130u
#define DAK_DESKTOP_PROVIDER_COUNT 8u
#define DAK_DESKTOP_MAX_PAYLOAD_BYTES 4096u

#define DAK_DESKTOP_PRINCIPAL_SESSION_ACTIVE (1u << 0)
#define DAK_DESKTOP_PRINCIPAL_KERNEL_TASK    (1u << 1)
#define DAK_DESKTOP_PRINCIPAL_IN_INTERRUPT   (1u << 2)
#define DAK_DESKTOP_PRINCIPAL_KNOWN_FLAGS    ((1u << 3) - 1u)

#define DAK_DESKTOP_CAP_SHELL_OBSERVE   (UINT64_C(1) << 0)
#define DAK_DESKTOP_CAP_SHELL_CONTROL   (UINT64_C(1) << 1)
#define DAK_DESKTOP_CAP_WINDOW_OBSERVE  (UINT64_C(1) << 2)
#define DAK_DESKTOP_CAP_WINDOW_CONTROL  (UINT64_C(1) << 3)
#define DAK_DESKTOP_CAP_FS_READ         (UINT64_C(1) << 4)
#define DAK_DESKTOP_CAP_FS_WRITE        (UINT64_C(1) << 5)
#define DAK_DESKTOP_CAP_FS_MANAGE       (UINT64_C(1) << 6)
#define DAK_DESKTOP_CAP_CLIPBOARD_READ  (UINT64_C(1) << 7)
#define DAK_DESKTOP_CAP_CLIPBOARD_WRITE (UINT64_C(1) << 8)
#define DAK_DESKTOP_CAP_SETTINGS_READ   (UINT64_C(1) << 9)
#define DAK_DESKTOP_CAP_SETTINGS_WRITE  (UINT64_C(1) << 10)
#define DAK_DESKTOP_CAP_IDENTITY_MANAGE (UINT64_C(1) << 11)
#define DAK_DESKTOP_CAP_SECURITY_READ   (UINT64_C(1) << 12)
#define DAK_DESKTOP_CAP_SECURITY_MANAGE (UINT64_C(1) << 13)
#define DAK_DESKTOP_CAP_PROCESS_READ    (UINT64_C(1) << 14)
#define DAK_DESKTOP_CAP_PROCESS_CONTROL (UINT64_C(1) << 15)
#define DAK_DESKTOP_CAP_DEVICE_READ     (UINT64_C(1) << 16)
#define DAK_DESKTOP_CAP_DEVICE_CONTROL  (UINT64_C(1) << 17)
#define DAK_DESKTOP_CAP_MEDIA_CONTROL   (UINT64_C(1) << 18)
#define DAK_DESKTOP_CAP_POWER_CONTROL   (UINT64_C(1) << 19)
#define DAK_DESKTOP_CAP_CLOCK_READ      (UINT64_C(1) << 20)
#define DAK_DESKTOP_CAP_KNOWN_MASK      ((UINT64_C(1) << 21) - UINT64_C(1))

typedef enum DakDesktopServiceId {
    DAK_DESKTOP_SERVICE_INVALID = 0,
    DAK_DESKTOP_SERVICE_SHELL = 1,
    DAK_DESKTOP_SERVICE_WINDOW = 2,
    DAK_DESKTOP_SERVICE_FILESYSTEM = 3,
    DAK_DESKTOP_SERVICE_SETTINGS = 4,
    DAK_DESKTOP_SERVICE_SECURITY = 5,
    DAK_DESKTOP_SERVICE_ADMINISTRATION = 6,
    DAK_DESKTOP_SERVICE_DEVICES = 7,
    DAK_DESKTOP_SERVICE_POWER = 8
} DakDesktopServiceId;

typedef enum DakDesktopStatus {
    DAK_DESKTOP_STATUS_OK = 0,
    DAK_DESKTOP_STATUS_INVALID_ARGUMENT = -1,
    DAK_DESKTOP_STATUS_UNSUPPORTED_ABI = -2,
    DAK_DESKTOP_STATUS_UNKNOWN_FEATURE = -3,
    DAK_DESKTOP_STATUS_PROVIDER_UNAVAILABLE = -4,
    DAK_DESKTOP_STATUS_ACCESS_DENIED = -5,
    DAK_DESKTOP_STATUS_PAYLOAD_TOO_LARGE = -6,
    DAK_DESKTOP_STATUS_OUTPUT_TOO_SMALL = -7,
    DAK_DESKTOP_STATUS_INTERRUPT_CONTEXT = -8,
    DAK_DESKTOP_STATUS_DUPLICATE_PROVIDER = -9,
    DAK_DESKTOP_STATUS_PROVIDER_FAILURE = -10,
    DAK_DESKTOP_STATUS_INVALID_PRINCIPAL = -11,
    DAK_DESKTOP_STATUS_REGISTRY_NOT_READY = -12
} DakDesktopStatus;

typedef struct DakDesktopPrincipal {
    uint64_t process_id;
    uint64_t process_generation;
    uint64_t capabilities;
    uint32_t flags;
    uint32_t reserved;
} DakDesktopPrincipal;

typedef int (*DakDesktopProviderDispatch)(
    void *context,
    uint16_t feature_id,
    const DakDesktopPrincipal *principal,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
);

typedef struct DakDesktopProvider {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t service_id;
    uint32_t max_payload_bytes;
    uint64_t supported_capabilities;
    void *context;
    DakDesktopProviderDispatch dispatch;
} DakDesktopProvider;

typedef struct DakDesktopRegistry {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t initialized;
    uint32_t provider_count;
    uint64_t epoch;
    uint32_t provider_present[DAK_DESKTOP_PROVIDER_COUNT];
    DakDesktopProvider providers[DAK_DESKTOP_PROVIDER_COUNT];
} DakDesktopRegistry;

/*
 * Buffers passed to the router must already be kernel-owned and validated.
 * User pointers must be copied through the syscall boundary before dispatch.
 * Registry mutation and dispatch must be serialized by the kernel caller.
 */
typedef struct DakDesktopRequest {
    uint32_t abi_version;
    uint32_t struct_size;
    uint16_t feature_id;
    uint16_t flags;
    uint64_t request_id;
    const void *input;
    size_t input_size;
    void *output;
    size_t output_capacity;
    size_t *output_size;
} DakDesktopRequest;

DakDesktopStatus dak_desktop_registry_init(DakDesktopRegistry *registry);
DakDesktopStatus dak_desktop_provider_register(
    DakDesktopRegistry *registry,
    const DakDesktopProvider *provider
);
DakDesktopStatus dak_desktop_dispatch(
    const DakDesktopRegistry *registry,
    const DakDesktopPrincipal *principal,
    const DakDesktopRequest *request
);

uint32_t dak_desktop_registry_provider_count(const DakDesktopRegistry *registry);
uint32_t dak_desktop_feature_count(void);
DakDesktopServiceId dak_desktop_feature_service(uint16_t feature_id);
uint64_t dak_desktop_feature_capability(uint16_t feature_id);
const char *dak_desktop_status_name(DakDesktopStatus status);

#ifdef __cplusplus
}
#endif

#endif
