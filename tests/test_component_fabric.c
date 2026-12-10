#include "dak/component_fabric.h"

#include <assert.h>
#include <stddef.h>

static void test_stable_dependency_order(void)
{
    static const char *desktop_dependencies[] = {"system-policy", "kernel-foundation"};
    static const char *policy_dependencies[] = {"contracts"};
    static const char *kernel_dependencies[] = {"contracts"};
    static const dak_component_descriptor components[] = {
        {"desktop-shell", desktop_dependencies, 2u},
        {"system-policy", policy_dependencies, 1u},
        {"kernel-foundation", kernel_dependencies, 1u},
        {"contracts", NULL, 0u}
    };
    const size_t expected[] = {3u, 1u, 2u, 0u};
    dak_component_plan plan;
    size_t index;

    assert(dak_component_fabric_build_plan(
        components,
        sizeof(components) / sizeof(components[0]),
        &plan
    ) == DAK_COMPONENT_FABRIC_OK);
    assert(plan.count == sizeof(expected) / sizeof(expected[0]));

    for (index = 0u; index < plan.count; ++index) {
        assert(plan.ordered_indices[index] == expected[index]);
    }
}

static void test_rejects_unknown_dependency(void)
{
    static const char *missing[] = {"not-registered"};
    static const dak_component_descriptor components[] = {
        {"host", missing, 1u}
    };
    dak_component_plan plan;

    assert(dak_component_fabric_build_plan(components, 1u, &plan) ==
           DAK_COMPONENT_FABRIC_UNKNOWN_DEPENDENCY);
}

static void test_rejects_dependency_cycle(void)
{
    static const char *a_dependencies[] = {"b"};
    static const char *b_dependencies[] = {"a"};
    static const dak_component_descriptor components[] = {
        {"a", a_dependencies, 1u},
        {"b", b_dependencies, 1u}
    };
    dak_component_plan plan;

    assert(dak_component_fabric_build_plan(components, 2u, &plan) ==
           DAK_COMPONENT_FABRIC_CYCLE);
    assert(plan.count == 0u);
}

static void test_rejects_duplicate_ids(void)
{
    static const dak_component_descriptor components[] = {
        {"same", NULL, 0u},
        {"same", NULL, 0u}
    };
    dak_component_plan plan;

    assert(dak_component_fabric_build_plan(components, 2u, &plan) ==
           DAK_COMPONENT_FABRIC_DUPLICATE_ID);
}

static void test_rejects_invalid_ids_and_duplicate_dependencies(void)
{
    static const dak_component_descriptor invalid_id[] = {
        {"Bad_ID", NULL, 0u}
    };
    static const char *duplicate_dependencies[] = {"base", "base"};
    static const dak_component_descriptor duplicate_dependency[] = {
        {"base", NULL, 0u},
        {"consumer", duplicate_dependencies, 2u}
    };
    dak_component_plan plan;

    assert(dak_component_fabric_build_plan(invalid_id, 1u, &plan) ==
           DAK_COMPONENT_FABRIC_INVALID_ID);
    assert(dak_component_fabric_build_plan(duplicate_dependency, 2u, &plan) ==
           DAK_COMPONENT_FABRIC_DUPLICATE_DEPENDENCY);
}

static void test_enforces_fixed_capacity(void)
{
    dak_component_descriptor too_many[DAK_COMPONENT_FABRIC_MAX_COMPONENTS + 1u];
    dak_component_plan plan;

    assert(dak_component_fabric_build_plan(
        too_many,
        DAK_COMPONENT_FABRIC_MAX_COMPONENTS + 1u,
        &plan
    ) == DAK_COMPONENT_FABRIC_LIMIT_EXCEEDED);
}

int main(void)
{
    test_stable_dependency_order();
    test_rejects_unknown_dependency();
    test_rejects_dependency_cycle();
    test_rejects_duplicate_ids();
    test_rejects_invalid_ids_and_duplicate_dependencies();
    test_enforces_fixed_capacity();
    return 0;
}
