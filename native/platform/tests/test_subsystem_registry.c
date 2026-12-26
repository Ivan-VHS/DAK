#include "duck/subsystem_registry.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static int test_default_catalog(void)
{
    const duck_subsystem_registry *registry = duck_subsystem_registry_default();
    size_t index;

    CHECK(registry != NULL);
    CHECK(registry->abi_version == DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION);
    CHECK(registry->count == 44u);
    CHECK(duck_subsystem_registry_validate(registry) == DUCK_SUBSYSTEM_OK);
    CHECK(duck_subsystem_catalog_count == registry->count);
    CHECK(duck_subsystem_find(registry, "bootloader") != NULL);
    CHECK(duck_subsystem_find(registry, "desktop_shell_mora") != NULL);
    CHECK(duck_subsystem_find(registry, "not_a_real_subsystem") == NULL);

    for (index = 0u; index < registry->count; ++index) {
        CHECK(registry->records[index].maturity == DUCK_MATURITY_SPECIFIED);
        CHECK(registry->records[index].evidence == DUCK_EVIDENCE_NONE);
    }
    CHECK(!duck_subsystem_can_advertise(
        registry, "bootloader", DUCK_MATURITY_SPECIFIED, DUCK_EVIDENCE_NONE));
    CHECK(!duck_subsystem_can_advertise(
        registry, "desktop_shell_mora", DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_QEMU));
    return 0;
}

static int test_user_space_evidence_gate(void)
{
    const duck_subsystem_descriptor records[] = {
        {"base_service", "Base service", UINT64_C(0),
         DUCK_SUBSYSTEM_FLAG_USER_SPACE, DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_QEMU, 0u},
        {"file_manager", "File manager", UINT64_C(1),
         DUCK_SUBSYSTEM_FLAG_USER_SPACE, DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_QEMU, 0u}
    };
    const duck_subsystem_registry registry = {
        records, 2u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };

    CHECK(duck_subsystem_registry_validate(&registry) == DUCK_SUBSYSTEM_OK);
    CHECK(duck_subsystem_can_advertise(
        &registry, "file_manager", DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_QEMU));
    return 0;
}

static int test_dependency_blocks_false_claim(void)
{
    const duck_subsystem_descriptor records[] = {
        {"base_service", "Base service", UINT64_C(0),
         DUCK_SUBSYSTEM_FLAG_USER_SPACE, DUCK_MATURITY_SPECIFIED, DUCK_EVIDENCE_NONE, 0u},
        {"file_manager", "File manager", UINT64_C(1),
         DUCK_SUBSYSTEM_FLAG_USER_SPACE, DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_QEMU, 0u}
    };
    const duck_subsystem_registry registry = {
        records, 2u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };

    CHECK(duck_subsystem_registry_validate(&registry) == DUCK_SUBSYSTEM_OK);
    CHECK(!duck_subsystem_can_advertise(
        &registry, "file_manager", DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_QEMU));
    return 0;
}

static int test_privileged_and_hardware_floors(void)
{
    const duck_subsystem_descriptor privileged_records[] = {
        {"syscall_gate", "System call gate", UINT64_C(0),
         DUCK_SUBSYSTEM_FLAG_PRIVILEGED, DUCK_MATURITY_IMPLEMENTED, DUCK_EVIDENCE_SOURCE, 0u}
    };
    const duck_subsystem_registry privileged_registry = {
        privileged_records, 1u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };
    const duck_subsystem_descriptor qemu_hardware_records[] = {
        {"nvme", "NVMe controller", UINT64_C(0),
         DUCK_SUBSYSTEM_FLAG_HARDWARE_BOUND, DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_QEMU, 0u}
    };
    const duck_subsystem_registry qemu_hardware_registry = {
        qemu_hardware_records, 1u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };
    const duck_subsystem_descriptor verified_hardware_records[] = {
        {"nvme", "NVMe controller", UINT64_C(0),
         DUCK_SUBSYSTEM_FLAG_HARDWARE_BOUND, DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_HARDWARE, 0u}
    };
    const duck_subsystem_registry verified_hardware_registry = {
        verified_hardware_records, 1u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };

    CHECK(duck_subsystem_registry_validate(&privileged_registry) == DUCK_SUBSYSTEM_OK);
    CHECK(!duck_subsystem_can_advertise(
        &privileged_registry, "syscall_gate", DUCK_MATURITY_SPECIFIED, DUCK_EVIDENCE_NONE));
    CHECK(duck_subsystem_registry_validate(&qemu_hardware_registry) == DUCK_SUBSYSTEM_OK);
    CHECK(!duck_subsystem_can_advertise(
        &qemu_hardware_registry, "nvme", DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_QEMU));
    CHECK(duck_subsystem_registry_validate(&verified_hardware_registry) == DUCK_SUBSYSTEM_OK);
    CHECK(duck_subsystem_can_advertise(
        &verified_hardware_registry, "nvme", DUCK_MATURITY_INTEGRATED, DUCK_EVIDENCE_HARDWARE));
    return 0;
}

static int test_invalid_registries(void)
{
    const duck_subsystem_descriptor duplicate_records[] = {
        {"same", "One", UINT64_C(0), 0u, DUCK_MATURITY_SPECIFIED, DUCK_EVIDENCE_NONE, 0u},
        {"same", "Two", UINT64_C(0), 0u, DUCK_MATURITY_SPECIFIED, DUCK_EVIDENCE_NONE, 0u}
    };
    const duck_subsystem_registry duplicate_registry = {
        duplicate_records, 2u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };
    const duck_subsystem_descriptor cycle_records[] = {
        {"alpha", "Alpha", UINT64_C(2), 0u, DUCK_MATURITY_SPECIFIED, DUCK_EVIDENCE_NONE, 0u},
        {"beta", "Beta", UINT64_C(1), 0u, DUCK_MATURITY_SPECIFIED, DUCK_EVIDENCE_NONE, 0u}
    };
    const duck_subsystem_registry cycle_registry = {
        cycle_records, 2u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };
    const duck_subsystem_descriptor bad_dependency_records[] = {
        {"alpha", "Alpha", UINT64_C(2), 0u, DUCK_MATURITY_SPECIFIED, DUCK_EVIDENCE_NONE, 0u}
    };
    const duck_subsystem_registry bad_dependency_registry = {
        bad_dependency_records, 1u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };
    const duck_subsystem_descriptor bad_id_records[] = {
        {"Bad-ID", "Bad ID", UINT64_C(0), 0u, DUCK_MATURITY_SPECIFIED, DUCK_EVIDENCE_NONE, 0u}
    };
    const duck_subsystem_registry bad_id_registry = {
        bad_id_records, 1u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };
    const duck_subsystem_descriptor bad_evidence_records[] = {
        {"candidate", "Candidate", UINT64_C(0), 0u, DUCK_MATURITY_TESTED, DUCK_EVIDENCE_SOURCE, 0u}
    };
    const duck_subsystem_registry bad_evidence_registry = {
        bad_evidence_records, 1u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION
    };
    const duck_subsystem_registry bad_abi_registry = {
        duplicate_records, 1u, DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION + 1u
    };

    CHECK(duck_subsystem_registry_validate(&duplicate_registry) == DUCK_SUBSYSTEM_DUPLICATE_ID);
    CHECK(duck_subsystem_registry_validate(&cycle_registry) == DUCK_SUBSYSTEM_DEPENDENCY_CYCLE);
    CHECK(duck_subsystem_registry_validate(&bad_dependency_registry) == DUCK_SUBSYSTEM_INVALID_DEPENDENCY);
    CHECK(duck_subsystem_registry_validate(&bad_id_registry) == DUCK_SUBSYSTEM_INVALID_ID);
    CHECK(duck_subsystem_registry_validate(&bad_evidence_registry) == DUCK_SUBSYSTEM_INVALID_EVIDENCE);
    CHECK(duck_subsystem_registry_validate(&bad_abi_registry) == DUCK_SUBSYSTEM_INVALID_REGISTRY);
    CHECK(duck_subsystem_registry_validate(NULL) == DUCK_SUBSYSTEM_INVALID_ARGUMENT);
    CHECK(strcmp(duck_subsystem_maturity_name(DUCK_MATURITY_INTEGRATED), "integrated") == 0);
    CHECK(strcmp(duck_subsystem_evidence_name(DUCK_EVIDENCE_HARDWARE), "hardware") == 0);
    return 0;
}

int main(void)
{
    CHECK(test_default_catalog() == 0);
    CHECK(test_user_space_evidence_gate() == 0);
    CHECK(test_dependency_blocks_false_claim() == 0);
    CHECK(test_privileged_and_hardware_floors() == 0);
    CHECK(test_invalid_registries() == 0);
    (void)puts("Duck subsystem registry contracts: PASS");
    return 0;
}
