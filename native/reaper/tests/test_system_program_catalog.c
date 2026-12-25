#include "dak/reaper/system_program_catalog.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static DakSystemProgramPolicy make_policy(void) {
    DakSystemProgramPolicy policy = {
        "DUCK-SYS-001", DAK_SYSTEM_PROGRAM_EFFECT_READ,
        DAK_SYSTEM_PROGRAM_ADAPTER_BOOT,
        DAK_SYSTEM_PROGRAM_PROFILE_HOSTED | DAK_SYSTEM_PROGRAM_PROFILE_SIMULATOR,
        DAK_SYSTEM_PROGRAM_MATURITY_SPECIFIED
    };
    return policy;
}

static void test_ids(void) {
    assert(dak_system_program_id_valid("DUCK-SYS-001"));
    assert(dak_system_program_id_valid("DUCK-SYS-563"));
    assert(!dak_system_program_id_valid("DUCK-SYS-000"));
    assert(!dak_system_program_id_valid("DUCK-SYS-564"));
    assert(!dak_system_program_id_valid("DUCK-SYS-01A"));
    assert(!dak_system_program_id_valid("DUCK-SYS-001-extra"));
    assert(!dak_system_program_id_valid(""));
    assert(!dak_system_program_id_valid(NULL));
}

static void test_policy(void) {
    DakSystemProgramPolicy policy = make_policy();
    assert(dak_system_program_policy_validate(&policy) == DAK_SYSTEM_PROGRAM_OK);
    policy.id = "DUCK-SYS-564";
    assert(dak_system_program_policy_validate(&policy) == DAK_SYSTEM_PROGRAM_INVALID_ID);
    policy = make_policy();
    policy.required_effects = UINT32_C(0x80000000);
    assert(dak_system_program_policy_validate(&policy) == DAK_SYSTEM_PROGRAM_INVALID_POLICY);
    policy = make_policy();
    policy.required_adapters = 0U;
    assert(dak_system_program_policy_validate(&policy) == DAK_SYSTEM_PROGRAM_INVALID_POLICY);
    assert(dak_system_program_policy_validate(NULL) == DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT);
}

static void test_admission_fails_closed_until_integrated(void) {
    DakSystemProgramPolicy policy = make_policy();
    DakSystemProgramAdmission admission = { 0U, 0U, DAK_SYSTEM_PROGRAM_MATURITY_SPECIFIED };
    DakSystemProgramStatus status = dak_system_program_admit(
        &policy, DAK_SYSTEM_PROGRAM_PROFILE_HOSTED,
        DAK_SYSTEM_PROGRAM_EFFECT_READ, DAK_SYSTEM_PROGRAM_ADAPTER_BOOT, &admission);
    assert(status == DAK_SYSTEM_PROGRAM_NOT_INTEGRATED);
    assert(admission.authorized == 1U && admission.dispatchable == 0U);
    assert(admission.maturity == DAK_SYSTEM_PROGRAM_MATURITY_SPECIFIED);

    status = dak_system_program_admit(&policy, DAK_SYSTEM_PROGRAM_PROFILE_HOSTED,
        0U, DAK_SYSTEM_PROGRAM_ADAPTER_BOOT, &admission);
    assert(status == DAK_SYSTEM_PROGRAM_EFFECT_DENIED && admission.authorized == 0U);

    status = dak_system_program_admit(&policy, DAK_SYSTEM_PROGRAM_PROFILE_HOSTED,
        DAK_SYSTEM_PROGRAM_EFFECT_READ, 0U, &admission);
    assert(status == DAK_SYSTEM_PROGRAM_ADAPTER_UNAVAILABLE && admission.authorized == 0U);

    status = dak_system_program_admit(&policy, UINT32_C(1) << 2,
        DAK_SYSTEM_PROGRAM_EFFECT_READ, DAK_SYSTEM_PROGRAM_ADAPTER_BOOT, &admission);
    assert(status == DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT);

    status = dak_system_program_admit(&policy, DAK_SYSTEM_PROGRAM_PROFILE_SIMULATOR,
        DAK_SYSTEM_PROGRAM_EFFECT_READ, DAK_SYSTEM_PROGRAM_ADAPTER_BOOT, &admission);
    assert(status == DAK_SYSTEM_PROGRAM_NOT_INTEGRATED && admission.authorized == 1U);
}

static void test_integrated_policy_verdict(void) {
    DakSystemProgramPolicy policy = make_policy();
    policy.maturity = DAK_SYSTEM_PROGRAM_MATURITY_INTEGRATED;
    DakSystemProgramAdmission admission = {0U, 0U, DAK_SYSTEM_PROGRAM_MATURITY_SPECIFIED};
    assert(dak_system_program_admit(&policy, DAK_SYSTEM_PROGRAM_PROFILE_HOSTED,
        DAK_SYSTEM_PROGRAM_EFFECT_READ, DAK_SYSTEM_PROGRAM_ADAPTER_BOOT,
        &admission) == DAK_SYSTEM_PROGRAM_OK);
    assert(admission.authorized == 1U && admission.dispatchable == 1U);
}

int main(void) {
    test_ids();
    test_policy();
    test_admission_fails_closed_until_integrated();
    test_integrated_policy_verdict();
    assert(strcmp(dak_system_program_status_name(DAK_SYSTEM_PROGRAM_NOT_INTEGRATED), "not_integrated") == 0);
    puts("Duck 563 system-program catalogue admission tests passed");
    return 0;
}
