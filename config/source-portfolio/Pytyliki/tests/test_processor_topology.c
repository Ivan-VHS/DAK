#include "processor_topology.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>


static void test_arm_capability_scan_is_bounded(void) {
    pl_processor_arm_capabilities capabilities;
    assert(pl_processor_arm_scan(&capabilities) == 0);
    assert(capabilities.neon_known <= 1u);
    assert(capabilities.neon <= 1u);
    assert(capabilities.arm_aes_known <= 1u);
    assert(capabilities.arm_aes <= 1u);
    assert(capabilities.sve_known <= 1u);
    assert(capabilities.sve <= 1u);
    assert(pl_processor_arm_scan(NULL) != 0);
}

static void test_collector_is_read_only_and_bounded(void) {
    pl_processor_topology_snapshot snapshot;
    pl_processor_snapshot cpu;
    pl_topology_status status = pl_processor_topology_collect(&snapshot, &cpu);
    if (status == PL_TOPOLOGY_UNSUPPORTED_PLATFORM) return;
    assert(status == PL_TOPOLOGY_OK);
    assert(snapshot.generation != 0u);
    assert(snapshot.logical_processor_count > 0u);
    assert(snapshot.online_logical_processor_count <= snapshot.logical_processor_count);
    assert(snapshot.logical_processor_count <= PL_TOPOLOGY_MAX_LOGICAL_PROCESSORS);
    assert(strcmp(snapshot.collector, "linux-sysfs") == 0 ||
           strcmp(snapshot.collector, "windows-processor-topology-api") == 0);
    assert(snapshot.captured_at[0] != '\0');
}

static void test_json_envelope_and_unknown_values(void) {
    pl_processor_topology_snapshot snapshot;
    pl_topology_status status;
    FILE *stream = NULL;
    char buffer[16384];
    size_t count;
    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.generation = 3u;
    snapshot.logical_processor_count = 1u;
    snapshot.online_logical_processor_count = 1u;
    snapshot.logical_processors[0].logical_id = 0u;
    snapshot.logical_processors[0].os_id = 0u;
    snapshot.logical_processors[0].group_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].thread_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].package_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].die_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].core_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].numa_node_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].online = 1u;
    (void)snprintf(snapshot.captured_at, sizeof(snapshot.captured_at),
                   "2026-01-01T00:00:00Z");
    (void)snprintf(snapshot.collector, sizeof(snapshot.collector), "fixture");
    (void)snprintf(snapshot.architecture, sizeof(snapshot.architecture), "x86-64");
    snapshot.isa_known = PL_TOPOLOGY_ISA_AVX | PL_TOPOLOGY_ISA_AVX2;
    snapshot.isa_os_known = PL_TOPOLOGY_ISA_AVX | PL_TOPOLOGY_ISA_AVX2;
    snapshot.isa_hardware_present = PL_TOPOLOGY_ISA_AVX | PL_TOPOLOGY_ISA_AVX2;
    snapshot.isa_os_usable = 0u;
#if defined(_MSC_VER)
    stream = NULL;
    if (tmpfile_s(&stream) != 0) stream = NULL;
#else
    stream = tmpfile();
#endif
    assert(stream != NULL);
    status = pl_processor_topology_write_json(&snapshot, stream);
    assert(status == PL_TOPOLOGY_OK);
    rewind(stream);
    count = fread(buffer, 1u, sizeof(buffer) - 1u, stream);
    buffer[count] = '\0';
    assert(strstr(buffer, "pytyliki.processor-topology-evidence.v2") != NULL);
    assert(strstr(buffer, "\"package_id\":null") != NULL);
    assert(strstr(buffer, "\"thread_id\":null") != NULL);
    assert(strstr(buffer, "\"os_usable\":null") == NULL);
    assert(strstr(buffer, "\"avx\":{\"hardware_present\":true,\"os_usable\":false") != NULL);
    assert(strstr(buffer, "\"avx2\":{\"hardware_present\":true,\"os_usable\":false") != NULL);
    assert(strstr(buffer, "\"hardware_access_performed\":false") != NULL);
    fclose(stream);
}


static void test_arm_feature_evidence_preserves_unknown_hardware(void) {
    pl_processor_topology_snapshot snapshot;
    FILE *stream;
    char buffer[16384];
    size_t count;

    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.generation = 4u;
    snapshot.logical_processor_count = 1u;
    snapshot.online_logical_processor_count = 1u;
    snapshot.logical_processors[0].logical_id = 0u;
    snapshot.logical_processors[0].os_id = 0u;
    snapshot.logical_processors[0].online = 1u;
    snapshot.logical_processors[0].group_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].thread_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].package_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].die_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].core_id = PL_TOPOLOGY_UNKNOWN_ID;
    snapshot.logical_processors[0].numa_node_id = PL_TOPOLOGY_UNKNOWN_ID;
    (void)snprintf(snapshot.captured_at, sizeof(snapshot.captured_at),
                   "2026-01-01T00:00:00Z");
    (void)snprintf(snapshot.collector, sizeof(snapshot.collector), "fixture");
    (void)snprintf(snapshot.architecture, sizeof(snapshot.architecture), "ARM64");

    snapshot.isa_known = PL_TOPOLOGY_ISA_ARM_NEON | PL_TOPOLOGY_ISA_SVE;
    snapshot.isa_os_known = PL_TOPOLOGY_ISA_ARM_NEON |
        PL_TOPOLOGY_ISA_ARM_AES | PL_TOPOLOGY_ISA_SVE;
    snapshot.isa_hardware_present = PL_TOPOLOGY_ISA_ARM_NEON | PL_TOPOLOGY_ISA_SVE;
    snapshot.isa_os_usable = PL_TOPOLOGY_ISA_ARM_NEON | PL_TOPOLOGY_ISA_SVE;

    stream = tmpfile();
    assert(stream != NULL);
    assert(pl_processor_topology_write_json(&snapshot, stream) == PL_TOPOLOGY_OK);
    rewind(stream);
    count = fread(buffer, 1u, sizeof(buffer) - 1u, stream);
    buffer[count] = '\0';

    assert(strstr(buffer,
        "\"neon\":{\"hardware_present\":true,\"os_usable\":true,\"evidence\":\"platform-feature-query\",\"os_evidence\":\"platform-feature-query\"}") != NULL);
    assert(strstr(buffer,
        "\"arm_aes\":{\"hardware_present\":null,\"os_usable\":false,\"evidence\":\"unknown\",\"os_evidence\":\"platform-feature-query\"}") != NULL);
    assert(strstr(buffer,
        "\"sve\":{\"hardware_present\":true,\"os_usable\":true,\"evidence\":\"platform-feature-query\",\"os_evidence\":\"platform-feature-query\"}") != NULL);
    fclose(stream);
}

int main(void) {
    test_arm_capability_scan_is_bounded();
    test_collector_is_read_only_and_bounded();
    test_json_envelope_and_unknown_values();
    test_arm_feature_evidence_preserves_unknown_hardware();
    puts("Pytyliki processor topology collector tests passed");
    return 0;
}
