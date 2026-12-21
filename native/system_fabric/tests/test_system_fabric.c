#include "dak/system_fabric.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_reverse_cpu_checkpoint(void) {
    DakFabricCpuState current = {0}, previous = {0}, restored = {0};
    current.cpu_id = previous.cpu_id = 2U;
    current.generation = 12U;
    previous.generation = 11U;
    current.instruction_pointer = 0x2000U;
    previous.instruction_pointer = 0x1ff0U;
    previous.registers[3] = 0xfeedU;
    assert(dak_fabric_cpu_reverse_step(&current, &previous, 1, 1, &restored) == DAK_FABRIC_OK);
    assert(restored.instruction_pointer == 0x1ff0U && restored.registers[3] == 0xfeedU);
    assert(dak_fabric_cpu_reverse_step(&current, &previous, 0, 1, &restored) == DAK_FABRIC_ACCESS_DENIED);
    assert(dak_fabric_cpu_reverse_step(&current, &previous, 1, 0, &restored) == DAK_FABRIC_ACCESS_DENIED);
    previous.generation = 9U;
    assert(dak_fabric_cpu_reverse_step(&current, &previous, 1, 1, &restored) == DAK_FABRIC_INVALID_STATE);
}

static void test_thermal_and_compute(void) {
    const DakFabricThermalSample before = {100U, 78000, 71000, 52000};
    const DakFabricThermalSample after = {250U, 73000, 74000, 50000};
    DakFabricThermalDelta delta = {0};
    assert(dak_fabric_cold_difference(&before, &after, &delta) == DAK_FABRIC_OK);
    assert(delta.elapsed_ns == 150U && delta.cpu_delta_millicelsius == -5000);
    assert(delta.gpu_delta_millicelsius == 3000 && delta.board_delta_millicelsius == -2000);
    assert(dak_fabric_cold_difference(&after, &before, &delta) == DAK_FABRIC_INVALID_STATE);

    DakFabricExponentPlan plan = {0};
    assert(dak_fabric_plan_exponent(2U, 10U, 10000U, 1000U, 500U, 1, &plan) == DAK_FABRIC_OK);
    assert(plan.value == 1024U && plan.recommend_cloud == 1U);
    assert(dak_fabric_plan_exponent(2U, 64U, 100U, 10U, 1U, 1, &plan) == DAK_FABRIC_INVALID_ARGUMENT);
    assert(dak_fabric_plan_exponent(UINT64_MAX, 2U, 100U, 10U, 1U, 0, &plan) == DAK_FABRIC_OVERFLOW);
}

static void test_copper_and_pcb(void) {
    DakFabricCopperThermalEstimate estimate = {0};
    assert(dak_fabric_estimate_copper_cooling(30000, 95000, 100000U, 200U, &estimate) == DAK_FABRIC_OK);
    assert(estimate.estimated_temperature_millicelsius == 50000);
    assert(estimate.thermal_headroom_millicelsius == 45000U);
    assert(dak_fabric_estimate_copper_cooling(85000, 95000, 100000U, 200U, &estimate) == DAK_FABRIC_OVER_BUDGET);
    assert(dak_fabric_estimate_copper_cooling(INT32_MIN, INT32_MAX, 0U, 1U, &estimate) == DAK_FABRIC_OK);
    assert(estimate.thermal_headroom_millicelsius == UINT32_MAX);

    DakFabricPcbLoad load = {0};
    assert(dak_fabric_analyze_pcb_load(1000U, 1000000U, 1200U, &load) == DAK_FABRIC_OK);
    assert(load.estimated_loss_milliwatts == 1000U && load.within_limit == 1U);
    assert(dak_fabric_analyze_pcb_load(1000U, 1000000U, 500U, &load) == DAK_FABRIC_OVER_BUDGET);
    assert(dak_fabric_analyze_pcb_load(1000001U, 1U, 1U, &load) == DAK_FABRIC_INVALID_ARGUMENT);
}

static void test_power_and_boost(void) {
    const DakFabricPeripheralPower devices[] = {{1U, 15000U}, {2U, 32000U}};
    DakFabricPowerSummary summary = {0};
    assert(dak_fabric_sum_peripheral_power(devices, 2U, 50000U, &summary) == DAK_FABRIC_OK);
    assert(summary.total_power_milliwatts == 47000U && summary.budget_headroom_milliwatts == 3000U);
    assert(dak_fabric_sum_peripheral_power(devices, 2U, 46000U, &summary) == DAK_FABRIC_OVER_BUDGET);
    const DakFabricPeripheralPower duplicate[] = {{4U, 1U}, {4U, 2U}};
    assert(dak_fabric_sum_peripheral_power(duplicate, 2U, 100U, &summary) == DAK_FABRIC_INVALID_STATE);

    DakFabricBoostDecision decision = {
        .requested_extra_milliwatts = 30000U, .maximum_extra_milliwatts = 25000U,
        .thermal_headroom_millicelsius = 12000U, .minimum_thermal_headroom_millicelsius = 8000U,
        .power_headroom_milliwatts = 19000U, .driver_supports_boost = 1U,
        .os_policy_allows_boost = 1U, .hardware_fault = 0U
    };
    assert(dak_fabric_decide_boost(&decision) == DAK_FABRIC_OK);
    assert(decision.granted_extra_milliwatts == 19000U);
    decision.thermal_headroom_millicelsius = 1000U;
    assert(dak_fabric_decide_boost(&decision) == DAK_FABRIC_ACCESS_DENIED);
    assert(decision.granted_extra_milliwatts == 0U);
}

static void test_equal_hardware_and_systems(void) {
    const uint64_t capabilities[] = {UINT64_C(0x3f), UINT64_C(0x17), UINT64_C(0x1f)};
    uint64_t common = 0U;
    assert(dak_fabric_common_hardware_capabilities(capabilities, 3U, &common) == DAK_FABRIC_OK);
    assert(common == UINT64_C(0x17));

    const uint32_t weights[] = {1U, 1U, 2U};
    uint64_t grants[3] = {0U, 0U, 0U};
    assert(dak_fabric_equal_system_share(11U, weights, 3U, grants) == DAK_FABRIC_OK);
    assert(grants[0] == 3U && grants[1] == 3U && grants[2] == 5U);
    assert(dak_fabric_equal_system_share(9U, weights, 3U, grants) == DAK_FABRIC_OK);
    assert(grants[0] + grants[1] + grants[2] == 9U);
    const uint32_t invalid_weights[] = {0U, 2U};
    assert(dak_fabric_equal_system_share(10U, invalid_weights, 2U, grants) == DAK_FABRIC_INVALID_ARGUMENT);
}

static void test_debug_and_accumulators(void) {
    DakFabricDebugLog log;
    dak_fabric_debug_log_init(&log);
    for (uint64_t i = 1U; i <= 130U; ++i) {
        DakFabricDebugEvent event = {0};
        event.timestamp_ns = i * 10U;
        event.cpu_id = 0U;
        event.event_code = (uint16_t)i;
        event.severity = 3U;
        event.detail_a = i;
        assert(dak_fabric_debug_log_push(&log, &event) == DAK_FABRIC_OK);
    }
    DakFabricDebugEvent events[DAK_FABRIC_MAX_DEBUG_EVENTS];
    size_t written = 0U;
    assert(dak_fabric_debug_log_read(&log, 0U, events, DAK_FABRIC_MAX_DEBUG_EVENTS, &written) == DAK_FABRIC_OK);
    assert(written == DAK_FABRIC_MAX_DEBUG_EVENTS && events[0].sequence == 3U && events[127].sequence == 130U);
    assert(dak_fabric_debug_log_read(&log, 0U, events, 2U, &written) == DAK_FABRIC_OUTPUT_TOO_SMALL);

    const DakFabricFunctionTerm terms[] = {{10, 2U}, {-3, 1U}};
    int64_t result = 0;
    assert(dak_fabric_accumulate_functions(terms, 2U, &result) == DAK_FABRIC_OK && result == 17);
    const DakFabricFunctionTerm overflow[] = {{INT64_MIN, 2U}};
    assert(dak_fabric_accumulate_functions(overflow, 1U, &result) == DAK_FABRIC_OVERFLOW);

    DakFabricMonopolyState state = {0};
    assert(dak_fabric_accumulate_monopoly(&state, 42U, 800U, 200U, 500U, 7500U) == DAK_FABRIC_OK);
    assert(state.monopolized == 1U && state.contended_acquisitions == 1U);
    assert(dak_fabric_accumulate_monopoly(&state, 43U, 1U, 1U, 1U, 7500U) == DAK_FABRIC_INVALID_STATE);
}

int main(void) {
    test_reverse_cpu_checkpoint();
    test_thermal_and_compute();
    test_copper_and_pcb();
    test_power_and_boost();
    test_equal_hardware_and_systems();
    test_debug_and_accumulators();
    puts("DAK system-fabric contracts passed");
    return 0;
}
