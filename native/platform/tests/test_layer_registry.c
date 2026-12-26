#include "dak/platform/layer_registry.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static DakLayerDescriptor layer(uint16_t id, const char *name,
                                DakLayerMaturity maturity, uint8_t flags,
                                uint64_t dependencies)
{
    DakLayerDescriptor item;
    (void)memset(&item, 0, sizeof(item));
    item.abi_version = DAK_LAYER_REGISTRY_ABI_VERSION;
    item.struct_size = (uint32_t)sizeof(item);
    item.id = id;
    item.maturity = (uint8_t)maturity;
    item.flags = flags;
    item.dependencies = dependencies;
    (void)snprintf(item.name, sizeof(item.name), "%s", name);
    if (maturity >= DAK_LAYER_MATURITY_IMPLEMENTED) {
        item.evidence.source_revision = UINT64_C(0x12345678);
        item.evidence.contract_version = 1U;
    }
    if (maturity >= DAK_LAYER_MATURITY_TESTED) {
        item.evidence.test_run_id = 101U;
        item.evidence.tests_passed = 1U;
    }
    if (maturity == DAK_LAYER_MATURITY_QUALIFIED) {
        item.evidence.qualification_run_id = 202U;
        item.evidence.qualification_passed = 1U;
        item.evidence.target_profile_id = 77U;
        item.evidence.target_kind = (flags & DAK_LAYER_FLAG_HARDWARE_BACKED) != 0U
            ? DAK_LAYER_TARGET_HARDWARE : DAK_LAYER_TARGET_EMULATOR;
    }
    return item;
}

static void test_exact_target_and_dependency(void)
{
    DakLayerRegistry registry;
    DakLayerDescriptor boot = layer(1U, "boot", DAK_LAYER_MATURITY_QUALIFIED,
        DAK_LAYER_FLAG_KERNEL | DAK_LAYER_FLAG_HARDWARE_BACKED, 0U);
    DakLayerDescriptor scheduler = layer(2U, "scheduler", DAK_LAYER_MATURITY_QUALIFIED,
        DAK_LAYER_FLAG_KERNEL | DAK_LAYER_FLAG_HARDWARE_BACKED, UINT64_C(1));
    dak_layer_registry_init(&registry);
    assert(dak_layer_registry_register(&registry, &scheduler) == DAK_LAYER_REGISTRY_OK);
    assert(dak_layer_registry_register(&registry, &boot) == DAK_LAYER_REGISTRY_OK);
    assert(dak_layer_registry_validate(&registry, NULL) == DAK_LAYER_REGISTRY_OK);
    assert(dak_layer_registry_supports(&registry, 2U, 77U, DAK_LAYER_TARGET_HARDWARE));
    assert(!dak_layer_registry_supports(&registry, 2U, 77U, DAK_LAYER_TARGET_EMULATOR));
    assert(!dak_layer_registry_supports(&registry, 2U, 78U, DAK_LAYER_TARGET_HARDWARE));
}

static void test_evidence_and_dependencies_fail_closed(void)
{
    DakLayerRegistry registry;
    DakLayerDescriptor item = layer(3U, "ipc", DAK_LAYER_MATURITY_TESTED, 0U, 0U);
    dak_layer_registry_init(&registry);
    item.evidence.tests_passed = 0U;
    assert(dak_layer_registry_register(&registry, &item) == DAK_LAYER_REGISTRY_EVIDENCE_MISSING);

    item = layer(4U, "app-sdk", DAK_LAYER_MATURITY_SPECIFIED,
                 DAK_LAYER_FLAG_USERSPACE, UINT64_C(1) << 4U);
    assert(dak_layer_registry_register(&registry, &item) == DAK_LAYER_REGISTRY_OK);
    assert(dak_layer_registry_validate(&registry, NULL) == DAK_LAYER_REGISTRY_DEPENDENCY_MISSING);
}

static void test_cycles_and_invalid_descriptors(void)
{
    DakLayerRegistry registry;
    DakLayerDescriptor first = layer(1U, "first", DAK_LAYER_MATURITY_SPECIFIED, 0U,
                                     UINT64_C(1) << 1U);
    DakLayerDescriptor second = layer(2U, "second", DAK_LAYER_MATURITY_SPECIFIED, 0U,
                                      UINT64_C(1));
    dak_layer_registry_init(&registry);
    assert(dak_layer_registry_register(&registry, &first) == DAK_LAYER_REGISTRY_OK);
    assert(dak_layer_registry_register(&registry, &second) == DAK_LAYER_REGISTRY_OK);
    assert(dak_layer_registry_validate(&registry, NULL) == DAK_LAYER_REGISTRY_DEPENDENCY_CYCLE);

    first = layer(0U, "bad-id", DAK_LAYER_MATURITY_SPECIFIED, 0U, 0U);
    assert(dak_layer_registry_register(&registry, &first) == DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR);
    first = layer(3U, "bad-flags", DAK_LAYER_MATURITY_SPECIFIED,
                  DAK_LAYER_FLAG_KERNEL | DAK_LAYER_FLAG_USERSPACE, 0U);
    assert(dak_layer_registry_register(&registry, &first) == DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR);
    assert(dak_layer_registry_register(NULL, &first) == DAK_LAYER_REGISTRY_INVALID_ARGUMENT);
}

static void test_hardware_cannot_be_qualified_by_emulator(void)
{
    DakLayerRegistry registry;
    DakLayerDescriptor item = layer(1U, "pci", DAK_LAYER_MATURITY_QUALIFIED,
        DAK_LAYER_FLAG_KERNEL | DAK_LAYER_FLAG_HARDWARE_BACKED, 0U);
    dak_layer_registry_init(&registry);
    item.evidence.target_kind = DAK_LAYER_TARGET_EMULATOR;
    assert(dak_layer_registry_register(&registry, &item) == DAK_LAYER_REGISTRY_TARGET_MISMATCH);
}

int main(void)
{
    test_exact_target_and_dependency();
    test_evidence_and_dependencies_fail_closed();
    test_cycles_and_invalid_descriptors();
    test_hardware_cannot_be_qualified_by_emulator();
    puts("DAK platform layer registry contracts passed.");
    return 0;
}
