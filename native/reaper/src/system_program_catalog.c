#include "dak/reaper/system_program_catalog.h"
#include <stddef.h>
#include <string.h>

int dak_system_program_id_valid(const char *id) {
    if (id == NULL || strlen(id) != 12U || memcmp(id, "DUCK-SYS-", 9U) != 0) return 0;
    for (size_t i = 9U; i < 12U; ++i) {
        if (id[i] < '0' || id[i] > '9') return 0;
    }
    const unsigned value = (unsigned)(id[9] - '0') * 100U +
                           (unsigned)(id[10] - '0') * 10U +
                           (unsigned)(id[11] - '0');
    return value >= 1U && value <= DAK_SYSTEM_PROGRAM_COUNT;
}

DakSystemProgramStatus dak_system_program_policy_validate(const DakSystemProgramPolicy *policy) {
    if (policy == NULL) return DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT;
    if (!dak_system_program_id_valid(policy->id)) return DAK_SYSTEM_PROGRAM_INVALID_ID;
    if (policy->required_effects == 0U ||
        (policy->required_effects & ~DAK_SYSTEM_PROGRAM_EFFECT_MASK) != 0U ||
        policy->required_adapters == 0U ||
        (policy->required_adapters & ~DAK_SYSTEM_PROGRAM_ADAPTER_MASK) != 0U ||
        policy->allowed_profiles == 0U ||
        (policy->allowed_profiles & ~DAK_SYSTEM_PROGRAM_PROFILE_MASK) != 0U ||
        policy->maturity < DAK_SYSTEM_PROGRAM_MATURITY_SPECIFIED ||
        policy->maturity > DAK_SYSTEM_PROGRAM_MATURITY_INTEGRATED) {
        return DAK_SYSTEM_PROGRAM_INVALID_POLICY;
    }
    return DAK_SYSTEM_PROGRAM_OK;
}

DakSystemProgramStatus dak_system_program_admit(
    const DakSystemProgramPolicy *policy, uint32_t runtime_profile,
    uint32_t granted_effects, uint64_t available_adapters,
    DakSystemProgramAdmission *admission
) {
    if (admission == NULL) return DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT;
    admission->authorized = 0U;
    admission->dispatchable = 0U;
    admission->maturity = DAK_SYSTEM_PROGRAM_MATURITY_SPECIFIED;

    const DakSystemProgramStatus valid = dak_system_program_policy_validate(policy);
    if (valid != DAK_SYSTEM_PROGRAM_OK) return valid;
    if (runtime_profile == 0U ||
        (runtime_profile & (runtime_profile - 1U)) != 0U ||
        (runtime_profile & ~DAK_SYSTEM_PROGRAM_PROFILE_MASK) != 0U ||
        (granted_effects & ~DAK_SYSTEM_PROGRAM_EFFECT_MASK) != 0U ||
        (available_adapters & ~DAK_SYSTEM_PROGRAM_ADAPTER_MASK) != 0U) {
        return DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT;
    }
    if ((policy->allowed_profiles & runtime_profile) == 0U) return DAK_SYSTEM_PROGRAM_PROFILE_DENIED;
    if ((granted_effects & policy->required_effects) != policy->required_effects) {
        return DAK_SYSTEM_PROGRAM_EFFECT_DENIED;
    }
    if ((available_adapters & policy->required_adapters) != policy->required_adapters) {
        return DAK_SYSTEM_PROGRAM_ADAPTER_UNAVAILABLE;
    }

    admission->authorized = 1U;
    admission->maturity = policy->maturity;
    if (policy->maturity != DAK_SYSTEM_PROGRAM_MATURITY_INTEGRATED) {
        return DAK_SYSTEM_PROGRAM_NOT_INTEGRATED;
    }
    admission->dispatchable = 1U;
    return DAK_SYSTEM_PROGRAM_OK;
}

const char *dak_system_program_status_name(DakSystemProgramStatus status) {
    switch (status) {
        case DAK_SYSTEM_PROGRAM_OK: return "ok";
        case DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT: return "invalid_argument";
        case DAK_SYSTEM_PROGRAM_INVALID_ID: return "invalid_id";
        case DAK_SYSTEM_PROGRAM_INVALID_POLICY: return "invalid_policy";
        case DAK_SYSTEM_PROGRAM_PROFILE_DENIED: return "profile_denied";
        case DAK_SYSTEM_PROGRAM_EFFECT_DENIED: return "effect_denied";
        case DAK_SYSTEM_PROGRAM_ADAPTER_UNAVAILABLE: return "adapter_unavailable";
        case DAK_SYSTEM_PROGRAM_NOT_INTEGRATED: return "not_integrated";
        default: return "unknown_status";
    }
}
