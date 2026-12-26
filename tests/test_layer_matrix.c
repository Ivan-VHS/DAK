#include "layer_matrix.h"

#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

static int test_catalogue_is_complete_and_stable(void) {
    CHECK(dak_layer_matrix_count() == 19u);

    for (uint32_t raw_id = (uint32_t)DAK_LAYER_BOOTLOADER;
         raw_id <= (uint32_t)DAK_LAYER_AI_INFRASTRUCTURE; ++raw_id) {
        const dak_layer_profile_v1 *profile = dak_layer_matrix_get((dak_layer_id)raw_id);
        CHECK(profile != NULL);
        CHECK(profile->struct_size == sizeof(*profile));
        CHECK(profile->version == DAK_LAYER_MATRIX_VERSION);
        CHECK(profile->name != NULL && profile->name[0] != '\0');
        CHECK(profile->primary_count >= 1u);
        CHECK(profile->primary_count <= DAK_LAYER_LANGUAGE_CAPACITY);
        CHECK(profile->additional_count >= 1u);
        CHECK(profile->additional_count <= DAK_LAYER_LANGUAGE_CAPACITY);
        CHECK(profile->integration_gate_mask == DAK_LAYER_INTEGRATION_GATE_MASK);
        CHECK(profile->target_gate_mask == DAK_LAYER_TARGET_GATE_MASK);

        for (uint8_t index = 0u; index < profile->primary_count; ++index) {
            CHECK(dak_layer_language_name(profile->primary[index])[0] != '\0');
            CHECK(profile->primary[index] != DAK_LAYER_LANG_NONE);
        }
        for (uint8_t index = 0u; index < profile->additional_count; ++index) {
            CHECK(dak_layer_language_name(profile->additional[index])[0] != '\0');
            CHECK(profile->additional[index] != DAK_LAYER_LANG_NONE);
        }
    }

    CHECK(dak_layer_matrix_get((dak_layer_id)0) == NULL);
    CHECK(dak_layer_matrix_get((dak_layer_id)20) == NULL);
    return 1;
}

static int test_requested_language_assignments(void) {
    const dak_layer_profile_v1 *profile;

    profile = dak_layer_matrix_get(DAK_LAYER_BOOTLOADER);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_ASSEMBLY);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_C);

    profile = dak_layer_matrix_get(DAK_LAYER_CPU_MODES_CONTEXT);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_ASSEMBLY);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_MONOLITHIC_KERNEL);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_REAPER);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_C11);

    profile = dak_layer_matrix_get(DAK_LAYER_BUS_STORAGE);
    CHECK(profile->primary_count == 2u);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C11);
    CHECK(profile->primary[1] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_GPU_DRIVERS);
    CHECK(profile->primary_count == 2u);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_C);
    CHECK(profile->primary[1] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_ASSEMBLY);

    profile = dak_layer_matrix_get(DAK_LAYER_SYSTEM_UTILITIES);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_PYTYLIKI);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_REAPER);

    profile = dak_layer_matrix_get(DAK_LAYER_AI_INFRASTRUCTURE);
    CHECK(profile->primary_count == 2u);
    CHECK(profile->primary[0] == DAK_LAYER_LANG_CPP);
    CHECK(profile->primary[1] == DAK_LAYER_LANG_RUST);
    CHECK(profile->additional[0] == DAK_LAYER_LANG_PYTHON);

    CHECK(dak_layer_language_name(DAK_LAYER_LANG_REAPER)[0] == 'R');
    CHECK(dak_layer_language_name(DAK_LAYER_LANG_PYTYLIKI)[0] == 'P');
    return 1;
}

static int test_evidence_gates_do_not_promote_on_source_alone(void) {
    dak_layer_assessment_v1 result;
    const uint32_t contract_evidence = DAK_LAYER_EVIDENCE_SOURCE |
        DAK_LAYER_EVIDENCE_CONTRACT | DAK_LAYER_EVIDENCE_BUILD |
        DAK_LAYER_EVIDENCE_TEST;
    const uint32_t integration_evidence = contract_evidence |
        DAK_LAYER_EVIDENCE_ABI | DAK_LAYER_EVIDENCE_SAFETY;
    const uint32_t target_evidence = integration_evidence |
        DAK_LAYER_EVIDENCE_TARGET;

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER, 0u, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_SPECIFIED);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER,
        DAK_LAYER_EVIDENCE_SOURCE, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_SOURCE_PRESENT);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER,
        contract_evidence, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_CONTRACT_TESTED);
    CHECK(result.missing_integration_evidence ==
        (DAK_LAYER_EVIDENCE_ABI | DAK_LAYER_EVIDENCE_SAFETY));

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER,
        integration_evidence, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_INTEGRATED);
    CHECK(result.missing_target_evidence == DAK_LAYER_EVIDENCE_TARGET);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_SCHEDULER,
        target_evidence, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_TARGET_TESTED);
    return 1;
}

static int test_hardware_qualification_is_layer_specific(void) {
    dak_layer_assessment_v1 result;
    const uint32_t target_evidence = DAK_LAYER_INTEGRATION_GATE_MASK |
        DAK_LAYER_EVIDENCE_TARGET;

    CHECK(dak_layer_matrix_assess(DAK_LAYER_BUS_STORAGE,
        target_evidence, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_TARGET_TESTED);
    CHECK(result.missing_hardware_evidence == DAK_LAYER_EVIDENCE_HARDWARE);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_BUS_STORAGE,
        target_evidence | DAK_LAYER_EVIDENCE_HARDWARE, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_HARDWARE_QUALIFIED);
    CHECK(result.missing_hardware_evidence == 0u);

    CHECK(dak_layer_matrix_assess(DAK_LAYER_MORA_DESKTOP,
        target_evidence | DAK_LAYER_EVIDENCE_HARDWARE, &result) == DAK_LAYER_MATRIX_OK);
    CHECK(result.maturity == DAK_LAYER_MATURITY_TARGET_TESTED);
    CHECK(result.missing_hardware_evidence == 0u);
    return 1;
}

static int test_invalid_evidence_and_arguments_fail_closed(void) {
    dak_layer_assessment_v1 result;
    const uint32_t unknown_evidence = UINT32_C(1) << 31;

    CHECK(dak_layer_matrix_assess(DAK_LAYER_BOOTLOADER,
        unknown_evidence, &result) == DAK_LAYER_MATRIX_UNKNOWN_EVIDENCE);
    CHECK(result.maturity == DAK_LAYER_MATURITY_UNASSESSED);
    CHECK(dak_layer_matrix_assess((dak_layer_id)99, 0u, &result) == DAK_LAYER_MATRIX_UNKNOWN_LAYER);
    CHECK(dak_layer_matrix_assess(DAK_LAYER_BOOTLOADER, 0u, NULL) ==
        DAK_LAYER_MATRIX_INVALID_ARGUMENT);
    CHECK(dak_layer_maturity_name(DAK_LAYER_MATURITY_HARDWARE_QUALIFIED)[0] == 'h');
    return 1;
}

int main(void) {
    if (!test_catalogue_is_complete_and_stable() ||
        !test_requested_language_assignments() ||
        !test_evidence_gates_do_not_promote_on_source_alone() ||
        !test_hardware_qualification_is_layer_specific() ||
        !test_invalid_evidence_and_arguments_fail_closed()) {
        return 1;
    }

    (void)puts("Duck layer matrix tests passed (19 layers)");
    return 0;
}
