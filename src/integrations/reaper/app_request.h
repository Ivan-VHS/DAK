#ifndef DAK_REAPER_APP_REQUEST_H
#define DAK_REAPER_APP_REQUEST_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#  if defined(DAK_REAPER_PROVIDER_BUILD)
#    define DAK_REAPER_PROVIDER_API __declspec(dllexport)
#  else
#    define DAK_REAPER_PROVIDER_API __declspec(dllimport)
#  endif
#else
#  define DAK_REAPER_PROVIDER_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_REAPER_APP_REQUEST_VERSION UINT32_C(1)

enum {
    DAK_REAPER_APP_PERMISSION_READ = UINT32_C(1) << 0,
    DAK_REAPER_APP_PERMISSION_WRITE = UINT32_C(1) << 1,
    DAK_REAPER_APP_PERMISSION_EXECUTE = UINT32_C(1) << 2
};

typedef enum {
    DAK_REAPER_APP_OPERATION_PROCESS_ADMIT = 1,
    DAK_REAPER_APP_OPERATION_MEMORY_MAP_ADMIT = 2
} DakReaperAppOperation;

typedef enum {
    DAK_REAPER_APP_STATUS_VALID = 0,
    DAK_REAPER_APP_STATUS_INVALID_ARGUMENT,
    DAK_REAPER_APP_STATUS_INVALID_SIZE,
    DAK_REAPER_APP_STATUS_INVALID_VERSION,
    DAK_REAPER_APP_STATUS_INVALID_IDENTITY,
    DAK_REAPER_APP_STATUS_MISSING_CAPABILITY,
    DAK_REAPER_APP_STATUS_INVALID_OPERATION,
    DAK_REAPER_APP_STATUS_INVALID_PROCESS_FIELDS,
    DAK_REAPER_APP_STATUS_INVALID_MEMORY_RANGE,
    DAK_REAPER_APP_STATUS_INVALID_ALIGNMENT,
    DAK_REAPER_APP_STATUS_INVALID_PERMISSIONS,
    DAK_REAPER_APP_STATUS_FORBIDDEN_WX,
    DAK_REAPER_APP_STATUS_RESERVED_BITS
} DakReaperAppStatus;

/*
 * Versioned, pointer-free request envelope passed from a Reaper application
 * policy adapter to the DAK native admission boundary. Validation is pure:
 * it does not create processes, map pages, grant capabilities or touch hardware.
 */
typedef struct {
    uint32_t version;
    uint32_t operation;
    uint64_t request_id;
    uint64_t capability_id;
    uint64_t virtual_address;
    uint64_t physical_address;
    uint64_t length;
    uint32_t page_size;
    uint32_t permissions;
    uint32_t flags;
    uint32_t reserved;
} DakReaperAppRequestV1;

typedef struct {
    DakReaperAppStatus status;
    uint32_t reserved;
} DakReaperAppValidation;

int dak_reaper_app_request_validate(
    const DakReaperAppRequestV1 *request,
    size_t supplied_size,
    DakReaperAppValidation *validation
);


DAK_REAPER_PROVIDER_API uint32_t dak_reaper_provider_abi_compatible_v1(uint32_t requested_abi);
DAK_REAPER_PROVIDER_API int32_t dak_reaper_process_admit_v1(uint64_t request_id, uint64_t capability_id);
DAK_REAPER_PROVIDER_API int32_t dak_reaper_memory_map_validate_v1(
    uint64_t request_id,
    uint64_t capability_id,
    uint64_t virtual_address,
    uint64_t physical_address,
    uint64_t length,
    uint32_t page_size,
    uint32_t permissions
);

#ifdef __cplusplus
}
#endif

#endif
