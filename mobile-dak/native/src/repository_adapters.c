#include <dak/repository_adapters.h>

#include "processor.h"
#include "k3.h"
#include "reaper/ffi.h"

#include <stdint.h>
#include <string.h>

#define DAK_BYTES_PER_MIB UINT64_C(1048576)

dak_continuum_result dak_continuum_refresh_pytyliki(
    dak_global_state_store *store,
    uint64_t source_timestamp_ns)
{
    pl_processor_snapshot machine;
    dak_processor_snapshot_v1 snapshot;

    if (store == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.source_timestamp_ns = source_timestamp_ns;

    if (pl_processor_scan(&machine) != 0) {
        snapshot.status = (uint32_t)DAK_PROVIDER_FAILED;
        return dak_global_state_publish_processor(store, &snapshot);
    }

    snapshot.status = (uint32_t)DAK_PROVIDER_AVAILABLE;
    if (machine.base.logical_cpus != 0u && machine.base.logical_cpus <= 4096u) {
        snapshot.valid_fields |= DAK_PROCESSOR_FIELD_LOGICAL_CPUS;
        snapshot.logical_cpu_count = machine.base.logical_cpus;
    }

    if (machine.physical_memory_mib != 0u &&
        machine.physical_memory_mib <= UINT64_MAX / DAK_BYTES_PER_MIB &&
        machine.available_memory_mib <= machine.physical_memory_mib) {
        snapshot.valid_fields |= DAK_PROCESSOR_FIELD_MEMORY;
        snapshot.memory_total_bytes = machine.physical_memory_mib * DAK_BYTES_PER_MIB;
        snapshot.memory_available_bytes = machine.available_memory_mib * DAK_BYTES_PER_MIB;
    }

    /*
     * pl_processor_scan does not publish sampled CPU utilization or a
     * temperature sensor value. Those fields intentionally remain unknown.
     */
    return dak_global_state_publish_processor(store, &snapshot);
}


dak_continuum_result dak_continuum_evaluate_k3_integer(
    dak_global_state_store *store,
    const char *canonical_word,
    uint64_t source_timestamp_ns,
    int64_t *out_value)
{
    char canonical[PL_K3_WORD_CAPACITY];
    int64_t value = 0;
    dak_math_snapshot_v1 snapshot;
    pl_k3_status parsed;

    if (store == NULL || canonical_word == NULL || out_value == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    parsed = pl_k3_parse(canonical_word, &value);
    if (parsed == PL_K3_OVERFLOW) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
    if (parsed != PL_K3_OK) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    if (pl_k3_format(value, canonical, sizeof(canonical)) != PL_K3_OK ||
        strcmp(canonical_word, canonical) != 0) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.struct_size = (uint32_t)sizeof(snapshot);
    snapshot.status = (uint32_t)DAK_PROVIDER_AVAILABLE;
    snapshot.valid_fields = DAK_MATH_FIELD_VALUE_I64 | DAK_MATH_FIELD_STRUCTURE;
    snapshot.radix = DAK_CONTINUUM_K3_RADIX;
    snapshot.depth = dak_k3_depth_i64(value);
    snapshot.coefficient_count = snapshot.depth;
    snapshot.source_timestamp_ns = source_timestamp_ns;
    snapshot.value_i64 = value;

    const dak_continuum_result published =
        dak_global_state_publish_math(store, &snapshot);
    if (published == DAK_CONTINUUM_OK) {
        *out_value = value;
    }
    return published;
}


#define DAK_EVENT_REAPER_I64_SUCCESS UINT32_C(0x2001)
#define DAK_EVENT_REAPER_I64_FAILURE UINT32_C(0x2002)

dak_continuum_result dak_continuum_evaluate_reaper_i64(
    dak_global_state_store *store,
    const char *source,
    uint64_t source_size,
    uint64_t source_timestamp_ns,
    int64_t *out_value,
    int32_t *out_reaper_status,
    char *diagnostic,
    size_t diagnostic_capacity)
{
    int64_t value = 0;
    int32_t status;
    dak_continuum_event_v1 event;
    dak_continuum_result event_result;

    if (store == NULL || source == NULL || out_value == NULL ||
        out_reaper_status == NULL ||
        (diagnostic == NULL && diagnostic_capacity != 0u)) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    status = reaper_v1_eval_i64(
        source,
        source_size,
        &value,
        diagnostic,
        (uint64_t)diagnostic_capacity);
    *out_reaper_status = status;

    memset(&event, 0, sizeof(event));
    event.timestamp_ns = source_timestamp_ns;
    event.source = (uint32_t)DAK_PROVIDER_REAPER;
    event.provider_status = status == REAPER_ABI_OK
        ? (uint32_t)DAK_PROVIDER_AVAILABLE
        : (uint32_t)DAK_PROVIDER_FAILED;
    event.code = status == REAPER_ABI_OK
        ? DAK_EVENT_REAPER_I64_SUCCESS
        : DAK_EVENT_REAPER_I64_FAILURE;
    event.flags = (uint32_t)status;
    event.value_i64 = status == REAPER_ABI_OK ? value : 0;

    event_result = dak_global_state_publish_event(store, &event);
    if (event_result != DAK_CONTINUUM_OK) {
        return event_result;
    }

    if (status == REAPER_ABI_OK) {
        *out_value = value;
        return DAK_CONTINUUM_OK;
    }
    if (status == REAPER_ABI_ARITHMETIC_ERROR || status == REAPER_ABI_LIMIT) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
    return DAK_CONTINUUM_INVALID_ARGUMENT;
}


/*
 * OPlague device-snapshot v1 limits are kept at the import boundary. The
 * source schema caps devices at 10,000 and packages at 256. Counts are
 * cross-checked before the compact evidence slot is changed.
 */
dak_continuum_result dak_continuum_publish_oplage_snapshot(
    dak_global_state_store *store,
    const dak_oplage_snapshot_summary_v1 *summary)
{
    dak_evidence_snapshot_v1 evidence;
    uint64_t classified_devices;

    if (store == NULL || summary == NULL ||
        summary->struct_size != sizeof(*summary) ||
        summary->schema_version != 1u ||
        summary->read_only_source != 1u) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    if (summary->total_devices > 10000u ||
        summary->audited_packages > 256u ||
        summary->valid_packages > summary->audited_packages ||
        summary->devices_with_class > summary->total_devices ||
        summary->devices_with_identity > summary->total_devices) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }

    classified_devices =
        (uint64_t)summary->ok_devices +
        (uint64_t)summary->problem_devices +
        (uint64_t)summary->other_status_devices;
    if (classified_devices != (uint64_t)summary->total_devices) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    memset(&evidence, 0, sizeof(evidence));
    evidence.struct_size = (uint32_t)sizeof(evidence);
    evidence.status = (uint32_t)DAK_PROVIDER_AVAILABLE;
    evidence.valid_fields = DAK_EVIDENCE_FIELD_COUNTS | DAK_EVIDENCE_FIELD_DIGEST;
    evidence.item_count = summary->total_devices + summary->audited_packages;
    evidence.source_timestamp_ns = summary->source_timestamp_ns;
    evidence.inspected_bytes = summary->inspected_bytes;
    memcpy(evidence.digest, summary->snapshot_sha256, sizeof(evidence.digest));

    return dak_global_state_publish_evidence(store, &evidence);
}
