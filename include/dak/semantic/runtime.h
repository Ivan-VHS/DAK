#ifndef DAK_SEMANTIC_RUNTIME_H
#define DAK_SEMANTIC_RUNTIME_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_SEMANTIC_RUNTIME_ABI_VERSION 2u
#define DAK_SEMANTIC_MAX_INPUT_BYTES 1024u

typedef enum dak_semantic_operation_v2 {
    DAK_SEM_OP_RUNTIME_BOOTSTRAP_CONTEXT = 1,
    DAK_SEM_OP_SECURITY_ADVERSARIAL_PROBE = 2,
    DAK_SEM_OP_MEMORY_GC_SWEEP = 3,
    DAK_SEM_OP_STREAM_BACKPRESSURE = 4,
    DAK_SEM_OP_RESOURCE_BUDGET_ACCOUNT = 5,
    DAK_SEM_OP_SCHEDULER_IDLE_QUEUE = 6,
    DAK_SEM_OP_RUNTIME_ISOLATE_CONTEXT = 7,
    DAK_SEM_OP_EVENT_DISPATCH = 8,
    DAK_SEM_OP_GRAPH_ADD_EDGE = 9,
    DAK_SEM_OP_COMPILER_SYMBOL_BIND = 10,
    DAK_SEM_OP_COMPILER_TRANSFORM_IR = 11,
    DAK_SEM_OP_TRANSACTION_COMPARE_COMMIT = 12,
    DAK_SEM_OP_SECURITY_CAPABILITY_REVOKE = 13,
    DAK_SEM_OP_IPC_ROUTE_MESSAGE = 14,
    DAK_SEM_OP_OBSERVABILITY_TRACE_EMIT = 15,
    DAK_SEM_OP_STORAGE_SNAPSHOT_CREATE = 16,
    DAK_SEM_OP_RUNTIME_RESTART_POLICY = 17,
    DAK_SEM_OP_SCHEDULER_DEADLINE = 18,
    DAK_SEM_OP_TESTING_FAULT_INJECT = 19,
    DAK_SEM_OP_VALIDATION_SCHEMA_CHECK = 20,
    DAK_SEM_OP_STATE_MARK_UNAVAILABLE = 21,
    DAK_SEM_OP_RESOURCES_RELEASE = 22,
    DAK_SEM_OP_RENDER_NODE_DESCRIPTOR = 23,
    DAK_SEM_OP_SECURITY_SIGNATURE_CHECK = 24,
    DAK_SEM_OP_MEMORY_CLONE_OBJECT = 25,
    DAK_SEM_OP_RUNTIME_PROCESS_TERMINATE = 26,
    DAK_SEM_OP_DATA_NORMALIZE = 27,
    DAK_SEM_OP_CONCURRENCY_LOCK = 28,
    DAK_SEM_OP_PARSER_TOKENIZE = 29,
    DAK_SEM_OP_NETWORK_ROUTE = 30,
    DAK_SEM_OP_DIAGNOSTICS_REPORT = 31,
    DAK_SEM_OP_POLICY_EVALUATE = 32,
    DAK_SEM_OP_CONFIG_RESOLVE = 33,
    DAK_SEM_OP_QUEUE_COMPACT = 34,
    DAK_SEM_OP_IDENTITY_RESOLVE = 35,
    DAK_SEM_OP_ARCHIVE_INDEX = 36,
    DAK_SEM_OP_MATH_TRANSFORM = 37,
    DAK_SEM_OP_CACHE_INVALIDATE = 38,
    DAK_SEM_OP_TEST_CHAOS_PROFILE = 39,
    DAK_SEM_OP_COMPILER_CONSTANT_FOLD = 40,
    DAK_SEM_OP_SECURITY_SANDBOX_BOUNDARY = 41,
    DAK_SEM_OP_TIME_SCHEDULE = 42
} dak_semantic_operation_v2;
typedef enum dak_semantic_status_v2 {
    DAK_SEMANTIC_OK = 0, DAK_SEMANTIC_PLAN_READY, DAK_SEMANTIC_BUDGET_DENIED,
    DAK_SEMANTIC_BACKPRESSURE, DAK_SEMANTIC_REVISION_CONFLICT,
    DAK_SEMANTIC_INVALID_ARGUMENT, DAK_SEMANTIC_UNKNOWN_SYMBOL,
    DAK_SEMANTIC_LIMIT_EXCEEDED, DAK_SEMANTIC_OVERFLOW,
    DAK_SEMANTIC_ADAPTER_REQUIRED
} dak_semantic_status_v2;
typedef struct dak_semantic_symbol_v2 {
    uint32_t id;
    const char *term_utf8;
    const char *function_name;
    const char *domain;
    const char *operation_id;
    dak_semantic_operation_v2 operation;
    const char *result_type;
    const char *meaning_ru;
} dak_semantic_symbol_v2;
typedef struct dak_semantic_request_v2 {
    uint32_t abi_version;
    uint32_t symbol_id;
    const void *input;
    size_t input_size;
    uint64_t argument0;
    uint64_t argument1;
    uint32_t flags;
} dak_semantic_request_v2;
typedef struct dak_semantic_result_v2 {
    uint32_t abi_version;
    uint32_t symbol_id;
    dak_semantic_status_v2 status;
    dak_semantic_operation_v2 operation;
    const char *operation_id;
    const char *result_type;
    uint64_t output0;
    uint64_t output1;
    uint32_t request_flags;
    uint32_t required_capabilities;
    bool host_action_performed;
} dak_semantic_result_v2;
size_t dak_semantic_symbol_count(void);
const dak_semantic_symbol_v2 *dak_semantic_symbol_at(size_t index);
const dak_semantic_symbol_v2 *dak_semantic_find_id(uint32_t symbol_id);
const dak_semantic_symbol_v2 *dak_semantic_find_term(const char *term_utf8);
bool dak_semantic_catalogue_validate(void);
dak_semantic_status_v2 dak_semantic_dispatch(const dak_semantic_request_v2 *request, dak_semantic_result_v2 *result);
const char *dak_semantic_status_name(dak_semantic_status_v2 status);
#ifdef __cplusplus
}
#endif
#endif
