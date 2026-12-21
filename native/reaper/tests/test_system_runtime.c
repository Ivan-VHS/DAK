#include "dak/reaper/system_runtime.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int verify_ok(void *context, const uint8_t *payload, size_t payload_bytes,
                     const uint8_t *signature, size_t signature_bytes) {
    (void)context;
    return payload != NULL && payload_bytes > 0U &&
           signature != NULL && signature_bytes == 1U && signature[0] == 0xA5U;
}

static void test_registry_and_authorization(void) {
    static const char *const ids[DAK_SYSTEM_OPERATION_COUNT] = {
        "111", "112", "113", "114", "115", "116", "117", "118", "119", "120",
        "121", "122", "123", "124", "125", "126", "127", "128", "129", "130"
    };
    assert(dak_system_operation_count() == 20U);
    for (size_t i = 0U; i < DAK_SYSTEM_OPERATION_COUNT; ++i) {
        const DakSystemOperation *operation = dak_system_operation_at(i);
        assert(operation != NULL);
        assert(strcmp(operation->id, ids[i]) == 0);
        assert(operation->operation[0] != '\0');
        assert(operation->boundary[0] != '\0');
    }
    assert(dak_system_operation_at(20U) == NULL);
    const DakSystemOperation *cron =
        dak_system_operation_find("SCHEDULER.CRON_SCHEDULE");
    assert(cron != NULL && strcmp(cron->id, "113") == 0);
    assert(dak_system_operation_find("999") == NULL);

    DakSystemAuthorization authorization = {0};
    DakSystemError error = {0};
    assert(dak_system_authorize(cron, DAK_SYSTEM_PROFILE_HOSTED,
        DAK_SYSTEM_EFFECT_SCHEDULE, DAK_SYSTEM_ADAPTER_SCHEDULER,
        &authorization, &error) == DAK_SYSTEM_OK);
    assert(authorization.authorized == 1);
    assert(authorization.dispatchable == 0);
    assert(authorization.maturity == DAK_SYSTEM_MATURITY_VALIDATORS_AVAILABLE);
    assert(dak_system_authorize(cron, DAK_SYSTEM_PROFILE_HOSTED, 0U,
        DAK_SYSTEM_ADAPTER_SCHEDULER, &authorization, &error)
        == DAK_SYSTEM_PERMISSION_DENIED);
    assert(dak_system_authorize(cron, DAK_SYSTEM_PROFILE_KERNEL,
        DAK_SYSTEM_EFFECT_SCHEDULE, DAK_SYSTEM_ADAPTER_SCHEDULER,
        &authorization, &error) == DAK_SYSTEM_PROFILE_DENIED);
    assert(dak_system_authorize(cron, DAK_SYSTEM_PROFILE_HOSTED,
        DAK_SYSTEM_EFFECT_SCHEDULE, 0U, &authorization, &error)
        == DAK_SYSTEM_ADAPTER_UNAVAILABLE);
    DakSystemOperation forged = *cron;
    assert(dak_system_authorize(&forged, DAK_SYSTEM_PROFILE_HOSTED,
        DAK_SYSTEM_EFFECT_SCHEDULE, DAK_SYSTEM_ADAPTER_SCHEDULER,
        &authorization, &error) == DAK_SYSTEM_INVALID_ARGUMENT);
    assert(dak_system_authorize(cron,
        DAK_SYSTEM_PROFILE_HOSTED | DAK_SYSTEM_PROFILE_SIMULATOR,
        DAK_SYSTEM_EFFECT_SCHEDULE, DAK_SYSTEM_ADAPTER_SCHEDULER,
        &authorization, &error) == DAK_SYSTEM_INVALID_ARGUMENT);
    assert(dak_system_authorize(NULL, DAK_SYSTEM_PROFILE_HOSTED, 0U, 0U,
        &authorization, &error) == DAK_SYSTEM_INVALID_ARGUMENT);
}

static void test_cron_validation(void) {
    DakSystemError error = {0};
    assert(dak_system_cron_validate("*/5 0-23/2 1,15 * 0,7", &error)
           == DAK_SYSTEM_OK);
    assert(dak_system_cron_validate("0 0 1 1 1", &error) == DAK_SYSTEM_OK);
    assert(dak_system_cron_validate("60 * * * *", &error)
           == DAK_SYSTEM_INVALID_FORMAT);
    assert(dak_system_cron_validate("*/0 * * * *", &error)
           == DAK_SYSTEM_INVALID_FORMAT);
    assert(dak_system_cron_validate("1-31/31 * * * *", &error)
           == DAK_SYSTEM_OK);
    assert(dak_system_cron_validate("1-31/32 * * * *", &error)
           == DAK_SYSTEM_INVALID_FORMAT);
    assert(dak_system_cron_validate("* * * *", &error)
           == DAK_SYSTEM_INVALID_FORMAT);
    assert(dak_system_cron_validate("* * * * * extra", &error)
           == DAK_SYSTEM_INVALID_FORMAT);
}

static void test_dependency_order_and_cycles(void) {
    const uint8_t graph[] = {
        0,0,0,0,
        0,0,0,0,
        1,1,0,0,
        0,0,1,0
    };
    size_t order[4] = { 99U, 99U, 99U, 99U };
    DakSystemError error = {0};
    assert(dak_system_dependency_order(4U, graph, sizeof graph,
        order, 4U, &error) == DAK_SYSTEM_OK);
    assert(order[0] == 0U && order[1] == 1U &&
           order[2] == 2U && order[3] == 3U);

    const uint8_t cycle[] = { 0,1,1,0 };
    size_t cycle_order[2] = { 77U, 77U };
    assert(dak_system_dependency_order(2U, cycle, sizeof cycle,
        cycle_order, 2U, &error) == DAK_SYSTEM_DEPENDENCY_CYCLE);
    assert(cycle_order[0] == 77U && cycle_order[1] == 77U);
    assert(dak_system_dependency_order(4U, graph, 3U,
        order, 4U, &error) == DAK_SYSTEM_CAPACITY);
}

static void test_bounded_log_ring(void) {
    DakSystemLogRecord storage[3];
    DakSystemLogRing ring;
    DakSystemLogRecord input = {0}, output = {0};
    DakSystemError error = {0};
    assert(dak_system_log_ring_init(&ring, storage, 3U, &error) == DAK_SYSTEM_OK);
    assert(dak_system_log_ring_pop(&ring, &output, &error) == DAK_SYSTEM_QUEUE_EMPTY);
    input.timestamp_ns = 42U;
    input.priority = 4U;
    input.length = 4U;
    memcpy(input.message, "boot", 4U);
    assert(dak_system_log_ring_push(&ring, &input, &error) == DAK_SYSTEM_OK);
    input.timestamp_ns = 43U;
    assert(dak_system_log_ring_push(&ring, &input, &error) == DAK_SYSTEM_OK);
    assert(dak_system_log_ring_push(&ring, &input, &error) == DAK_SYSTEM_QUEUE_FULL);
    assert(dak_system_log_ring_pop(&ring, &output, &error) == DAK_SYSTEM_OK);
    assert(output.timestamp_ns == 42U);
    assert(output.length == 4U && strcmp(output.message, "boot") == 0);
    assert(dak_system_log_ring_pop(&ring, &output, &error) == DAK_SYSTEM_OK);
    assert(output.timestamp_ns == 43U);
    input.timestamp_ns = 44U;
    assert(dak_system_log_ring_push(&ring, &input, &error) == DAK_SYSTEM_OK);
    assert(dak_system_log_ring_pop(&ring, &output, &error) == DAK_SYSTEM_OK);
    assert(output.timestamp_ns == 44U);
}

static void test_acpi_table_validation(void) {
    uint8_t table[DAK_SYSTEM_ACPI_HEADER_SIZE] = {0};
    size_t bytes = 0U;
    DakSystemError error = {0};
    memcpy(table, "TEST", 4U);
    table[4] = (uint8_t)sizeof table;
    table[5] = table[6] = table[7] = 0U;
    uint8_t sum = 0U;
    for (size_t i = 0U; i < sizeof table; ++i)
        if (i != 9U) sum = (uint8_t)(sum + table[i]);
    table[9] = (uint8_t)(0U - sum);
    assert(dak_system_acpi_table_validate(table, sizeof table, 4096U,
        &bytes, &error) == DAK_SYSTEM_OK);
    assert(bytes == sizeof table);
    table[10] = 1U;
    assert(dak_system_acpi_table_validate(table, sizeof table, 4096U,
        &bytes, &error) == DAK_SYSTEM_CHECKSUM_INVALID);
    table[4] = 0U;
    assert(dak_system_acpi_table_validate(table, sizeof table, 4096U,
        &bytes, &error) == DAK_SYSTEM_OUT_OF_RANGE);
}

static void test_firmware_and_package_verification(void) {
    const uint8_t image[] = { 1U, 2U, 3U };
    const uint8_t signature[] = { 0xA5U };
    DakSystemError error = {0};
    assert(dak_system_firmware_verify(image, sizeof image, 16U,
        signature, sizeof signature, verify_ok, NULL, &error) == DAK_SYSTEM_OK);
    assert(dak_system_firmware_verify(image, sizeof image, 2U,
        signature, sizeof signature, verify_ok, NULL, &error) == DAK_SYSTEM_OUT_OF_RANGE);

    const uint8_t manifest_bytes[] = "{}";
    DakSystemPackageManifest manifest = {
        "dak.runtime", "1.2.3",
        "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef",
        manifest_bytes, sizeof manifest_bytes - 1U, signature, sizeof signature, 1U, 1U
    };
    assert(dak_system_package_manifest_validate(
        &manifest, verify_ok, NULL, &error) == DAK_SYSTEM_OK);
    manifest.name = "../runtime";
    assert(dak_system_package_manifest_validate(
        &manifest, verify_ok, NULL, &error) == DAK_SYSTEM_INVALID_FORMAT);
    manifest.name = "runtime";
    manifest.rollback_protection = 0U;
    assert(dak_system_package_manifest_validate(
        &manifest, verify_ok, NULL, &error) == DAK_SYSTEM_PERMISSION_DENIED);
}

static void test_tensor_shape_validation(void) {
    DakSystemTensor left = { 2U, 3U, 12U, DAK_SYSTEM_TENSOR_F16 };
    DakSystemTensor right = { 3U, 4U, 24U, DAK_SYSTEM_TENSOR_F16 };
    DakSystemTensor output = { 2U, 4U, 16U, DAK_SYSTEM_TENSOR_F16 };
    size_t output_bytes = 0U;
    DakSystemError error = {0};
    assert(dak_system_tensor_matmul_validate(
        &left, &right, &output, &output_bytes, &error) == DAK_SYSTEM_OK);
    assert(output_bytes == 16U);
    right.rows = 5U;
    assert(dak_system_tensor_matmul_validate(
        &left, &right, &output, &output_bytes, &error)
        == DAK_SYSTEM_DIMENSION_MISMATCH);
    right.rows = 3U;
    output.storage_bytes = 2U;
    assert(dak_system_tensor_matmul_validate(
        &left, &right, &output, &output_bytes, &error) == DAK_SYSTEM_CAPACITY);
}

static void test_container_and_vm_policy_validation(void) {
    DakSystemContainerPolicy policy = {
        1U, 1U, 1U, 0U, 1U, 1U, 1U, 0U,
        UINT64_C(268435456), 10000U, 64U
    };
    DakSystemError error = {0};
    assert(dak_system_container_policy_validate(&policy, &error) == DAK_SYSTEM_OK);
    policy.network_allowed = 1U;
    assert(dak_system_container_policy_validate(&policy, &error)
           == DAK_SYSTEM_PERMISSION_DENIED);
    policy.network_namespace = 1U;
    assert(dak_system_container_policy_validate(&policy, &error) == DAK_SYSTEM_OK);

    DakSystemVmProfile vm = {
        "x86_64", UINT64_C(1073741824), 4096U, 4U, 1U, 0U, 0U
    };
    assert(dak_system_vm_profile_validate(&vm, &error) == DAK_SYSTEM_OK);
    vm.device_passthrough = 1U;
    assert(dak_system_vm_profile_validate(&vm, &error)
           == DAK_SYSTEM_PERMISSION_DENIED);
    vm.iommu_available = 1U;
    assert(dak_system_vm_profile_validate(&vm, &error) == DAK_SYSTEM_OK);
    vm.page_size_bytes = 16384U;
    assert(dak_system_vm_profile_validate(&vm, &error) == DAK_SYSTEM_OK);
    vm.page_size_bytes = 3000U;
    assert(dak_system_vm_profile_validate(&vm, &error) == DAK_SYSTEM_OUT_OF_RANGE);
}

static void test_cross_target_validation(void) {
    DakSystemError error = {0};
    assert(dak_system_target_validate("x86_64-unknown-dak",
        "clang-native", "dak-sysroot", &error) == DAK_SYSTEM_OK);
    assert(dak_system_target_validate("e2k-unknown-linux-gnu",
        "e2k-elf", "e2k-sysroot", &error) == DAK_SYSTEM_OK);
    assert(dak_system_target_validate("../../bin/cc",
        "clang", "sysroot", &error) == DAK_SYSTEM_INVALID_FORMAT);
    assert(strcmp(dak_system_status_name(DAK_SYSTEM_SIGNATURE_INVALID),
        "signature_invalid") == 0);
}

int main(void) {
    test_registry_and_authorization();
    test_cron_validation();
    test_dependency_order_and_cycles();
    test_bounded_log_ring();
    test_acpi_table_validation();
    test_firmware_and_package_verification();
    test_tensor_shape_validation();
    test_container_and_vm_policy_validation();
    test_cross_target_validation();
    puts("system runtime contracts and safety primitives passed");
    return 0;
}
