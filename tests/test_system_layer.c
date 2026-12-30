#include "dak/system_layer.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void set_all_maturity(uint8_t values[DAK_SYSTEM_LAYER_COUNT], uint8_t value)
{
    for (size_t i = 0u; i < DAK_SYSTEM_LAYER_COUNT; ++i) values[i] = value;
}

static void test_catalogue_shape_and_dag(void)
{
    size_t count = 0u;
    const dak_system_layer_descriptor *layers = dak_system_layer_catalog(&count);
    assert(layers != NULL);
    assert(count == DAK_SYSTEM_LAYER_COUNT);
    assert(dak_system_layer_validate_catalog() == DAK_SYSTEM_LAYER_OK);

    for (uint16_t id = 1u; id <= DAK_SYSTEM_LAYER_COUNT; ++id) {
        const dak_system_layer_descriptor *layer = dak_system_layer_find(id);
        assert(layer != NULL);
        assert(layer->id == id);
        assert(layer->key[0] != '\0');
        assert(layer->owner[0] != '\0');
        assert(layer->maturity <= DAK_MATURITY_RELEASE_VERIFIED);
    }
    assert(dak_system_layer_find(0u) == NULL);
    assert(dak_system_layer_find(23u) == NULL);
    assert(dak_system_layer_catalog(NULL) == layers);
}

static void test_dependency_gates_fail_closed(void)
{
    uint8_t maturity[DAK_SYSTEM_LAYER_COUNT];
    uint32_t missing = 0u;
    set_all_maturity(maturity, DAK_MATURITY_POLICY_IMPLEMENTED);

    assert(dak_system_layer_dependencies_ready(
        DAK_LAYER_SCHEDULER_SMP, maturity, DAK_SYSTEM_LAYER_COUNT,
        DAK_MATURITY_POLICY_IMPLEMENTED, &missing
    ) == DAK_SYSTEM_LAYER_OK);
    assert(missing == 0u);

    maturity[DAK_LAYER_MEMORY - 1u] = DAK_MATURITY_SPECIFIED;
    assert(dak_system_layer_dependencies_ready(
        DAK_LAYER_SCHEDULER_SMP, maturity, DAK_SYSTEM_LAYER_COUNT,
        DAK_MATURITY_POLICY_IMPLEMENTED, &missing
    ) == DAK_SYSTEM_LAYER_DEPENDENCY_NOT_READY);
    assert((missing & DAK_SYSTEM_LAYER_BIT(DAK_LAYER_MEMORY)) != 0u);

    assert(dak_system_layer_dependencies_ready(
        DAK_LAYER_SCHEDULER_SMP, NULL, DAK_SYSTEM_LAYER_COUNT,
        DAK_MATURITY_POLICY_IMPLEMENTED, &missing
    ) == DAK_SYSTEM_LAYER_INVALID_ARGUMENT);
}

static void test_authorization_checks_maturity_dependencies_and_caps(void)
{
    uint8_t maturity[DAK_SYSTEM_LAYER_COUNT];
    dak_system_layer_authorization report;
    const uint64_t network_grant = DAK_CAP_NETWORK_ACCESS;

    set_all_maturity(maturity, DAK_MATURITY_HOST_TESTED);
    assert(dak_system_layer_authorize(
        DAK_LAYER_NETWORK, DAK_MATURITY_HOST_TESTED,
        DAK_MATURITY_HOST_TESTED, DAK_MATURITY_POLICY_IMPLEMENTED,
        maturity, DAK_SYSTEM_LAYER_COUNT, network_grant, &report
    ) == DAK_SYSTEM_LAYER_OK);
    assert(report.authorized == 1u);
    assert(report.missing_capabilities == 0u);
    assert(report.missing_dependencies == 0u);

    assert(dak_system_layer_authorize(
        DAK_LAYER_NETWORK, DAK_MATURITY_HOST_TESTED,
        DAK_MATURITY_HOST_TESTED, DAK_MATURITY_POLICY_IMPLEMENTED,
        maturity, DAK_SYSTEM_LAYER_COUNT, 0u, &report
    ) == DAK_SYSTEM_LAYER_CAPABILITY_DENIED);
    assert(report.authorized == 0u);
    assert(report.missing_capabilities == DAK_CAP_NETWORK_ACCESS);

    assert(dak_system_layer_authorize(
        DAK_LAYER_NETWORK, DAK_MATURITY_POLICY_IMPLEMENTED,
        DAK_MATURITY_HOST_TESTED, DAK_MATURITY_POLICY_IMPLEMENTED,
        maturity, DAK_SYSTEM_LAYER_COUNT, network_grant, &report
    ) == DAK_SYSTEM_LAYER_MATURITY_TOO_LOW);

    maturity[DAK_LAYER_BASE_DRIVERS - 1u] = DAK_MATURITY_SPECIFIED;
    assert(dak_system_layer_authorize(
        DAK_LAYER_NETWORK, DAK_MATURITY_HOST_TESTED,
        DAK_MATURITY_HOST_TESTED, DAK_MATURITY_POLICY_IMPLEMENTED,
        maturity, DAK_SYSTEM_LAYER_COUNT, network_grant, &report
    ) == DAK_SYSTEM_LAYER_DEPENDENCY_NOT_READY);
    assert((report.missing_dependencies & DAK_SYSTEM_LAYER_BIT(DAK_LAYER_BASE_DRIVERS)) != 0u);
}

static void test_maturity_promotion_requires_incremental_evidence(void)
{
    assert(dak_system_layer_check_promotion(
        DAK_LAYER_FIRMWARE, DAK_MATURITY_SPECIFIED,
        DAK_MATURITY_POLICY_IMPLEMENTED, 0u
    ) == DAK_SYSTEM_LAYER_EVIDENCE_MISSING);

    assert(dak_system_layer_check_promotion(
        DAK_LAYER_FIRMWARE, DAK_MATURITY_SPECIFIED,
        DAK_MATURITY_POLICY_IMPLEMENTED,
        DAK_EVIDENCE_SOURCE_PRESENT | DAK_EVIDENCE_POLICY_TESTS_PASS
    ) == DAK_SYSTEM_LAYER_OK);

    assert(dak_system_layer_check_promotion(
        DAK_LAYER_FIRMWARE, DAK_MATURITY_SPECIFIED,
        DAK_MATURITY_HOST_TESTED, UINT32_MAX
    ) == DAK_SYSTEM_LAYER_INVALID_PROMOTION);

    assert(dak_system_layer_check_promotion(
        DAK_LAYER_SECURE_BOOT, DAK_MATURITY_HARDWARE_QUALIFIED,
        DAK_MATURITY_RELEASE_VERIFIED,
        DAK_EVIDENCE_REPRODUCIBLE_BUILD | DAK_EVIDENCE_RECOVERY_TESTS_PASS
    ) == DAK_SYSTEM_LAYER_EVIDENCE_MISSING);

    assert(dak_system_layer_check_promotion(
        DAK_LAYER_SECURE_BOOT, DAK_MATURITY_HARDWARE_QUALIFIED,
        DAK_MATURITY_RELEASE_VERIFIED,
        DAK_EVIDENCE_REPRODUCIBLE_BUILD |
        DAK_EVIDENCE_RECOVERY_TESTS_PASS |
        DAK_EVIDENCE_SIGNATURE_VERIFIED
    ) == DAK_SYSTEM_LAYER_OK);
}

static void test_names_and_results_are_stable(void)
{
    assert(dak_system_maturity_name(DAK_MATURITY_SPECIFIED)[0] == 's');
    assert(dak_system_maturity_name(DAK_MATURITY_RELEASE_VERIFIED)[0] == 'r');
    assert(dak_system_maturity_name(255u)[0] == 'u');
    assert(dak_system_layer_result_name(DAK_SYSTEM_LAYER_CAPABILITY_DENIED)[0] == 'c');
    assert(dak_system_layer_result_name((dak_system_layer_result)99)[0] == 'u');
    assert(dak_system_layer_authorize(
        0u, 0u, 0u, 0u, NULL, 0u, 0u, NULL
    ) == DAK_SYSTEM_LAYER_NOT_FOUND);
}

int main(void)
{
    test_catalogue_shape_and_dag();
    test_dependency_gates_fail_closed();
    test_authorization_checks_maturity_dependencies_and_caps();
    test_maturity_promotion_requires_incremental_evidence();
    test_names_and_results_are_stable();
    puts("DAK_SOVEREIGN_SYSTEM_LAYER_V1:PASS");
    return 0;
}
