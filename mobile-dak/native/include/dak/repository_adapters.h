#ifndef DAK_REPOSITORY_ADAPTERS_H
#define DAK_REPOSITORY_ADAPTERS_H

#include <dak/continuum_state.h>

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

#ifdef __cplusplus
}
#endif

#endif
