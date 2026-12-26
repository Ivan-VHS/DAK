#include "layer_matrix.h"
#include "dak/platform/language_stack.h"
#include "language_contract.h"

#include <stdio.h>
#include <stdint.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

static uint32_t to_duck_language_mask(dak_layer_language language)
{
    switch (language) {
        case DAK_LAYER_LANG_ASSEMBLY: return DUCK_LANG_ASSEMBLY;
        case DAK_LAYER_LANG_C: return DUCK_LANG_C;
        case DAK_LAYER_LANG_C11: return DUCK_LANG_C11;
        case DAK_LAYER_LANG_REAPER: return DUCK_LANG_REAPER;
        case DAK_LAYER_LANG_RUST: return DUCK_LANG_RUST;
        case DAK_LAYER_LANG_CPP: return DUCK_LANG_CPP;
        case DAK_LAYER_LANG_PYTYLIKI: return DUCK_LANG_PYTYLIKI;
        case DAK_LAYER_LANG_PYTHON: return DUCK_LANG_PYTHON;
        case DAK_LAYER_LANG_NONE: return 0U;
        default: return 0U;
    }
}

static uint32_t collect_mask(
    const dak_layer_language *languages,
    uint8_t count
)
{
    uint32_t mask = 0U;

    for (uint8_t index = 0U; index < count; ++index) {
        const uint32_t bit = to_duck_language_mask(languages[index]);
        if (bit == 0U || (mask & bit) != 0U) {
            return 0U;
        }
        mask |= bit;
    }
    return mask;
}

static dak_language_id to_contract_language(dak_layer_language language)
{
    switch (language) {
        case DAK_LAYER_LANG_ASSEMBLY: return DAK_LANGUAGE_ASSEMBLY;
        case DAK_LAYER_LANG_C: return DAK_LANGUAGE_C;
        case DAK_LAYER_LANG_C11: return DAK_LANGUAGE_C11;
        case DAK_LAYER_LANG_REAPER: return DAK_LANGUAGE_REAPER;
        case DAK_LAYER_LANG_RUST: return DAK_LANGUAGE_RUST;
        case DAK_LAYER_LANG_CPP: return DAK_LANGUAGE_CPP20;
        case DAK_LAYER_LANG_PYTYLIKI: return DAK_LANGUAGE_PYTYLIKI;
        case DAK_LAYER_LANG_PYTHON: return DAK_LANGUAGE_PYTHON;
        case DAK_LAYER_LANG_NONE: break;
    }
    return (dak_language_id)0;
}

static int contains_language(
    const dak_layer_language *languages,
    uint8_t count,
    dak_layer_language language
)
{
    for (uint8_t index = 0U; index < count; ++index) {
        if (languages[index] == language) return 1;
    }
    return 0;
}

static int test_catalogues_have_identical_language_ownership(void)
{
    CHECK(dak_layer_matrix_count() == DUCK_LANGUAGE_STACK_LAYER_COUNT);
    CHECK(duck_language_stack_count() == DUCK_LANGUAGE_STACK_LAYER_COUNT);
    CHECK(duck_language_stack_validate_current());

    for (uint32_t raw_id = 1U;
         raw_id <= DUCK_LANGUAGE_STACK_LAYER_COUNT;
         ++raw_id) {
        const dak_layer_profile_v1 *profile =
            dak_layer_matrix_get((dak_layer_id)raw_id);
        const DuckLayerDescriptorV1 *descriptor =
            duck_language_stack_find(raw_id);

        CHECK(profile != NULL);
        CHECK(descriptor != NULL);
        CHECK((uint32_t)profile->id == descriptor->layer_id);

        CHECK(collect_mask(profile->primary, profile->primary_count) ==
            descriptor->primary_languages);
        CHECK(collect_mask(profile->additional, profile->additional_count) ==
            descriptor->additional_languages);

        /*
         * The third, policy-facing language contract must agree with both
         * immutable catalogues. Check all IDs, not only the languages present
         * in this profile, so accidental extra roles are caught as well.
         */
        for (uint16_t raw_language = (uint16_t)DAK_LANGUAGE_ASSEMBLY;
             raw_language <= (uint16_t)DAK_LANGUAGE_C;
             ++raw_language) {
            const dak_language_id contract_language =
                (dak_language_id)raw_language;
            dak_layer_language catalogue_language = DAK_LAYER_LANG_NONE;
            for (uint8_t index = 0U; index < profile->primary_count; ++index) {
                if (to_contract_language(profile->primary[index]) == contract_language) {
                    catalogue_language = profile->primary[index];
                }
            }
            for (uint8_t index = 0U; index < profile->additional_count; ++index) {
                if (to_contract_language(profile->additional[index]) == contract_language) {
                    catalogue_language = profile->additional[index];
                }
            }

            dak_language_role expected_role = DAK_LANGUAGE_ROLE_UNSUPPORTED;
            if (catalogue_language != DAK_LAYER_LANG_NONE) {
                expected_role = contains_language(
                    profile->primary, profile->primary_count, catalogue_language)
                    ? DAK_LANGUAGE_ROLE_PRIMARY
                    : DAK_LANGUAGE_ROLE_ADDITIONAL;
            }
            CHECK(dak_language_contract_role(
                (dak_system_layer)raw_id, contract_language) == expected_role);
        }
    }

    return 1;
}

int main(void)
{
    if (!test_catalogues_have_identical_language_ownership()) {
        return 1;
    }

    (void)puts("Duck language catalogue parity: PASS (19 layers)");
    return 0;
}
