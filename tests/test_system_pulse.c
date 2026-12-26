#include "system_pulse.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TARGET_EVIDENCE (DAK_LAYER_INTEGRATION_GATE_MASK | DAK_LAYER_EVIDENCE_TARGET)

static dak_system_service_observation_v1 service_observation(
    uint32_t id,
    dak_system_service_state state,
    uint32_t flags,
    uint64_t observed_at
)
{
    dak_system_service_observation_v1 service;
    (void)memset(&service, 0, sizeof(service));
    service.struct_size = (uint32_t)sizeof(service);
    service.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    service.service_id = id;
    service.generation = 1u;
    service.state = state;
    service.flags = flags;
    service.observed_at_tick = observed_at;
    service.last_transition_tick = observed_at;
    return service;
}

static dak_system_layer_observation_v1 layer_observation(
    dak_layer_id id,
    uint32_t evidence,
    uint32_t flags
)
{
    dak_system_layer_observation_v1 layer;
    (void)memset(&layer, 0, sizeof(layer));
    layer.struct_size = (uint32_t)sizeof(layer);
    layer.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    layer.flags = flags;
    assert(dak_layer_matrix_assess(id, evidence, &layer.assessment) == DAK_LAYER_MATRIX_OK);
    return layer;
}

static dak_system_pulse_input_v1 pulse_input(
    const dak_system_service_observation_v1 *services,
    size_t service_count,
    const dak_system_layer_observation_v1 *layers,
    size_t layer_count
)
{
    dak_system_pulse_input_v1 input;
    (void)memset(&input, 0, sizeof(input));
    input.struct_size = (uint32_t)sizeof(input);
    input.version = DAK_SYSTEM_PULSE_ABI_VERSION;
    input.now_tick = 100u;
    input.stale_after_ticks = 20u;
    input.services = services;
    input.service_count = service_count;
    input.layers = layers;
    input.layer_count = layer_count;
    return input;
}

static void test_healthy_snapshot(void)
{
    dak_system_service_observation_v1 services[] = {
        service_observation(1u, DAK_SYSTEM_SERVICE_RUNNING,
            DAK_SYSTEM_PULSE_SERVICE_REQUIRED, 95u),
        service_observation(2u, DAK_SYSTEM_SERVICE_RUNNING, 0u, 92u)
    };
    dak_system_layer_observation_v1 layers[] = {
        layer_observation(DAK_LAYER_MORA_DESKTOP, TARGET_EVIDENCE,
            DAK_SYSTEM_PULSE_LAYER_REQUIRED)
    };
    dak_system_pulse_input_v1 input = pulse_input(services, 2u, layers, 1u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    assert(snapshot.health == DAK_SYSTEM_PULSE_HEALTHY);
    assert(snapshot.healthy_services == 2u);
    assert(snapshot.integrated_layers == 1u);
    assert(snapshot.target_tested_layers == 1u);
    assert(snapshot.generated_at_tick == 100u);
}

static void test_required_service_failure_blocks(void)
{
    dak_system_service_observation_v1 service = service_observation(
        7u, DAK_SYSTEM_SERVICE_FAILED, DAK_SYSTEM_PULSE_SERVICE_REQUIRED, 95u);
    dak_system_pulse_input_v1 input = pulse_input(&service, 1u, NULL, 0u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    assert(snapshot.health == DAK_SYSTEM_PULSE_BLOCKED);
    assert(snapshot.blocked_services == 1u);
    assert(snapshot.unavailable_services == 1u);
}

static void test_required_stale_service_blocks(void)
{
    dak_system_service_observation_v1 service = service_observation(
        8u, DAK_SYSTEM_SERVICE_RUNNING, DAK_SYSTEM_PULSE_SERVICE_REQUIRED, 10u);
    dak_system_pulse_input_v1 input = pulse_input(&service, 1u, NULL, 0u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    assert(snapshot.health == DAK_SYSTEM_PULSE_BLOCKED);
    assert(snapshot.stale_services == 1u);
}

static void test_optional_failure_degrades(void)
{
    dak_system_service_observation_v1 service = service_observation(
        9u, DAK_SYSTEM_SERVICE_STOPPED, 0u, 95u);
    dak_system_pulse_input_v1 input = pulse_input(&service, 1u, NULL, 0u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    assert(snapshot.health == DAK_SYSTEM_PULSE_DEGRADED);
    assert(snapshot.degraded_services == 1u);
    assert(snapshot.blocked_services == 0u);
}

static void test_required_layer_below_integration_blocks(void)
{
    dak_system_layer_observation_v1 layer = layer_observation(
        DAK_LAYER_MONOLITHIC_KERNEL, DAK_LAYER_EVIDENCE_SOURCE,
        DAK_SYSTEM_PULSE_LAYER_REQUIRED);
    dak_system_pulse_input_v1 input = pulse_input(NULL, 0u, &layer, 1u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    assert(snapshot.health == DAK_SYSTEM_PULSE_BLOCKED);
    assert(snapshot.required_layers_blocked == 1u);
    assert(snapshot.target_unverified_layers == 1u);
}

static void test_missing_hardware_qualification_degrades(void)
{
    dak_system_layer_observation_v1 layer = layer_observation(
        DAK_LAYER_BOOTLOADER, TARGET_EVIDENCE, DAK_SYSTEM_PULSE_LAYER_REQUIRED);
    dak_system_pulse_input_v1 input = pulse_input(NULL, 0u, &layer, 1u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    assert(snapshot.health == DAK_SYSTEM_PULSE_DEGRADED);
    assert(snapshot.target_tested_layers == 1u);
    assert(snapshot.hardware_unqualified_layers == 1u);
}

static void test_validation_is_transactional(void)
{
    dak_system_service_observation_v1 services[] = {
        service_observation(3u, DAK_SYSTEM_SERVICE_RUNNING, 0u, 95u),
        service_observation(3u, DAK_SYSTEM_SERVICE_RUNNING, 0u, 95u)
    };
    dak_system_pulse_input_v1 input = pulse_input(services, 2u, NULL, 0u);
    dak_system_pulse_snapshot_v1 snapshot;
    unsigned char before[sizeof(snapshot)];
    (void)memset(&snapshot, 0xA5, sizeof(snapshot));
    (void)memcpy(before, &snapshot, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_DUPLICATE_SERVICE);
    assert(memcmp(&snapshot, before, sizeof(snapshot)) == 0);
}

static void test_bad_assessment_and_future_tick_are_rejected(void)
{
    dak_system_layer_observation_v1 layer = layer_observation(
        DAK_LAYER_MORA_DESKTOP, TARGET_EVIDENCE, 0u);
    dak_system_pulse_input_v1 input = pulse_input(NULL, 0u, &layer, 1u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    layer.assessment.evidence = 0u;
    assert(dak_system_pulse_build(&input, &snapshot) ==
        DAK_SYSTEM_PULSE_INCONSISTENT_ASSESSMENT);

    input = pulse_input(NULL, 0u, NULL, 0u);
    input.now_tick = 10u;
    input.services = &(dak_system_service_observation_v1){
        (uint32_t)sizeof(dak_system_service_observation_v1),
        DAK_SYSTEM_PULSE_ABI_VERSION, 4u, 1u,
        DAK_SYSTEM_SERVICE_RUNNING, 0u, 11u, 10u, 0u
    };
    input.service_count = 1u;
    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_FUTURE_TIMESTAMP);
}

static void test_empty_and_over_capacity_inputs(void)
{
    dak_system_pulse_input_v1 input = pulse_input(NULL, 0u, NULL, 0u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));
    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    assert(snapshot.health == DAK_SYSTEM_PULSE_DEGRADED);

    input.service_count = DAK_SYSTEM_PULSE_MAX_SERVICES + 1u;
    input.services = (const dak_system_service_observation_v1 *)&snapshot;
    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_CAPACITY_EXCEEDED);
}

static void test_transitioning_service_degrades(void)
{
    dak_system_service_observation_v1 service = service_observation(
        10u, DAK_SYSTEM_SERVICE_STARTING, DAK_SYSTEM_PULSE_SERVICE_REQUIRED, 99u);
    dak_system_layer_observation_v1 layer = layer_observation(
        DAK_LAYER_MORA_DESKTOP, TARGET_EVIDENCE, DAK_SYSTEM_PULSE_LAYER_REQUIRED);
    dak_system_pulse_input_v1 input = pulse_input(&service, 1u, &layer, 1u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    assert(snapshot.health == DAK_SYSTEM_PULSE_DEGRADED);
    assert(snapshot.transitioning_services == 1u);
}

static void test_staleness_can_be_disabled(void)
{
    dak_system_service_observation_v1 service = service_observation(
        11u, DAK_SYSTEM_SERVICE_RUNNING, DAK_SYSTEM_PULSE_SERVICE_REQUIRED, 0u);
    dak_system_layer_observation_v1 layer = layer_observation(
        DAK_LAYER_MORA_DESKTOP, TARGET_EVIDENCE, DAK_SYSTEM_PULSE_LAYER_REQUIRED);
    dak_system_pulse_input_v1 input = pulse_input(&service, 1u, &layer, 1u);
    dak_system_pulse_snapshot_v1 snapshot;
    input.stale_after_ticks = 0u;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_OK);
    assert(snapshot.health == DAK_SYSTEM_PULSE_HEALTHY);
    assert(snapshot.stale_services == 0u);
}

static void test_duplicate_layers_are_rejected(void)
{
    dak_system_layer_observation_v1 layers[] = {
        layer_observation(DAK_LAYER_MORA_DESKTOP, TARGET_EVIDENCE, 0u),
        layer_observation(DAK_LAYER_MORA_DESKTOP, TARGET_EVIDENCE, 0u)
    };
    dak_system_pulse_input_v1 input = pulse_input(NULL, 0u, layers, 2u);
    dak_system_pulse_snapshot_v1 snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot));

    assert(dak_system_pulse_build(&input, &snapshot) == DAK_SYSTEM_PULSE_DUPLICATE_LAYER);
}

int main(void)
{
    test_healthy_snapshot();
    test_required_service_failure_blocks();
    test_required_stale_service_blocks();
    test_optional_failure_degrades();
    test_required_layer_below_integration_blocks();
    test_missing_hardware_qualification_degrades();
    test_validation_is_transactional();
    test_bad_assessment_and_future_tick_are_rejected();
    test_empty_and_over_capacity_inputs();
    test_transitioning_service_degrades();
    test_staleness_can_be_disabled();
    test_duplicate_layers_are_rejected();
    puts("DAK System Pulse v1 tests passed");
    return 0;
}
