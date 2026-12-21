#include "settings_contract.h"

#include <stdint.h>

bool dak_settings_resolve(
    const dak_settings_candidate_t *candidates,
    size_t candidate_count,
    dak_settings_resolution_t *out_resolution)
{
    bool seen[DAK_SETTINGS_SCOPE_COUNT] = { false, false, false, false };
    size_t index;
    size_t priority;

    if (out_resolution == NULL || candidate_count > DAK_SETTINGS_SCOPE_COUNT ||
        (candidate_count > 0U && candidates == NULL)) {
        return false;
    }

    out_resolution->found = false;
    out_resolution->scope = DAK_SETTINGS_SCOPE_APP_PROFILE;
    out_resolution->candidate_index = SIZE_MAX;

    for (index = 0U; index < candidate_count; ++index) {
        const dak_settings_candidate_t *candidate = &candidates[index];
        const size_t scope_index = (size_t)candidate->scope;

        if (scope_index >= DAK_SETTINGS_SCOPE_COUNT || seen[scope_index]) {
            return false;
        }
        seen[scope_index] = true;

        if (candidate->present && !candidate->valid) {
            return false;
        }
    }

    for (priority = 0U; priority < DAK_SETTINGS_SCOPE_COUNT; ++priority) {
        for (index = 0U; index < candidate_count; ++index) {
            if (candidates[index].present &&
                (size_t)candidates[index].scope == priority) {
                out_resolution->found = true;
                out_resolution->scope = candidates[index].scope;
                out_resolution->candidate_index = index;
                return true;
            }
        }
    }

    return true;
}

bool dak_settings_integer_in_range(int64_t value, int64_t minimum, int64_t maximum)
{
    if (minimum > maximum) {
        return false;
    }

    return value >= minimum && value <= maximum;
}
