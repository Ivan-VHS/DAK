#ifndef DAK_POLYGLOT_INTAKE_H
#define DAK_POLYGLOT_INTAKE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_POLYGLOT_ABI_VERSION 1u
#define DAK_POLYGLOT_MAX_SOURCE_BYTES (1024u * 1024u)
#define DAK_POLYGLOT_MAX_NESTING 64u
#define DAK_POLYGLOT_MAX_TOKENS 65536u
#define DAK_POLYGLOT_MESSAGE_BYTES 160u

typedef enum dak_polyglot_format {
    DAK_POLYGLOT_FORMAT_AUTO = 0,
    DAK_POLYGLOT_FORMAT_HTML = 1,
    DAK_POLYGLOT_FORMAT_SQL = 2,
    DAK_POLYGLOT_FORMAT_JSON = 3,
    DAK_POLYGLOT_FORMAT_MALBOLGE = 4
} dak_polyglot_format;

typedef enum dak_polyglot_mode {
    DAK_POLYGLOT_MODE_INSPECT = 0,
    DAK_POLYGLOT_MODE_PLAN_IR = 1,
    DAK_POLYGLOT_MODE_EXECUTE = 2
} dak_polyglot_mode;

typedef enum dak_polyglot_status {
    DAK_POLYGLOT_OK = 0,
    DAK_POLYGLOT_INVALID_ARGUMENT = 1,
    DAK_POLYGLOT_LIMIT_EXCEEDED = 2,
    DAK_POLYGLOT_INVALID_SOURCE = 3,
    DAK_POLYGLOT_UNSUPPORTED_FORMAT = 4,
    DAK_POLYGLOT_POLICY_DENIED = 5
} dak_polyglot_status;

/* IR_CANDIDATE means intake passed; no VHS-IR v2 module is emitted or verified. */
typedef enum dak_polyglot_stage {
    DAK_POLYGLOT_STAGE_INSPECTED = 0,
    DAK_POLYGLOT_STAGE_IR_CANDIDATE = 1,
    DAK_POLYGLOT_STAGE_EXECUTION_DENIED = 2
} dak_polyglot_stage;

typedef enum dak_polyglot_ir_kind {
    DAK_POLYGLOT_IR_NONE = 0,
    DAK_POLYGLOT_IR_HTML_DOCUMENT = 1,
    DAK_POLYGLOT_IR_SQL_READ_QUERY = 2,
    DAK_POLYGLOT_IR_JSON_VALUE = 3,
    DAK_POLYGLOT_IR_MALBOLGE_ARCHIVE = 4
} dak_polyglot_ir_kind;

enum dak_polyglot_capability {
    DAK_POLYGLOT_CAP_UI_RENDER = 1u << 0,
    DAK_POLYGLOT_CAP_DATABASE_READ = 1u << 1,
    DAK_POLYGLOT_CAP_CONFIG_READ = 1u << 2,
    DAK_POLYGLOT_CAP_ARCHIVE_READ = 1u << 3
};

enum dak_polyglot_effect {
    DAK_POLYGLOT_EFFECT_UI_RENDER = 1u << 0,
    DAK_POLYGLOT_EFFECT_DATABASE_READ = 1u << 1,
    DAK_POLYGLOT_EFFECT_DATA_READ = 1u << 2,
    DAK_POLYGLOT_EFFECT_CODE_EXECUTION = 1u << 3,
    DAK_POLYGLOT_EFFECT_NETWORK = 1u << 4,
    DAK_POLYGLOT_EFFECT_STORAGE_WRITE = 1u << 5
};

typedef struct dak_polyglot_request {
    uint32_t struct_size;
    uint32_t abi_version;
    dak_polyglot_format format;
    dak_polyglot_mode mode;
    const uint8_t *source;
    size_t source_bytes;
} dak_polyglot_request;

typedef struct dak_polyglot_result {
    uint32_t struct_size;
    uint32_t abi_version;
    dak_polyglot_format format;
    dak_polyglot_mode requested_mode;
    dak_polyglot_status status;
    dak_polyglot_stage stage;
    dak_polyglot_ir_kind ir_kind;
    uint32_t required_capabilities;
    uint32_t possible_effects;
    uint32_t token_count;
    uint32_t max_nesting;
    size_t source_bytes;
    size_t error_offset;
    char message[DAK_POLYGLOT_MESSAGE_BYTES];
} dak_polyglot_result;

/*
 * Performs bounded, side-effect-free source intake. This API never executes
 * imported code, performs SQL I/O, loads remote assets, or writes system state.
 */
dak_polyglot_status dak_polyglot_analyze(
    const dak_polyglot_request *request,
    dak_polyglot_result *result
);

const char *dak_polyglot_format_name(dak_polyglot_format format);
const char *dak_polyglot_status_name(dak_polyglot_status status);

#ifdef __cplusplus
}
#endif

#endif
