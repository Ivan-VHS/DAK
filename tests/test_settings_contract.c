#include "settings_contract.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

static void test_policy_scope_wins_independent_of_input_order(void)
{
    const dak_settings_candidate_t candidates[] = {
        { DAK_SETTINGS_SCOPE_APP_PROFILE, true, true },
        { DAK_SETTINGS_SCOPE_USER_SESSION, true, true },
        { DAK_SETTINGS_SCOPE_SYSTEM, true, true },
        { DAK_SETTINGS_SCOPE_POLICY, true, true }
    };
    dak_settings_resolution_t result = { false, DAK_SETTINGS_SCOPE_APP_PROFILE, SIZE_MAX };

    assert(dak_settings_resolve(candidates, 4U, &result));
    assert(result.found);
    assert(result.scope == DAK_SETTINGS_SCOPE_POLICY);
    assert(result.candidate_index == 3U);
}

static void test_system_scope_overrides_user_and_app(void)
{
    const dak_settings_candidate_t candidates[] = {
        { DAK_SETTINGS_SCOPE_APP_PROFILE, true, true },
        { DAK_SETTINGS_SCOPE_USER_SESSION, true, true },
        { DAK_SETTINGS_SCOPE_SYSTEM, true, true }
    };
    dak_settings_resolution_t result = { false, DAK_SETTINGS_SCOPE_APP_PROFILE, SIZE_MAX };

    assert(dak_settings_resolve(candidates, 3U, &result));
    assert(result.found);
    assert(result.scope == DAK_SETTINGS_SCOPE_SYSTEM);
    assert(result.candidate_index == 2U);
}

static void test_absent_and_empty_candidates(void)
{
    const dak_settings_candidate_t candidates[] = {
        { DAK_SETTINGS_SCOPE_POLICY, false, false },
        { DAK_SETTINGS_SCOPE_USER_SESSION, false, false }
    };
    dak_settings_resolution_t result = { true, DAK_SETTINGS_SCOPE_POLICY, 0U };

    assert(dak_settings_resolve(NULL, 0U, &result));
    assert(!result.found);
    assert(result.candidate_index == SIZE_MAX);

    assert(dak_settings_resolve(candidates, 2U, &result));
    assert(!result.found);
    assert(result.candidate_index == SIZE_MAX);
}

static void test_invalid_high_priority_value_fails_closed(void)
{
    const dak_settings_candidate_t candidates[] = {
        { DAK_SETTINGS_SCOPE_POLICY, true, false },
        { DAK_SETTINGS_SCOPE_USER_SESSION, true, true }
    };
    dak_settings_resolution_t result = { false, DAK_SETTINGS_SCOPE_APP_PROFILE, SIZE_MAX };

    assert(!dak_settings_resolve(candidates, 2U, &result));
    assert(!result.found);
}

static void test_duplicate_and_unknown_scopes_are_rejected(void)
{
    const dak_settings_candidate_t duplicate[] = {
        { DAK_SETTINGS_SCOPE_SYSTEM, true, true },
        { DAK_SETTINGS_SCOPE_SYSTEM, true, true }
    };
    const dak_settings_candidate_t unknown[] = {
        { (dak_settings_scope_t)99, true, true }
    };
    dak_settings_resolution_t result = { false, DAK_SETTINGS_SCOPE_APP_PROFILE, SIZE_MAX };

    assert(!dak_settings_resolve(duplicate, 2U, &result));
    assert(!dak_settings_resolve(unknown, 1U, &result));
    assert(!dak_settings_resolve(NULL, 1U, &result));
    assert(!dak_settings_resolve(duplicate, 5U, &result));
    assert(!dak_settings_resolve(duplicate, 2U, NULL));
}

static void test_integer_bounds_are_inclusive_and_ordered(void)
{
    assert(dak_settings_integer_in_range(10, 10, 20));
    assert(dak_settings_integer_in_range(20, 10, 20));
    assert(dak_settings_integer_in_range(15, 10, 20));
    assert(!dak_settings_integer_in_range(9, 10, 20));
    assert(!dak_settings_integer_in_range(21, 10, 20));
    assert(!dak_settings_integer_in_range(10, 20, 10));
    assert(dak_settings_integer_in_range(INT64_MIN, INT64_MIN, INT64_MAX));
    assert(dak_settings_integer_in_range(INT64_MAX, INT64_MIN, INT64_MAX));
}

int main(void)
{
    test_policy_scope_wins_independent_of_input_order();
    test_system_scope_overrides_user_and_app();
    test_absent_and_empty_candidates();
    test_invalid_high_priority_value_fails_closed();
    test_duplicate_and_unknown_scopes_are_rejected();
    test_integer_bounds_are_inclusive_and_ordered();
    return 0;
}
