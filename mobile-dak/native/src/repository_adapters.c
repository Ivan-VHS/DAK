#include <dak/repository_adapters.h>

#include "processor.h"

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
