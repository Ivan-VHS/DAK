#include "dak/neuro/hardware.h"

#include <assert.h>
#include <stdio.h>

static void test_cold_difference(void) {
    double difference = -1.0;
    bool outside = false;
    assert(dak_neuro_cold_difference(35.0, 31.0, 0.5,
        &difference, &outside) == DAK_NEURO_OK);
    assert(difference == 4.0 && outside);
    assert(dak_neuro_cold_difference(30.1, 30.0, 0.2,
        &difference, &outside) == DAK_NEURO_OK);
    assert(difference == 0.0 && !outside);
    assert(dak_neuro_cold_difference(1.0, 0.0, -1.0,
        &difference, &outside) == DAK_NEURO_OUT_OF_RANGE);
}

static void test_cloud_power_plan(void) {
    DakNeuroPowerPlan plan = {0};
    assert(dak_neuro_cloud_power_plan(3U, 4U, 100U, false, &plan) == DAK_NEURO_OK);
    assert(plan.result == 81U && plan.multiply_steps == 4U);
    assert(plan.remote_eligible == 0U && plan.remote_transfer_performed == 0U);
    assert(dak_neuro_cloud_power_plan(2U, 5U, 64U, true, &plan) == DAK_NEURO_OK);
    assert(plan.result == 32U && plan.remote_eligible == 1U);
    assert(plan.remote_transfer_performed == 0U);
    assert(dak_neuro_cloud_power_plan(9U, 5U, 1000U, false, &plan) == DAK_NEURO_BUDGET_EXCEEDED);
    assert(dak_neuro_cloud_power_plan(2U, DAK_NEURO_MAX_EXPONENT + 1U,
        UINT64_C(1000000), false, &plan) == DAK_NEURO_OUT_OF_RANGE);
}

static void test_copper_thermal_estimate(void) {
    double resistance = 0.0;
    double rise = 0.0;
    assert(dak_neuro_copper_thermal_estimate(2.0, 0.001, 0.0001, 400.0,
        &resistance, &rise) == DAK_NEURO_OK);
    assert(resistance > 0.024999 && resistance < 0.025001);
    assert(rise > 0.049999 && rise < 0.050001);
    assert(dak_neuro_copper_thermal_estimate(2.0, 0.0, 0.0001, 400.0,
        &resistance, &rise) == DAK_NEURO_OUT_OF_RANGE);
}

static void test_pcb_load_assess(void) {
    double heat = 0.0;
    double ratio = 0.0;
    bool within = false;
    assert(dak_neuro_pcb_load_assess(2.0, 0.05, 3.0,
        &heat, &ratio, &within) == DAK_NEURO_OK);
    assert(heat > 0.199999 && heat < 0.200001);
    assert(ratio > 0.666666 && ratio < 0.666667);
    assert(within);
    assert(dak_neuro_pcb_load_assess(4.0, 0.05, 3.0,
        &heat, &ratio, &within) == DAK_NEURO_OK);
    assert(!within && ratio > 1.0);
}

static void test_peripheral_power_sum(void) {
    const double loads[] = {20.0, 15.0, 10.0};
    double total = 0.0;
    double headroom = 0.0;
    bool within = false;
    assert(dak_neuro_peripheral_power_sum(loads, 3U, 60.0,
        &total, &headroom, &within) == DAK_NEURO_OK);
    assert(total == 45.0 && headroom == 15.0 && within);
    assert(dak_neuro_peripheral_power_sum(loads, 3U, 40.0,
        &total, &headroom, &within) == DAK_NEURO_OK);
    assert(total == 45.0 && headroom == -5.0 && !within);
    assert(dak_neuro_peripheral_power_sum(loads, 0U, 60.0,
        &total, &headroom, &within) == DAK_NEURO_OUT_OF_RANGE);
}

static void test_boost_headroom(void) {
    double score = 0.0;
    assert(dak_neuro_boost_headroom(20.0, 40.0, 15.0, 30.0, 0.8,
        &score) == DAK_NEURO_OK);
    assert(score == 0.5);
    assert(dak_neuro_boost_headroom(20.0, 40.0, 15.0, 30.0, 1.5,
        &score) == DAK_NEURO_OUT_OF_RANGE);
}

static void test_equivalence(void) {
    uint64_t missing = 0U;
    double ratio = 0.0;
    assert(dak_neuro_hardware_equivalence(UINT64_C(0x3), UINT64_C(0x7),
        &missing, &ratio) == DAK_NEURO_OK);
    assert(missing == 0U && ratio == 1.0);
    assert(dak_neuro_hardware_equivalence(UINT64_C(0x5), UINT64_C(0x1),
        &missing, &ratio) == DAK_NEURO_OK);
    assert(missing == UINT64_C(0x4) && ratio == 0.5);

    const DakNeuroAbiDescriptor left = {1U, 0U, 1U, 64U, 1U, 1U};
    const DakNeuroAbiDescriptor same = {1U, 3U, 1U, 64U, 1U, 1U};
    const DakNeuroAbiDescriptor different = {2U, 0U, 1U, 64U, 1U, 1U};
    bool compatible = false;
    assert(dak_neuro_system_equivalence(&left, &same, &compatible) == DAK_NEURO_OK);
    assert(compatible);
    assert(dak_neuro_system_equivalence(&left, &different, &compatible) == DAK_NEURO_INCOMPATIBLE);
    assert(!compatible);
}

static void test_debugger_snapshot_step(void) {
    const DakNeuroTraceFrame frames[] = {
        {1U, UINT64_C(0x11)},
        {2U, UINT64_C(0x22)},
        {3U, UINT64_C(0x33)}
    };
    size_t cursor = 2U;
    DakNeuroTraceFrame output = {0U, 0U};
    assert(dak_neuro_debug_step(frames, 3U, &cursor, -1, &output) == DAK_NEURO_OK);
    assert(cursor == 1U && output.sequence == 2U && output.state_digest == UINT64_C(0x22));
    assert(dak_neuro_debug_step(frames, 3U, &cursor, 1, &output) == DAK_NEURO_OK);
    assert(cursor == 2U && output.sequence == 3U);
    assert(dak_neuro_debug_step(frames, 3U, &cursor, 1, &output) == DAK_NEURO_END);
}

static void test_function_sum_and_hhi(void) {
    const double values[] = {1.0, 2.0, 3.0};
    const double weights[] = {0.5, 1.0, 2.0};
    double sum = 0.0;
    assert(dak_neuro_function_sum(values, weights, 3U, &sum) == DAK_NEURO_OK);
    assert(sum == 8.5);

    const double shares[] = {0.5, 0.3, 0.2};
    double hhi = 0.0;
    assert(dak_neuro_monopoly_hhi(shares, 3U, &hhi) == DAK_NEURO_OK);
    assert(hhi > 3799.999999 && hhi < 3800.000001);

    const double invalid_shares[] = {0.5, 0.3};
    assert(dak_neuro_monopoly_hhi(invalid_shares, 2U, &hhi) == DAK_NEURO_INVALID_ARGUMENT);
}

int main(void) {
    test_cold_difference();
    test_cloud_power_plan();
    test_copper_thermal_estimate();
    test_pcb_load_assess();
    test_peripheral_power_sum();
    test_boost_headroom();
    test_equivalence();
    test_debugger_snapshot_step();
    test_function_sum_and_hhi();
    puts("DAK Neuro Hardware Functions tests passed");
    return 0;
}
