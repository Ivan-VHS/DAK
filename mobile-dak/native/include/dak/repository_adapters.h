#ifndef DAK_REPOSITORY_ADAPTERS_H
#define DAK_REPOSITORY_ADAPTERS_H

#include <dak/continuum_state.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Capture a bounded read-only processor/topology/memory snapshot through
 * Pytyliki's public C API. No benchmark, hardware write or UI-thread polling
 * is performed by this adapter.
 */
dak_continuum_result dak_continuum_refresh_pytyliki(
    dak_global_state_store *store,
    uint64_t source_timestamp_ns);

/*
 * Evaluate one strict canonical K3 integer using the bounded native port.
 * The supported numeric domain is signed int64; no implicit truncation occurs.
 */
dak_continuum_result dak_continuum_evaluate_k3_integer(
    dak_global_state_store *store,
    const char *canonical_word,
    uint64_t source_timestamp_ns,
    int64_t *out_value);

/*
 * Evaluate Reaper's verified pure signed-i64 expression subset.
 * No shell, file I/O, native module loading or general .rpr program execution.
 * The caller owns the source and diagnostic buffers.
 */
dak_continuum_result dak_continuum_evaluate_reaper_i64(
    dak_global_state_store *store,
    const char *source,
    uint64_t source_size,
    uint64_t source_timestamp_ns,
    int64_t *out_value,
    int32_t *out_reaper_status,
    char *diagnostic,
    size_t diagnostic_capacity);

#ifdef __cplusplus
}
#endif

#endif
