#include "dak/placement_policy.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void make_fixture(
    ReaperLogicalCpu cpus[4],
    DakProcessorCoreTelemetry telemetry[4],
    DakProcessorTopology *topology
) {
    cpus[0] = (ReaperLogicalCpu){0U, 0U, 0U, 7U, REAPER_CPU_ONLINE};
    cpus[1] = (ReaperLogicalCpu){1U, 1U, 0U, 7U, REAPER_CPU_ONLINE};
    cpus[2] = (ReaperLogicalCpu){2U, 2U, 0U, 7U, REAPER_CPU_ONLINE};
    cpus[3] = (ReaperLogicalCpu){3U, 3U, 0U, 7U, REAPER_CPU_OFFLINE};

    telemetry[0] = (DakProcessorCoreTelemetry){0U, 7U, 1024U, 720U, 42000U, 9500U, DAK_PROCESSOR_CORE_PERFORMANCE};
    telemetry[1] = (DakProcessorCoreTelemetry){1U, 7U, 800U, 180U, 65000U, 5200U, DAK_PROCESSOR_CORE_EFFICIENCY};
    telemetry[2] = (DakProcessorCoreTelemetry){2U, 7U, 960U, 300U, 55000U, 6800U, DAK_PROCESSOR_CORE_PERFORMANCE};
    telemetry[3] = (DakProcessorCoreTelemetry){3U, 7U, 800U, 0U, 70000U, 4800U, DAK_PROCESSOR_CORE_EFFICIENCY};
    *topology = (DakProcessorTopology){4U, 3U, 7U};
}

static DakProcessorPlacementRequest make_request(DakProcessorWorkloadClass workload) {
    DakProcessorPlacementRequest request;
    memset(&request, 0, sizeof(request));
    request.workload = workload;
    request.affinity_mask = UINT64_C(0x0f);
    request.maximum_utilization_permille = 1000U;
    request.preferred_cpu_id = DAK_PROCESSOR_PLACEMENT_NO_PREFERENCE;
    return request;
}

static void test_workload_placement(void) {
    ReaperLogicalCpu cpus[4];
    DakProcessorCoreTelemetry telemetry[4];
    DakProcessorTopology topology;
    DakProcessorPlacement placement;
    make_fixture(cpus, telemetry, &topology);

    DakProcessorPlacementRequest request = make_request(DAK_PROCESSOR_WORKLOAD_INTERACTIVE);
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_OK);
    assert(placement.logical_id == 2U);

    request = make_request(DAK_PROCESSOR_WORKLOAD_BACKGROUND);
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_OK);
    assert(placement.logical_id == 1U);

    request = make_request(DAK_PROCESSOR_WORKLOAD_THROUGHPUT);
    request.minimum_capacity = 900U;
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_OK);
    assert(placement.logical_id == 0U);
}

static void test_thermal_load_affinity_and_locality(void) {
    ReaperLogicalCpu cpus[4];
    DakProcessorCoreTelemetry telemetry[4];
    DakProcessorTopology topology;
    DakProcessorPlacement placement;
    make_fixture(cpus, telemetry, &topology);

    DakProcessorPlacementRequest request = make_request(DAK_PROCESSOR_WORKLOAD_INTERACTIVE);
    request.minimum_thermal_headroom_millicelsius = 60000U;
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_OK);
    assert(placement.logical_id == 1U);

    request = make_request(DAK_PROCESSOR_WORKLOAD_INTERACTIVE);
    request.affinity_mask = UINT64_C(1) << 0U;
    request.preferred_cpu_id = 0U;
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_OK);
    assert(placement.logical_id == 0U && placement.preferred_cpu == 1U);

    request.maximum_utilization_permille = 100U;
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_NO_ELIGIBLE_CPU);
}

static void test_rejects_stale_and_malformed_telemetry(void) {
    ReaperLogicalCpu cpus[4];
    DakProcessorCoreTelemetry telemetry[4];
    DakProcessorTopology topology;
    DakProcessorPlacement placement;
    make_fixture(cpus, telemetry, &topology);
    DakProcessorPlacementRequest request = make_request(DAK_PROCESSOR_WORKLOAD_INTERACTIVE);

    telemetry[1].generation = 6U;
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_STALE_TELEMETRY);
    telemetry[1].generation = 7U;

    telemetry[2].logical_id = 1U;
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_INVALID_TELEMETRY);
    telemetry[2].logical_id = 2U;

    telemetry[0].utilization_permille = 1001U;
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_INVALID_TELEMETRY);
    telemetry[0].utilization_permille = 720U;

    request.affinity_mask = 0U;
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_INVALID_ARGUMENT);

    request = make_request((DakProcessorWorkloadClass)-1);
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_INVALID_ARGUMENT);

    request = make_request(DAK_PROCESSOR_WORKLOAD_INTERACTIVE);
    telemetry[0].core_class = (DakProcessorCoreClass)-1;
    assert(dak_processor_placement_select(cpus, telemetry, 4U, &topology,
        &request, &placement) == DAK_PLACEMENT_INVALID_TELEMETRY);
}

static void test_full_existing_affinity_width(void) {
    ReaperLogicalCpu cpus[DAK_PROCESSOR_MAX_LOGICAL_CPUS];
    DakProcessorCoreTelemetry telemetry[DAK_PROCESSOR_MAX_LOGICAL_CPUS];
    DakProcessorTopology topology = {
        DAK_PROCESSOR_MAX_LOGICAL_CPUS,
        DAK_PROCESSOR_MAX_LOGICAL_CPUS,
        3U
    };
    for (uint32_t index = 0U; index < DAK_PROCESSOR_MAX_LOGICAL_CPUS; ++index) {
        cpus[index] = (ReaperLogicalCpu){index, index, 0U, 3U, REAPER_CPU_ONLINE};
        telemetry[index] = (DakProcessorCoreTelemetry){
            index, 3U, 512U, 100U, 50000U, 4000U,
            DAK_PROCESSOR_CORE_EFFICIENCY
        };
    }

    DakProcessorPlacementRequest request = make_request(DAK_PROCESSOR_WORKLOAD_ENERGY_SAVING);
    request.affinity_mask = UINT64_C(1) << 63U;
    DakProcessorPlacement placement;
    assert(dak_processor_placement_select(cpus, telemetry,
        DAK_PROCESSOR_MAX_LOGICAL_CPUS, &topology, &request,
        &placement) == DAK_PLACEMENT_OK);
    assert(placement.logical_id == 63U);
}

int main(void) {
    test_workload_placement();
    test_thermal_load_affinity_and_locality();
    test_rejects_stale_and_malformed_telemetry();
    test_full_existing_affinity_width();
    puts("DAK heterogeneous placement policy tests: PASS");
    return 0;
}
