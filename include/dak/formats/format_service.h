#ifndef DAK_FORMAT_SERVICE_H
#define DAK_FORMAT_SERVICE_H

/*
 * DAK host-side format service broker.
 *
 * This is an application/service integration layer, not a kernel syscall
 * implementation. It forwards bounded work to the pinned Reaper ABI and
 * makes every format operation require an explicit host-issued capability.
 */

#include <stddef.h>
#include <stdint.h>
#include "reaper/format_fabric.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_FORMAT_SERVICE_ABI_VERSION 1U
#define DAK_FORMAT_CAP_JSON_VALIDATE       (UINT64_C(1) << 0)
#define DAK_FORMAT_CAP_HTML_SANITIZE       (UINT64_C(1) << 1)
#define DAK_FORMAT_CAP_SQL_PLAN            (UINT64_C(1) << 2)
#define DAK_FORMAT_CAP_MALBOLGE_INSPECT    (UINT64_C(1) << 3)
#define DAK_FORMAT_CAP_MALBOLGE_EXECUTE    (UINT64_C(1) << 4)
#define DAK_FORMAT_CAP_ALL (DAK_FORMAT_CAP_JSON_VALIDATE | \
    DAK_FORMAT_CAP_HTML_SANITIZE | DAK_FORMAT_CAP_SQL_PLAN | \
    DAK_FORMAT_CAP_MALBOLGE_INSPECT | DAK_FORMAT_CAP_MALBOLGE_EXECUTE)

#define DAK_FORMAT_SERVICE_MAX_SOURCE_BYTES (4U * 1024U * 1024U)
#define DAK_FORMAT_SERVICE_MAX_OUTPUT_BYTES (16U * 1024U * 1024U)
#define DAK_FORMAT_SERVICE_MAX_VM_STEPS UINT64_C(100000000)

typedef enum {
    DAK_FORMAT_SERVICE_OK = 0,
    DAK_FORMAT_SERVICE_INVALID_ARGUMENT = -1,
    DAK_FORMAT_SERVICE_CAPABILITY_DENIED = -2,
    DAK_FORMAT_SERVICE_ENGINE_REJECTED = -3
} DakFormatServiceStatus;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t granted_capabilities;
    size_t max_source_bytes;
    size_t max_json_tokens;
    size_t max_nesting;
    size_t max_output_bytes;
    uint64_t max_malbolge_steps;
} DakFormatServiceConfig;

/*
 * Service object is host-owned. Applications receive a const instance from
 * their trusted DAK service adapter; they must not construct grants from
 * application-controlled input.
 */
typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t granted_capabilities;
    size_t max_source_bytes;
    size_t max_json_tokens;
    size_t max_nesting;
    size_t max_output_bytes;
    uint64_t max_malbolge_steps;
} DakFormatBroker;

typedef struct {
    DakFormatServiceStatus status;
    ReaperFormatError engine_error;
    char message[128];
} DakFormatServiceError;

/* Called by the trusted host/service manager, not by untrusted app input. */
DakFormatServiceStatus dak_format_broker_init(
    DakFormatBroker *broker,
    const DakFormatServiceConfig *config,
    DakFormatServiceError *error
);

DakFormatServiceStatus dak_format_json_validate(
    const DakFormatBroker *broker,
    const uint8_t *source, size_t source_size,
    ReaperFormatReport *report,
    DakFormatServiceError *error
);

DakFormatServiceStatus dak_format_html_sanitize_fragment(
    const DakFormatBroker *broker,
    const uint8_t *source, size_t source_size,
    char *output, size_t output_capacity, size_t *required_capacity,
    ReaperFormatReport *report,
    DakFormatServiceError *error
);

DakFormatServiceStatus dak_format_sql_plan_select(
    const DakFormatBroker *broker,
    const uint8_t *query, size_t query_size,
    ReaperSqlSelectPlan *plan,
    DakFormatServiceError *error
);

DakFormatServiceStatus dak_format_malbolge_load(
    const DakFormatBroker *broker,
    ReaperMalbolgeVm *vm,
    const uint8_t *source, size_t source_size,
    DakFormatServiceError *error
);

DakFormatServiceStatus dak_format_malbolge_run(
    const DakFormatBroker *broker,
    ReaperMalbolgeVm *vm,
    const ReaperMalbolgeIo *io,
    size_t *output_bytes,
    DakFormatServiceError *error
);

const char *dak_format_service_status_name(DakFormatServiceStatus status);

#ifdef __cplusplus
}
#endif

#endif
