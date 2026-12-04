#include <dak/repository_adapters.h>

#include "processor.h"
#include "k3.h"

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
