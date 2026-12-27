#ifndef PYTYLIKI_SOURCE_H
#define PYTYLIKI_SOURCE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PYTYLIKI_SOURCE_ABI_V1 UINT32_C(1)
#define PYTYLIKI_SOURCE_MAX_BYTES UINT32_C(65536)
#define PYTYLIKI_SOURCE_MAX_FUNCTIONS UINT32_C(16)
#define PYTYLIKI_SOURCE_MAX_PARAMETERS UINT32_C(12)
#define PYTYLIKI_SOURCE_MAX_LOCALS UINT32_C(24)
#define PYTYLIKI_SOURCE_MAX_OPERATIONS UINT32_C(32)
#define PYTYLIKI_SOURCE_MAX_ARGUMENTS UINT32_C(5)
#define PYTYLIKI_SOURCE_NAME_CAP UINT32_C(32)
#define PYTYLIKI_SOURCE_PATH_CAP UINT32_C(64)
#define PYTYLIKI_SOURCE_TEXT_CAP UINT32_C(96)
#define PYTYLIKI_SOURCE_MAX_GENERATED_BYTES UINT32_C(256)

/* These types are source-language types, not host C aliases. */
typedef enum pytyliki_source_type_v1 {
    PYTYLIKI_TYPE_INVALID = 0,
    PYTYLIKI_TYPE_UNIT,
    PYTYLIKI_TYPE_BOOL,
    PYTYLIKI_TYPE_U8,
    PYTYLIKI_TYPE_U16,
    PYTYLIKI_TYPE_U32,
    PYTYLIKI_TYPE_U64,
    PYTYLIKI_TYPE_I8,
    PYTYLIKI_TYPE_I16,
    PYTYLIKI_TYPE_I32,
    PYTYLIKI_TYPE_I64,
    PYTYLIKI_TYPE_USIZE,
    PYTYLIKI_TYPE_STR,
    PYTYLIKI_TYPE_BYTES,
    PYTYLIKI_TYPE_MUT_BYTES,
    PYTYLIKI_TYPE_ATOMIC_U32,
    PYTYLIKI_TYPE_IO_READER,
    PYTYLIKI_TYPE_IO_WRITER,
    PYTYLIKI_TYPE_TELEMETRY_SINK,
    PYTYLIKI_TYPE_MEMORY_ORDER,
    PYTYLIKI_TYPE_RESULT_VOID,
    PYTYLIKI_TYPE_RESULT_U64,
    PYTYLIKI_TYPE_RESULT_USIZE,
    PYTYLIKI_TYPE_RESULT_BYTES,
    PYTYLIKI_TYPE_CONST_BYTES
} pytyliki_source_type_v1;

typedef enum pytyliki_source_effect_v1 {
    PYTYLIKI_EFFECT_MEMORY_READ = UINT32_C(1) << 0,
    PYTYLIKI_EFFECT_MEMORY_WRITE = UINT32_C(1) << 1,
    PYTYLIKI_EFFECT_CONCURRENCY = UINT32_C(1) << 2,
    PYTYLIKI_EFFECT_IO_READ = UINT32_C(1) << 3,
    PYTYLIKI_EFFECT_IO_WRITE = UINT32_C(1) << 4,
    PYTYLIKI_EFFECT_TELEMETRY = UINT32_C(1) << 5,
    PYTYLIKI_EFFECT_COMPTIME = UINT32_C(1) << 6
} pytyliki_source_effect_v1;

typedef enum pytyliki_source_status_v1 {
    PYTYLIKI_SOURCE_OK = 0,
    PYTYLIKI_SOURCE_INVALID_ARGUMENT = 1,
    PYTYLIKI_SOURCE_LIMIT_EXCEEDED = 2,
    PYTYLIKI_SOURCE_SYNTAX_ERROR = 3,
    PYTYLIKI_SOURCE_DUPLICATE_NAME = 4,
    PYTYLIKI_SOURCE_UNKNOWN_TYPE = 5,
    PYTYLIKI_SOURCE_UNKNOWN_SYMBOL = 6,
    PYTYLIKI_SOURCE_UNKNOWN_INTRINSIC = 7,
    PYTYLIKI_SOURCE_TYPE_MISMATCH = 8,
    PYTYLIKI_SOURCE_EFFECT_MISSING = 9,
    PYTYLIKI_SOURCE_RETURN_INVALID = 10,
    PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID = 11,
    PYTYLIKI_SOURCE_COMPTIME_REJECTED = 12,
    PYTYLIKI_SOURCE_RECURSION_REJECTED = 13
} pytyliki_source_status_v1;

/* Stable IDs stored in pytyliki_source_operation_v1.intrinsic_id. */
typedef enum pytyliki_source_intrinsic_v1 {
    PYTYLIKI_INTRINSIC_NONE = 0,
    PYTYLIKI_INTRINSIC_MEMORY_COPY = 1,
    PYTYLIKI_INTRINSIC_MEMORY_FILL,
    PYTYLIKI_INTRINSIC_MEMORY_COMPARE,
    PYTYLIKI_INTRINSIC_MEMORY_SLICE,
    PYTYLIKI_INTRINSIC_BITS_EXTRACT_U64,
    PYTYLIKI_INTRINSIC_BITS_INSERT_U64,
    PYTYLIKI_INTRINSIC_BITS_ROTATE_LEFT_U64,
    PYTYLIKI_INTRINSIC_CHECKED_ADD_U64,
    PYTYLIKI_INTRINSIC_CHECKED_SUB_U64,
    PYTYLIKI_INTRINSIC_CHECKED_MUL_U64,
    PYTYLIKI_INTRINSIC_CHECKED_DIV_U64,
    PYTYLIKI_INTRINSIC_STRING_VALIDATE_UTF8,
    PYTYLIKI_INTRINSIC_STRING_BYTE_LENGTH,
    PYTYLIKI_INTRINSIC_ATOMIC_LOAD_U32,
    PYTYLIKI_INTRINSIC_ATOMIC_STORE_U32,
    PYTYLIKI_INTRINSIC_ATOMIC_FETCH_ADD_U32,
    PYTYLIKI_INTRINSIC_ATOMIC_COMPARE_EXCHANGE_U32,
    PYTYLIKI_INTRINSIC_CONCURRENCY_FENCE,
    PYTYLIKI_INTRINSIC_IO_READ,
    PYTYLIKI_INTRINSIC_IO_WRITE,
    PYTYLIKI_INTRINSIC_IO_FLUSH,
    PYTYLIKI_INTRINSIC_TELEMETRY_COUNTER,
    PYTYLIKI_INTRINSIC_TELEMETRY_EVENT,
    PYTYLIKI_INTRINSIC_COMPTIME_SIZEOF,
    PYTYLIKI_INTRINSIC_COMPTIME_ALIGNOF,
    PYTYLIKI_INTRINSIC_COMPTIME_REPEAT_U8
} pytyliki_source_intrinsic_v1;

typedef enum pytyliki_source_value_kind_v1 {
    PYTYLIKI_VALUE_INVALID = 0,
    PYTYLIKI_VALUE_VARIABLE,
    PYTYLIKI_VALUE_INTEGER,
    PYTYLIKI_VALUE_STRING,
    PYTYLIKI_VALUE_BOOLEAN,
    PYTYLIKI_VALUE_MEMORY_ORDER
} pytyliki_source_value_kind_v1;

typedef enum pytyliki_source_statement_kind_v1 {
    PYTYLIKI_STATEMENT_CALL = 1,
    PYTYLIKI_STATEMENT_BIND,
    PYTYLIKI_STATEMENT_RETURN_CALL,
    PYTYLIKI_STATEMENT_RETURN_VALUE,
    PYTYLIKI_STATEMENT_RETURN_UNIT
} pytyliki_source_statement_kind_v1;

typedef struct pytyliki_source_span_v1 {
    uint32_t byte_offset;
    uint32_t byte_length;
    uint32_t line;
    uint32_t column;
} pytyliki_source_span_v1;

typedef struct pytyliki_source_value_v1 {
    uint32_t kind;
    uint32_t type;
    pytyliki_source_span_v1 span;
    uint64_t integer;
    char text[PYTYLIKI_SOURCE_TEXT_CAP];
} pytyliki_source_value_v1;

typedef struct pytyliki_source_parameter_v1 {
    char name[PYTYLIKI_SOURCE_NAME_CAP];
    uint32_t type;
    pytyliki_source_span_v1 span;
} pytyliki_source_parameter_v1;

typedef struct pytyliki_source_operation_v1 {
    uint32_t statement_kind;
    uint32_t result_type;
    uint32_t argument_count;
    uint32_t intrinsic_id;
    pytyliki_source_span_v1 span;
    char callee[PYTYLIKI_SOURCE_PATH_CAP];
    char binding_name[PYTYLIKI_SOURCE_NAME_CAP];
    pytyliki_source_value_v1 arguments[PYTYLIKI_SOURCE_MAX_ARGUMENTS];
    uint32_t constant_valid;
    uint64_t constant_value;
    uint32_t generated_length;
    uint8_t generated_bytes[PYTYLIKI_SOURCE_MAX_GENERATED_BYTES];
} pytyliki_source_operation_v1;

typedef struct pytyliki_source_function_v1 {
    char name[PYTYLIKI_SOURCE_NAME_CAP];
    uint32_t return_type;
    uint32_t effects;
    uint32_t is_comptime;
    uint32_t parameter_count;
    uint32_t local_count;
    uint32_t operation_count;
    pytyliki_source_span_v1 span;
    pytyliki_source_parameter_v1 parameters[PYTYLIKI_SOURCE_MAX_PARAMETERS];
    pytyliki_source_parameter_v1 locals[PYTYLIKI_SOURCE_MAX_LOCALS];
    pytyliki_source_operation_v1 operations[PYTYLIKI_SOURCE_MAX_OPERATIONS];
} pytyliki_source_function_v1;

typedef struct pytyliki_source_module_v1 {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t function_count;
    uint32_t operation_count;
    pytyliki_source_span_v1 module_span;
    char module_name[PYTYLIKI_SOURCE_PATH_CAP];
    char target[PYTYLIKI_SOURCE_NAME_CAP];
    pytyliki_source_function_v1 functions[PYTYLIKI_SOURCE_MAX_FUNCTIONS];
} pytyliki_source_module_v1;

typedef struct pytyliki_source_report_v1 {
    uint32_t struct_size;
    uint32_t status;
    uint32_t line;
    uint32_t column;
    uint32_t function_index;
    uint32_t operation_index;
    char message[128];
} pytyliki_source_report_v1;

/*
 * Parse and type-check the bounded Pytyliki Core v1 function subset.
 * The caller owns the source and output structures. The parser allocates
 * nothing, performs no I/O, and never executes a parsed function.
 */
pytyliki_source_status_v1 pytyliki_source_parse_v1(
    const char *source, size_t source_length,
    pytyliki_source_module_v1 *module,
    pytyliki_source_report_v1 *report);

const char *pytyliki_source_status_code_v1(pytyliki_source_status_v1 status);
const char *pytyliki_source_type_name_v1(pytyliki_source_type_v1 type);

#ifdef __cplusplus
}
#endif

#endif
