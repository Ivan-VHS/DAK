#include "dak/power_runtime.h"
#include "x86_64_power_discovery.h"

#include <assert.h>
#include <stdio.h>

typedef struct {
    uint32_t frequency_calls;
    uint32_t thermal_calls;
    uint32_t last_cpu;
    uint32_t last_generation;
    DakProcessorPowerProfile last_profile;
} FakePowerAdapter;

static DakProcessorStatus fake_frequency_cap(
    void *context,
    uint32_t cpu_id,
    uint32_t minimum_khz,
    uint32_t target_khz,
    uint32_t maximum_khz,
    uint32_t generation
) {
    FakePowerAdapter *fake = (FakePowerAdapter *)context;
    assert(fake != NULL);
    assert(minimum_khz == 600000U);
    assert(target_khz == 1800000U);
    assert(maximum_khz == 3200000U);
    fake->last_cpu = cpu_id;
    fake->last_generation = generation;
    ++fake->frequency_calls;
    return DAK_PROCESSOR_OK;
}

static DakProcessorStatus fake_thermal_profile(
    void *context,
    uint32_t cpu_id,
    DakProcessorPowerProfile profile,
    uint32_t generation
) {
    FakePowerAdapter *fake = (FakePowerAdapter *)context;
    assert(fake != NULL);
    fake->last_cpu = cpu_id;
    fake->last_profile = profile;
    fake->last_generation = generation;
    ++fake->thermal_calls;
    return DAK_PROCESSOR_OK;
}

static DakProcessorPowerAdapter make_frequency_adapter(
    FakePowerAdapter *fake
) {
    DakProcessorPowerAdapter adapter = {0};
    adapter.adapter_id = DAK_POWER_ADAPTER_ID_X86_64_FREQUENCY;
    adapter.kind = DAK_POWER_ADAPTER_FREQUENCY;
    adapter.state = DAK_POWER_ADAPTER_QUALIFIED;
    adapter.hardware_features = DAK_POWER_FEATURE_HWP;
    adapter.minimum_khz = 600000U;
    adapter.target_khz = 1800000U;
    adapter.maximum_khz = 3200000U;
    adapter.platform.context = fake;
    adapter.platform.capabilities = DAK_PROCESSOR_CAP_POWER_CONTROL;
    adapter.platform.set_frequency_cap = fake_frequency_cap;
    return adapter;
}

static DakProcessorPowerAdapter make_thermal_adapter(
    FakePowerAdapter *fake
) {
    DakProcessorPowerAdapter adapter = {0};
    adapter.adapter_id = DAK_POWER_ADAPTER_ID_X86_64_THERMAL;
    adapter.kind = DAK_POWER_ADAPTER_THERMAL;
    adapter.state = DAK_POWER_ADAPTER_QUALIFIED;
    adapter.hardware_features =
        DAK_POWER_FEATURE_DIGITAL_THERMAL_SENSOR;
    adapter.platform.context = fake;
    adapter.platform.capabilities = DAK_PROCESSOR_CAP_POWER_CONTROL;
    adapter.platform.set_power_profile = fake_thermal_profile;
    return adapter;
}

static void test_boot_defaults_to_deferred_automatic_policy(void) {
    DakProcessorPowerRuntime runtime;
    assert(dak_processor_power_runtime_init(&runtime, 2U, 9U) ==
           DAK_PROCESSOR_OK);
    assert(runtime.automatic_apply_enabled == 1U);
    assert(runtime.active_profile == DAK_PROCESSOR_POWER_BALANCED);

    assert(dak_processor_power_register_discovered(
        &runtime, DAK_POWER_ADAPTER_ID_X86_64_FREQUENCY,
        DAK_POWER_ADAPTER_FREQUENCY, DAK_POWER_FEATURE_HWP
    ) == DAK_PROCESSOR_OK);
    assert(dak_processor_power_register_discovered(
        &runtime, DAK_POWER_ADAPTER_ID_X86_64_THERMAL,
        DAK_POWER_ADAPTER_THERMAL,
        DAK_POWER_FEATURE_DIGITAL_THERMAL_SENSOR
    ) == DAK_PROCESSOR_OK);
    assert(runtime.adapter_count == 2U);
    assert(runtime.adapters[0].state == DAK_POWER_ADAPTER_DISCOVERED);
    assert(runtime.adapters[1].state == DAK_POWER_ADAPTER_DISCOVERED);
    assert(dak_processor_power_apply(&runtime) == DAK_PROCESSOR_UNSUPPORTED);
    assert(runtime.frequency_apply_count == 0U);
    assert(runtime.thermal_apply_count == 0U);
}

static void test_qualified_adapters_receive_automatic_policy(void) {
    DakProcessorPowerRuntime runtime;
    FakePowerAdapter fake = {0};
    assert(dak_processor_power_runtime_init(&runtime, 2U, 9U) ==
           DAK_PROCESSOR_OK);
    assert(dak_processor_power_register_discovered(
        &runtime, DAK_POWER_ADAPTER_ID_X86_64_FREQUENCY,
        DAK_POWER_ADAPTER_FREQUENCY, DAK_POWER_FEATURE_HWP
    ) == DAK_PROCESSOR_OK);
    assert(dak_processor_power_register_discovered(
        &runtime, DAK_POWER_ADAPTER_ID_X86_64_THERMAL,
        DAK_POWER_ADAPTER_THERMAL,
        DAK_POWER_FEATURE_DIGITAL_THERMAL_SENSOR
    ) == DAK_PROCESSOR_OK);

    DakProcessorPowerAdapter frequency =
        make_frequency_adapter(&fake);
    assert(dak_processor_power_register_qualified(
        &runtime, &frequency
    ) == DAK_PROCESSOR_OK);
    assert(fake.frequency_calls == 2U);
    assert(runtime.frequency_apply_count == 2U);

    DakProcessorPowerAdapter thermal = make_thermal_adapter(&fake);
    assert(dak_processor_power_register_qualified(
        &runtime, &thermal
    ) == DAK_PROCESSOR_OK);
    assert(fake.frequency_calls == 4U);
    assert(fake.thermal_calls == 2U);
    assert(runtime.thermal_apply_count == 2U);
    assert(fake.last_profile == DAK_PROCESSOR_POWER_BALANCED);
    assert(fake.last_generation == 9U);

    assert(dak_processor_power_set_automatic(&runtime, 0) ==
           DAK_PROCESSOR_OK);
    assert(dak_processor_power_apply(&runtime) ==
           DAK_PROCESSOR_ACCESS_DENIED);
    assert(dak_processor_power_set_profile(
        &runtime, DAK_PROCESSOR_POWER_QUIET
    ) == DAK_PROCESSOR_OK);
    assert(fake.frequency_calls == 4U);
    assert(fake.thermal_calls == 2U);

    assert(dak_processor_power_set_automatic(&runtime, 1) ==
           DAK_PROCESSOR_OK);
    assert(fake.frequency_calls == 6U);
    assert(fake.thermal_calls == 4U);
    assert(fake.last_profile == DAK_PROCESSOR_POWER_QUIET);
}

static void test_unqualified_adapter_cannot_write(void) {
    DakProcessorPowerRuntime runtime;
    FakePowerAdapter fake = {0};
    assert(dak_processor_power_runtime_init(&runtime, 1U, 1U) ==
           DAK_PROCESSOR_OK);
    assert(dak_processor_power_register_discovered(
        &runtime, DAK_POWER_ADAPTER_ID_X86_64_FREQUENCY,
        DAK_POWER_ADAPTER_FREQUENCY, 0U
    ) == DAK_PROCESSOR_OK);

    DakProcessorPowerAdapter invalid =
        make_frequency_adapter(&fake);
    invalid.platform.capabilities = 0U;
    assert(dak_processor_power_register_qualified(
        &runtime, &invalid
    ) == DAK_PROCESSOR_ACCESS_DENIED);
    assert(fake.frequency_calls == 0U);

    invalid = make_frequency_adapter(&fake);
    invalid.minimum_khz = 4000000U;
    assert(dak_processor_power_register_qualified(
        &runtime, &invalid
    ) == DAK_PROCESSOR_INVALID_ARGUMENT);
    assert(fake.frequency_calls == 0U);
}

static void test_x86_discovery_is_read_only_and_registers_both_slots(void) {
    DakProcessorPowerRuntime runtime;
    assert(dak_processor_power_runtime_init(&runtime, 1U, 1U) ==
           DAK_PROCESSOR_OK);
    const DakProcessorStatus status =
        dak_x86_64_power_discover(&runtime);
    if (status == DAK_PROCESSOR_UNSUPPORTED) return;
    assert(status == DAK_PROCESSOR_OK);
    assert(runtime.adapter_count == 2U);
    assert(runtime.adapters[0].kind == DAK_POWER_ADAPTER_FREQUENCY);
    assert(runtime.adapters[1].kind == DAK_POWER_ADAPTER_THERMAL);
    assert(runtime.adapters[0].state == DAK_POWER_ADAPTER_DISCOVERED);
    assert(runtime.adapters[1].state == DAK_POWER_ADAPTER_DISCOVERED);
    assert(dak_processor_power_apply(&runtime) == DAK_PROCESSOR_UNSUPPORTED);
}

int main(void) {
    test_boot_defaults_to_deferred_automatic_policy();
    test_qualified_adapters_receive_automatic_policy();
    test_unqualified_adapter_cannot_write();
    test_x86_discovery_is_read_only_and_registers_both_slots();
    puts("DAK processor power runtime tests passed");
    return 0;
}
