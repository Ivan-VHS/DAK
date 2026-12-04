#ifndef DAK_REPOSITORY_ADAPTERS_H
#define DAK_REPOSITORY_ADAPTERS_H

#include <dak/continuum_state.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Typed summary imported from an OPlague oplage.device-snapshot.v1 record.
 * The platform importer must validate the schema, read_only source mode and
 * source digest before calling this adapter. The digest is provenance data,
 * not a publisher signature or a trust decision.
 */
typedef struct dak_oplage_snapshot_summary_v1 {
    uint32_t struct_size;
    uint32_t schema_version;
    uint32_t read_only_source;
    uint32_t total_devices;
    uint32_t ok_devices;
    uint32_t problem_devices;
    uint32_t other_status_devices;
    uint32_t devices_with_class;
    uint32_t devices_with_identity;
    uint32_t audited_packages;
    uint32_t valid_packages;
    uint64_t inspected_bytes;
    uint64_t source_timestamp_ns;
    uint8_t snapshot_sha256[DAK_CONTINUUM_DIGEST_BYTES];
} dak_oplage_snapshot_summary_v1;

/*
 * Publish an already parsed and validated OPlague summary into the shared
 * evidence slot. This is a typed adapter, not a JSON parser or signature
 * verifier. Raw device identifiers and package payloads are not imported.
 */
dak_continuum_result dak_continuum_publish_oplage_snapshot(
    dak_global_state_store *store,
    const dak_oplage_snapshot_summary_v1 *summary);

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
