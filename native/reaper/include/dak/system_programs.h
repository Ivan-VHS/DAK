#ifndef DAK_SYSTEM_PROGRAMS_H
#define DAK_SYSTEM_PROGRAMS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_SYSTEM_PROGRAM_CATALOG_COUNT UINT32_C(4563)
#define DAK_SYSTEM_PROGRAM_ABI_MAJOR UINT32_C(1)
#define DAK_SYSTEM_PROGRAM_MAX_ARGUMENT_BYTES UINT32_C(65536)
#define DAK_SYSTEM_PROGRAM_MAX_REQUEST_ID UINT32_C(4294967295)
#define DAK_SYSTEM_PROGRAM_MAX_SEQUENCE UINT32_C(4294967295)
typedef struct dak_system_program_request_v1 {
    uint32_t abi_major;
    uint32_t program_ordinal;
    uint32_t request_id;
    uint32_t sequence;
    uint32_t argument_bytes;
    uint32_t reserved;
} dak_system_program_request_v1;
typedef enum dak_system_program_status {
    DAK_SYSTEM_PROGRAM_OK = 0,
    DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT,
    DAK_SYSTEM_PROGRAM_UNSUPPORTED_ABI,
    DAK_SYSTEM_PROGRAM_UNKNOWN_PROGRAM,
    DAK_SYSTEM_PROGRAM_INVALID_REQUEST_ID,
    DAK_SYSTEM_PROGRAM_INVALID_SEQUENCE,
    DAK_SYSTEM_PROGRAM_ARGUMENT_BUDGET_EXCEEDED,
    DAK_SYSTEM_PROGRAM_INVALID_RESERVED
} dak_system_program_status;
dak_system_program_status dak_system_program_request_validate(const dak_system_program_request_v1 *request);
const char *dak_system_program_status_name(dak_system_program_status status);
#ifdef __cplusplus
}
#endif
#endif
