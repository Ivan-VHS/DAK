#include "dak/gaming/placement.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int contains(const uint64_t *words, uint32_t logical_id) {
    const size_t word_index = (size_t)(logical_id / 64U);
    const unsigned bit_index = (unsigned)(logical_id % 64U);
    return (words[word_index] & (UINT64_C(1) << bit_index)) != 0U;
}

static void test_hybrid_placement_and_sparse_ids(void) {
    const DakGamingCpuRecord cpus[] = {
        {0U, 0U, 1000U, DAK_GAMING_CPU_PERFORMANCE, 1U},
        {1U, 0U, 1000U, DAK_GAMING_CPU_PERFORMANCE, 1U},
        {2U, 1U, 650U, DAK_GAMING_CPU_EFFICIENCY, 1U},
        {65U, 2U, 700U, DAK_GAMING_CPU_STANDARD, 1U},
        {130U, 3U, 900U, DAK_GAMING_CPU_PERFORMANCE, 0U}
    };
    const DakGamingTopology topology = {
        7U, DAK_GAMING_TOPOLOGY_NATIVE_VERIFIED, cpus,
        sizeof(cpus) / sizeof(cpus[0])
    };
    uint64_t online[3] = {0U, 0U, 0U};
    uint64_t critical[3] = {0U, 0U, 0U};
    uint64_t background[3] = {0U, 0U, 0U};
    DakGamingPlacement placement = {
        .online = {online, 3U},
        .critical = {critical, 3U},
        .background = {background, 3U}
    };

    assert(dak_gaming_placement_build(&topology, 1, &placement) ==
           DAK_GAMING_OK);
    assert(placement.required_word_count == 3U);
    assert(placement.online_cpu_count == 4U);
    assert(placement.critical_cpu_count == 2U);
    assert(placement.background_cpu_count == 2U);
    assert(placement.can_apply_native_request == 1U);
    assert(placement.degraded == 0U);

    assert(contains(online, 0U));
    assert(contains(online, 1U));
    assert(contains(online, 2U));
    assert(contains(online, 65U));
    assert(!contains(online, 130U));

    assert(contains(critical, 0U) && contains(critical, 1U));
    assert(!contains(critical, 2U) && !contains(critical, 65U));
    assert(contains(background, 2U) && contains(background, 65U));
    assert(!contains(background, 0U) && !contains(background, 1U));
}

static void test_read_only_and_missing_partition_degrade(void) {
    const DakGamingCpuRecord cpus[] = {
        {0U, 0U, 500U, DAK_GAMING_CPU_EFFICIENCY, 1U},
        {64U, 1U, 700U, DAK_GAMING_CPU_STANDARD, 1U}
    };
    DakGamingTopology topology = {
        8U, DAK_GAMING_TOPOLOGY_NATIVE_VERIFIED, cpus, 2U
    };
    uint64_t online[2] = {0U, 0U};
    uint64_t critical[2] = {0U, 0U};
    uint64_t background[2] = {0U, 0U};
    DakGamingPlacement placement = {
        .online = {online, 2U},
        .critical = {critical, 2U},
        .background = {background, 2U}
    };

    assert(dak_gaming_placement_build(&topology, 1, &placement) ==
           DAK_GAMING_DEGRADED);
    assert(placement.degraded == 1U);
    assert(placement.critical_cpu_count == 2U);
    assert(placement.background_cpu_count == 2U);
    assert(contains(critical, 0U) && contains(critical, 64U));

    topology.authority = DAK_GAMING_TOPOLOGY_READ_ONLY;
    assert(dak_gaming_placement_build(&topology, 1, &placement) ==
           DAK_GAMING_DEGRADED);
    assert(placement.can_apply_native_request == 0U);
    assert(placement.degraded == 1U);

    const DakGamingCpuRecord hybrid[] = {
        {0U, 0U, 1000U, DAK_GAMING_CPU_PERFORMANCE, 1U},
        {1U, 1U, 600U, DAK_GAMING_CPU_EFFICIENCY, 1U}
    };
    topology = (DakGamingTopology){
        9U, DAK_GAMING_TOPOLOGY_NATIVE_VERIFIED, hybrid, 2U
    };
    assert(dak_gaming_placement_build(&topology, 0, &placement) ==
           DAK_GAMING_OK);
    assert(placement.critical_cpu_count == 2U);
    assert(placement.background_cpu_count == 1U);
    assert(contains(critical, 0U) && contains(critical, 1U));
    assert(contains(background, 1U));
}

static void test_output_capacity_and_invalid_topology(void) {
    const DakGamingCpuRecord cpus[] = {
        {0U, 0U, 1000U, DAK_GAMING_CPU_PERFORMANCE, 1U},
        {130U, 1U, 1000U, DAK_GAMING_CPU_EFFICIENCY, 1U}
    };
    const DakGamingTopology topology = {
        9U, DAK_GAMING_TOPOLOGY_NATIVE_VERIFIED, cpus, 2U
    };
    uint64_t online[2] = {UINT64_MAX, UINT64_MAX};
    uint64_t critical[2] = {UINT64_MAX, UINT64_MAX};
    uint64_t background[2] = {UINT64_MAX, UINT64_MAX};
    DakGamingPlacement placement = {
        .online = {online, 2U},
        .critical = {critical, 2U},
        .background = {background, 2U}
    };

    assert(dak_gaming_placement_build(&topology, 1, &placement) ==
           DAK_GAMING_OUTPUT_TOO_SMALL);
    assert(placement.required_word_count == 3U);
    assert(online[0] == UINT64_MAX && online[1] == UINT64_MAX);

    DakGamingCpuRecord duplicate[] = {
        {4U, 0U, 1000U, DAK_GAMING_CPU_PERFORMANCE, 1U},
        {4U, 1U, 500U, DAK_GAMING_CPU_EFFICIENCY, 1U}
    };
    DakGamingTopology invalid = {
        10U, DAK_GAMING_TOPOLOGY_NATIVE_VERIFIED, duplicate, 2U
    };
    uint64_t online_full[1] = {0U};
    uint64_t critical_full[1] = {0U};
    uint64_t background_full[1] = {0U};
    placement.online = (DakGamingCpuMask){online_full, 1U};
    placement.critical = (DakGamingCpuMask){critical_full, 1U};
    placement.background = (DakGamingCpuMask){background_full, 1U};
    assert(dak_gaming_placement_build(&invalid, 1, &placement) ==
           DAK_GAMING_DUPLICATE_CPU);

    invalid.cpus = NULL;
    assert(dak_gaming_placement_build(&invalid, 1, &placement) ==
           DAK_GAMING_INVALID_ARGUMENT);

    const DakGamingCpuRecord out_of_schema_range[] = {
        {65536U, 0U, 1000U, DAK_GAMING_CPU_PERFORMANCE, 1U}
    };
    invalid.cpus = out_of_schema_range;
    invalid.cpu_count = 1U;
    assert(dak_gaming_placement_build(&invalid, 1, &placement) ==
           DAK_GAMING_INVALID_TOPOLOGY);

    const DakGamingCpuRecord highest_supported_ids[] = {
        {65535U, 0U, 1000U, DAK_GAMING_CPU_PERFORMANCE, 1U},
        {0U, 1U, 600U, DAK_GAMING_CPU_EFFICIENCY, 1U}
    };
    const DakGamingTopology maximum_topology = {
        11U, DAK_GAMING_TOPOLOGY_NATIVE_VERIFIED,
        highest_supported_ids, 2U
    };
    static uint64_t online_max[1024];
    static uint64_t critical_max[1024];
    static uint64_t background_max[1024];
    placement.online = (DakGamingCpuMask){online_max, 1024U};
    placement.critical = (DakGamingCpuMask){critical_max, 1024U};
    placement.background = (DakGamingCpuMask){background_max, 1024U};
    assert(dak_gaming_placement_build(&maximum_topology, 1, &placement) ==
           DAK_GAMING_OK);
    assert(placement.required_word_count == 1024U);
    assert(contains(online_max, 65535U));
    assert(contains(critical_max, 65535U));
    assert(contains(background_max, 0U));
}

static void test_energy_efficiency_measurement(void) {
    const DakGamingEnergyWindow baseline_window = {
        "rapl-package", 100U, 200U, UINT64_C(50000000), 500U, 1U
    };
    const DakGamingEnergyWindow candidate_window = {
        "rapl-package", 300U, 400U, UINT64_C(50000000), 2000U, 1U
    };
    DakGamingEfficiency baseline;
    DakGamingEfficiency candidate;
    double ratio = 0.0;

    assert(dak_gaming_efficiency_calculate(&baseline_window, &baseline) ==
           DAK_GAMING_OK);
    assert(dak_gaming_efficiency_calculate(&candidate_window, &candidate) ==
           DAK_GAMING_OK);
    assert(baseline.frames_per_joule == 10.0);
    assert(candidate.frames_per_joule == 40.0);
    assert(dak_gaming_efficiency_ratio(&candidate, &baseline, &ratio) ==
           DAK_GAMING_OK);
    assert(ratio == 4.0);

    DakGamingEnergyWindow invalid = baseline_window;
    invalid.energy_microjoules = 0U;
    assert(dak_gaming_efficiency_calculate(&invalid, &baseline) ==
           DAK_GAMING_INVALID_ENERGY_WINDOW);
    invalid = baseline_window;
    invalid.valid = 0U;
    assert(dak_gaming_efficiency_calculate(&invalid, &baseline) ==
           DAK_GAMING_INVALID_ENERGY_WINDOW);
    invalid = baseline_window;
    invalid.end_monotonic_ns = invalid.start_monotonic_ns;
    assert(dak_gaming_efficiency_calculate(&invalid, &baseline) ==
           DAK_GAMING_INVALID_ENERGY_WINDOW);
    invalid = baseline_window;
    invalid.provider_id = "";
    assert(dak_gaming_efficiency_calculate(&invalid, &baseline) ==
           DAK_GAMING_INVALID_ENERGY_WINDOW);

    DakGamingEfficiency malformed = {0.0, 0.1};
    baseline.frames_per_joule = 10.0;
    assert(dak_gaming_efficiency_ratio(&malformed, &baseline, &ratio) ==
           DAK_GAMING_INVALID_ENERGY_WINDOW);
}

int main(void) {
    test_hybrid_placement_and_sparse_ids();
    test_read_only_and_missing_partition_degrade();
    test_output_capacity_and_invalid_topology();
    test_energy_efficiency_measurement();

    puts("Duck gaming placement and energy contracts passed");
    return 0;
}
