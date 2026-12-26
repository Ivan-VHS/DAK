#ifndef DAK_OCCULT_RUNTIME_H
#define DAK_OCCULT_RUNTIME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_OCCULT_RUNTIME_ABI_VERSION 1u
#define DAK_OCCULT_RUNTIME_MAX_TERM_BYTES 160u
#define DAK_OCCULT_RUNTIME_MAX_CONTEXT_BYTES 1024u

typedef enum dak_occult_handler {
    DAK_OCCULT_HANDLER_LORE = 1,
    DAK_OCCULT_HANDLER_COSMOLOGY,
    DAK_OCCULT_HANDLER_SYMBOLIC,
    DAK_OCCULT_HANDLER_CULTURE,
    DAK_OCCULT_HANDLER_NARRATIVE,
    DAK_OCCULT_HANDLER_HEALTH,
    DAK_OCCULT_HANDLER_HAZARD,
    DAK_OCCULT_HANDLER_HARM
} dak_occult_handler;

typedef enum dak_occult_status {
    DAK_OCCULT_STATUS_OK = 0,
    DAK_OCCULT_STATUS_SAFETY_GATE,
    DAK_OCCULT_STATUS_DENIED,
    DAK_OCCULT_STATUS_INVALID_ARGUMENT,
    DAK_OCCULT_STATUS_NOT_FOUND
} dak_occult_status;

typedef struct dak_occult_symbol_v1 {
    uint32_t id;
    const char *term_utf8;
    const char *reaper_function;
    const char *domain_ids;
    const char *operation_id;
    dak_occult_handler handler;
} dak_occult_symbol_v1;

typedef struct dak_occult_result_v1 {
    uint32_t abi_version;
    uint32_t symbol_id;
    dak_occult_status status;
    dak_occult_handler handler;
    const char *operation_id;
    uint32_t required_capabilities;
    bool host_action_performed;
} dak_occult_result_v1;

/* Immutable catalogue and exact lower-case UTF-8 lookup. */
size_t dak_occult_symbol_count(void);
const dak_occult_symbol_v1 *dak_occult_symbol_at(size_t index);
const dak_occult_symbol_v1 *dak_occult_find_term(const char *term_utf8);
const dak_occult_symbol_v1 *dak_occult_find_id(uint32_t symbol_id);

/*
 * Resolve a term into a semantic action record. This function never performs
 * host, device, process, ritual or kernel operations. Context is a byte budget
 * supplied by the caller, not a pointer to executable data.
 */
dak_occult_status dak_occult_dispatch(
    const char *term_utf8,
    size_t context_bytes,
    dak_occult_result_v1 *result
);

#ifdef __cplusplus
}
#endif

#endif
