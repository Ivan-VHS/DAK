#include "platform_support.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static dak_support_request_v1 make_request(uint32_t architecture, uint32_t maturity) {
    dak_support_request_v1 request;
    memset(&request, 0, sizeof(request));
    request.struct_size = (uint32_t)sizeof(request);
    request.version = DAK_PLATFORM_SUPPORT_VERSION;
    request.architecture = architecture;
    request.minimum_maturity = maturity;
    return request;
}

static dak_support_evidence_v1 make_evidence(uint32_t architecture, uint32_t maturity) {
    dak_support_evidence_v1 evidence;
    memset(&evidence, 0, sizeof(evidence));
    evidence.struct_size = (uint32_t)sizeof(evidence);
    evidence.version = DAK_PLATFORM_SUPPORT_VERSION;
    evidence.architecture = architecture;
    evidence.maturity = maturity;
    evidence.abi_version = 1u;
    evidence.evidence_flags = dak_support_required_evidence_flags_v1(maturity);
    return evidence;
}

static int test_registry_is_complete_and_has_stable_identity(void) {
    CHECK(dak_component_count_v1() >= 40u);
    CHECK(dak_component_count_v1() <= DAK_PLATFORM_SUPPORT_MAX_COMPONENTS);
    CHECK(dak_component_spec_at_v1(dak_component_count_v1()) == NULL);
    CHECK(dak_component_spec_at_v1(0u) != NULL);
    CHECK(dak_component_spec_find_v1(DAK_COMPONENT_BOOTLOADER) != NULL);
    CHECK(dak_component_spec_find_v1(UINT32_C(0xFFFFFFFF)) == NULL);

    for (size_t i = 0u; i < dak_component_count_v1(); ++i) {
        const dak_component_spec_v1 *first = dak_component_spec_at_v1(i);
        CHECK(first != NULL);
        CHECK(first->id != 0u);
        CHECK(first->name != NULL && first->name[0] != '\0');
        CHECK(first->primary_language != DAK_LANGUAGE_NONE);
        CHECK(first->contract_version == 1u);
        for (size_t j = i + 1u; j < dak_component_count_v1(); ++j) {
            const dak_component_spec_v1 *second = dak_component_spec_at_v1(j);
            CHECK(second != NULL);
            CHECK(first->id != second->id);
        }
    }
    return 1;
}

static int test_requested_language_ownership_is_encoded(void) {
    CHECK(dak_component_language_allowed_v1(DAK_COMPONENT_BOOTLOADER, DAK_LANGUAGE_ASSEMBLY));
    CHECK(dak_component_language_allowed_v1(DAK_COMPONENT_BOOTLOADER, DAK_LANGUAGE_C));
    CHECK(dak_component_language_allowed_v1(DAK_COMPONENT_MONOLITHIC_KERNEL, DAK_LANGUAGE_REAPER));
    CHECK(dak_component_language_allowed_v1(DAK_COMPONENT_MONOLITHIC_KERNEL, DAK_LANGUAGE_C11));
    CHECK(dak_component_language_allowed_v1(DAK_COMPONENT_COMPOSITOR, DAK_LANGUAGE_RUST));
    CHECK(dak_component_language_allowed_v1(DAK_COMPONENT_COMPOSITOR, DAK_LANGUAGE_CPP));
    CHECK(dak_component_language_allowed_v1(DAK_COMPONENT_MORA_SHELL, DAK_LANGUAGE_REAPER));
    CHECK(dak_component_language_allowed_v1(DAK_COMPONENT_MORA_SHELL, DAK_LANGUAGE_TYPESCRIPT));
    CHECK(dak_component_language_allowed_v1(DAK_COMPONENT_UI_AUTOMATION, DAK_LANGUAGE_PYTHON));
    CHECK(!dak_component_language_allowed_v1(DAK_COMPONENT_BOOTLOADER, DAK_LANGUAGE_PYTHON));
    CHECK(!dak_component_language_allowed_v1(UINT32_MAX, DAK_LANGUAGE_C));
    CHECK(strcmp(dak_language_name_v1(DAK_LANGUAGE_REAPER), "Reaper") == 0);
    CHECK(strcmp(dak_architecture_name_v1(DAK_ARCH_X86_64), "x86_64") == 0);
    return 1;
}

static int test_support_is_denied_without_native_evidence(void) {
    dak_support_request_v1 request = make_request(DAK_ARCH_X86_64, DAK_MATURITY_NATIVE_IMPLEMENTED);
    dak_support_evidence_v1 evidence = make_evidence(DAK_ARCH_X86_64, DAK_MATURITY_HOST_TESTED);
    dak_support_result_v1 result;

    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_SCHEDULER, &request, &evidence, &result
    ) == DAK_SUPPORT_MATURITY_INSUFFICIENT);
    CHECK(result.available == 0u);
    CHECK(strcmp(dak_support_status_name_v1(result.status), "maturity insufficient") == 0);
    return 1;
}

static int test_native_path_requires_matching_target_and_evidence(void) {
    dak_support_request_v1 request = make_request(DAK_ARCH_X86_64, DAK_MATURITY_NATIVE_IMPLEMENTED);
    dak_support_evidence_v1 evidence = make_evidence(DAK_ARCH_X86_64, DAK_MATURITY_NATIVE_IMPLEMENTED);
    dak_support_result_v1 result;

    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_MEMORY_MANAGER, &request, &evidence, &result
    ) == DAK_SUPPORT_AVAILABLE);
    CHECK(result.available == 1u);

    evidence.evidence_flags &= ~(uint32_t)DAK_EVIDENCE_NATIVE_PATH_ACTIVE;
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_MEMORY_MANAGER, &request, &evidence, &result
    ) == DAK_SUPPORT_EVIDENCE_INCOMPLETE);
    CHECK((result.missing_evidence_flags & DAK_EVIDENCE_NATIVE_PATH_ACTIVE) != 0u);
    return 1;
}

static int test_qemu_and_hardware_levels_have_distinct_gates(void) {
    dak_support_request_v1 request = make_request(DAK_ARCH_X86_64, DAK_MATURITY_QEMU_VERIFIED);
    dak_support_evidence_v1 evidence = make_evidence(DAK_ARCH_X86_64, DAK_MATURITY_QEMU_VERIFIED);
    dak_support_result_v1 result;

    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_BOOTLOADER, &request, &evidence, &result
    ) == DAK_SUPPORT_AVAILABLE);

    request.minimum_maturity = DAK_MATURITY_HARDWARE_QUALIFIED;
    evidence.maturity = DAK_MATURITY_HARDWARE_QUALIFIED;
    evidence.evidence_flags = dak_support_required_evidence_flags_v1(DAK_MATURITY_HARDWARE_QUALIFIED);
    evidence.evidence_flags &= ~(uint32_t)DAK_EVIDENCE_HARDWARE_MATRIX_PASSED;
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_BOOTLOADER, &request, &evidence, &result
    ) == DAK_SUPPORT_EVIDENCE_INCOMPLETE);
    CHECK((result.missing_evidence_flags & DAK_EVIDENCE_HARDWARE_MATRIX_PASSED) != 0u);
    return 1;
}

static int test_cpu_and_device_requirements_fail_closed(void) {
    dak_support_request_v1 request = make_request(DAK_ARCH_X86_64, DAK_MATURITY_SPECIFIED);
    dak_support_evidence_v1 evidence = make_evidence(DAK_ARCH_X86_64, DAK_MATURITY_SPECIFIED);
    dak_support_result_v1 result;

    request.required_cpu_features = UINT64_C(0x5);
    request.required_device_features = UINT64_C(0xA);
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_GRAPHICS_RENDERER, &request, &evidence, &result
    ) == DAK_SUPPORT_CPU_FEATURE_MISSING);
    CHECK(result.missing_cpu_features == UINT64_C(0x5));

    evidence.cpu_features = UINT64_C(0x5);
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_GRAPHICS_RENDERER, &request, &evidence, &result
    ) == DAK_SUPPORT_DEVICE_FEATURE_MISSING);
    CHECK(result.missing_device_features == UINT64_C(0xA));

    evidence.device_features = UINT64_C(0xA);
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_GRAPHICS_RENDERER, &request, &evidence, &result
    ) == DAK_SUPPORT_AVAILABLE);
    return 1;
}

static int test_architecture_and_abi_boundaries(void) {
    dak_support_request_v1 request = make_request(DAK_ARCH_AARCH64, DAK_MATURITY_SPECIFIED);
    dak_support_evidence_v1 evidence = make_evidence(DAK_ARCH_AARCH64, DAK_MATURITY_SPECIFIED);
    dak_support_result_v1 result;

    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_BOOTLOADER, &request, &evidence, &result
    ) == DAK_SUPPORT_ARCHITECTURE_UNSUPPORTED);

    request.architecture = DAK_ARCH_X86_64;
    evidence.architecture = DAK_ARCH_E2K;
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_HAL, &request, &evidence, &result
    ) == DAK_SUPPORT_ARCHITECTURE_MISMATCH);

    evidence.architecture = DAK_ARCH_X86_64;
    evidence.abi_version = 0u;
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_HAL, &request, &evidence, &result
    ) == DAK_SUPPORT_ABI_MISMATCH);
    return 1;
}

static int test_invalid_inputs_and_unknown_components_are_rejected(void) {
    dak_support_request_v1 request = make_request(DAK_ARCH_X86_64, DAK_MATURITY_SPECIFIED);
    dak_support_evidence_v1 evidence = make_evidence(DAK_ARCH_X86_64, DAK_MATURITY_SPECIFIED);
    dak_support_result_v1 result;

    CHECK(dak_component_support_evaluate_v1(
        UINT32_MAX, &request, &evidence, &result
    ) == DAK_SUPPORT_UNKNOWN_COMPONENT);
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_BOOTLOADER, NULL, &evidence, &result
    ) == DAK_SUPPORT_INVALID_ARGUMENT);

    request.reserved[0] = 1u;
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_BOOTLOADER, &request, &evidence, &result
    ) == DAK_SUPPORT_INVALID_ARGUMENT);

    request = make_request(DAK_ARCH_X86_64, DAK_MATURITY_SPECIFIED);
    evidence.evidence_flags |= UINT32_C(1) << 30;
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_BOOTLOADER, &request, &evidence, &result
    ) == DAK_SUPPORT_INVALID_ARGUMENT);
    CHECK(dak_component_support_evaluate_v1(
        DAK_COMPONENT_BOOTLOADER, &request, &evidence, NULL
    ) == DAK_SUPPORT_INVALID_ARGUMENT);
    return 1;
}

int main(void) {
    if (!test_registry_is_complete_and_has_stable_identity() ||
        !test_requested_language_ownership_is_encoded() ||
        !test_support_is_denied_without_native_evidence() ||
        !test_native_path_requires_matching_target_and_evidence() ||
        !test_qemu_and_hardware_levels_have_distinct_gates() ||
        !test_cpu_and_device_requirements_fail_closed() ||
        !test_architecture_and_abi_boundaries() ||
        !test_invalid_inputs_and_unknown_components_are_rejected()) {
        return 1;
    }

    puts("Duck platform support tests passed");
    return 0;
}
