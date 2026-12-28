#include "registry.h"

#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", \
                __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_initial_state(void) {
    dak_kernel_subsystem_registry registry;
    dak_kernel_subsystem_state state = DAK_KERNEL_SUBSYSTEM_FAILED;

    dak_kernel_subsystem_registry_init(&registry);
    CHECK(dak_kernel_subsystem_registry_count(
        &registry, DAK_KERNEL_SUBSYSTEM_DECLARED
    ) == DAK_KERNEL_SUBSYSTEM_COUNT);
    CHECK(dak_kernel_subsystem_registry_count(
        &registry, DAK_KERNEL_SUBSYSTEM_READY
    ) == 0u);
    CHECK(dak_kernel_subsystem_registry_get(
        &registry, DAK_KSUB_FIRMWARE_BOOT_ROM, &state
    ) == DAK_KERNEL_SUBSYSTEM_OK);
    CHECK(state == DAK_KERNEL_SUBSYSTEM_DECLARED);
    return 1;
}

static int test_transition_rules(void) {
    dak_kernel_subsystem_registry registry;
    dak_kernel_subsystem_state state = DAK_KERNEL_SUBSYSTEM_DECLARED;

    dak_kernel_subsystem_registry_init(&registry);
    CHECK(dak_kernel_subsystem_registry_transition(
        &registry, DAK_KSUB_TASK_SCHEDULER, DAK_KERNEL_SUBSYSTEM_READY
    ) == DAK_KERNEL_SUBSYSTEM_INVALID_TRANSITION);
    CHECK(dak_kernel_subsystem_registry_transition(
        &registry, DAK_KSUB_TASK_SCHEDULER, DAK_KERNEL_SUBSYSTEM_STARTING
    ) == DAK_KERNEL_SUBSYSTEM_OK);
    CHECK(dak_kernel_subsystem_registry_transition(
        &registry, DAK_KSUB_TASK_SCHEDULER, DAK_KERNEL_SUBSYSTEM_READY
    ) == DAK_KERNEL_SUBSYSTEM_OK);
    CHECK(dak_kernel_subsystem_registry_transition(
        &registry, DAK_KSUB_TASK_SCHEDULER, DAK_KERNEL_SUBSYSTEM_DEGRADED
    ) == DAK_KERNEL_SUBSYSTEM_OK);
    CHECK(dak_kernel_subsystem_registry_transition(
        &registry, DAK_KSUB_TASK_SCHEDULER, DAK_KERNEL_SUBSYSTEM_FAILED
    ) == DAK_KERNEL_SUBSYSTEM_OK);
    CHECK(dak_kernel_subsystem_registry_transition(
        &registry, DAK_KSUB_TASK_SCHEDULER, DAK_KERNEL_SUBSYSTEM_STARTING
    ) == DAK_KERNEL_SUBSYSTEM_OK);
    CHECK(dak_kernel_subsystem_registry_get(
        &registry, DAK_KSUB_TASK_SCHEDULER, &state
    ) == DAK_KERNEL_SUBSYSTEM_OK);
    CHECK(state == DAK_KERNEL_SUBSYSTEM_STARTING);
    CHECK(dak_kernel_subsystem_registry_count(
        &registry, DAK_KERNEL_SUBSYSTEM_STARTING
    ) == 1u);
    return 1;
}

static int test_invalid_inputs(void) {
    dak_kernel_subsystem_registry registry;
    dak_kernel_subsystem_state state;

    dak_kernel_subsystem_registry_init(&registry);
    CHECK(dak_kernel_subsystem_registry_transition(
        &registry, 0u, DAK_KERNEL_SUBSYSTEM_STARTING
    ) == DAK_KERNEL_SUBSYSTEM_INVALID_ID);
    CHECK(dak_kernel_subsystem_registry_transition(
        &registry, 56u, DAK_KERNEL_SUBSYSTEM_STARTING
    ) == DAK_KERNEL_SUBSYSTEM_INVALID_ID);
    CHECK(dak_kernel_subsystem_registry_transition(
        &registry, DAK_KSUB_UPDATE_EPOCH_SWITCH,
        (dak_kernel_subsystem_state)99
    ) == DAK_KERNEL_SUBSYSTEM_INVALID_STATE);
    CHECK(dak_kernel_subsystem_registry_get(
        &registry, DAK_KSUB_UPDATE_EPOCH_SWITCH, NULL
    ) == DAK_KERNEL_SUBSYSTEM_INVALID_ARGUMENT);
    CHECK(dak_kernel_subsystem_registry_get(
        NULL, DAK_KSUB_UPDATE_EPOCH_SWITCH, &state
    ) == DAK_KERNEL_SUBSYSTEM_INVALID_ARGUMENT);
    CHECK(dak_kernel_subsystem_registry_count(
        &registry, (dak_kernel_subsystem_state)99
    ) == 0u);
    return 1;
}

int main(void) {
    if (!test_initial_state()) return 1;
    if (!test_transition_rules()) return 1;
    if (!test_invalid_inputs()) return 1;
    puts("DAK kernel subsystem registry tests passed");
    return 0;
}
