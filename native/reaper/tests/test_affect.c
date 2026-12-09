#include "dak/reaper/affect.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static DakAffectProfile profile_for(DakAffectStyle style) {
    DakAffectProfile profile;
    DakAffectError error;
    assert(dak_affect_profile_from_style(
        style, DAK_AFFECT_PROVENANCE_USER_SELECTED, &profile, &error
    ) == DAK_AFFECT_OK);
    return profile;
}

static DakAffectModifier neutral_modifier(void) {
    DakAffectModifier modifier = {
        .abi_version = DAK_AFFECT_ABI_VERSION,
        .struct_size = (uint16_t)sizeof modifier
    };
    return modifier;
}

static void test_defaults_and_presets(void) {
    DakAffectProfile profile;
    DakAffectError error;

    assert(dak_affect_profile_default(&profile, &error) == DAK_AFFECT_OK);
    assert(profile.style == DAK_AFFECT_STYLE_NEUTRAL);
    assert(profile.provenance == DAK_AFFECT_PROVENANCE_POLICY_DEFAULT);
    assert(profile.valence == 0);
    assert(profile.clarity == 750U);
    assert(dak_affect_profile_validate(&profile, &error) == DAK_AFFECT_OK);

    for (int style = DAK_AFFECT_STYLE_NEUTRAL; style <= DAK_AFFECT_STYLE_ALERT; ++style) {
        DakAffectProfile candidate;
        assert(dak_affect_profile_from_style(
            (DakAffectStyle)style,
            DAK_AFFECT_PROVENANCE_APPLICATION_SELECTED,
            &candidate,
            &error
        ) == DAK_AFFECT_OK);
        assert(candidate.style == (uint8_t)style);
        assert(candidate.provenance == DAK_AFFECT_PROVENANCE_APPLICATION_SELECTED);
        assert(dak_affect_profile_validate(&candidate, &error) == DAK_AFFECT_OK);
    }
}

static void test_style_names(void) {
    DakAffectStyle style = DAK_AFFECT_STYLE_CUSTOM;
    DakAffectError error;
    assert(dak_affect_style_from_name("SUPPORTIVE", &style, &error) == DAK_AFFECT_OK);
    assert(style == DAK_AFFECT_STYLE_SUPPORTIVE);
    assert(strcmp(dak_affect_style_name(style), "supportive") == 0);
    assert(dak_affect_style_from_name("unknown", &style, &error) == DAK_AFFECT_UNKNOWN_STYLE);
    assert(dak_affect_style_from_name(NULL, &style, &error) == DAK_AFFECT_INVALID_ARGUMENT);
}

static void test_modifier_and_saturation(void) {
    DakAffectProfile profile = profile_for(DAK_AFFECT_STYLE_SUPPORTIVE);
    DakAffectProfile changed;
    DakAffectModifier modifier = neutral_modifier();
    DakAffectError error;

    modifier.valence = 900;
    modifier.warmth = 300;
    modifier.empathy = -250;
    modifier.directness = 1000;

    assert(dak_affect_profile_apply_modifier(&profile, &modifier, &changed, &error) == DAK_AFFECT_OK);
    assert(changed.valence == 1000);
    assert(changed.warmth == 1000U);
    assert(changed.empathy == 600U);
    assert(changed.directness == 1000U);
    assert(changed.style == DAK_AFFECT_STYLE_CUSTOM);
    assert(changed.provenance == DAK_AFFECT_PROVENANCE_USER_SELECTED);

    modifier.valence = 1001;
    assert(dak_affect_modifier_validate(&modifier, &error) == DAK_AFFECT_OUT_OF_RANGE);
}

static void test_modifier_in_place(void) {
    DakAffectProfile profile = profile_for(DAK_AFFECT_STYLE_CALM);
    DakAffectModifier modifier = neutral_modifier();
    DakAffectError error;
    modifier.clarity = 100;
    assert(dak_affect_profile_apply_modifier(&profile, &modifier, &profile, &error) == DAK_AFFECT_OK);
    assert(profile.clarity == 900U);
}

static void test_blending(void) {
    DakAffectProfile calm = profile_for(DAK_AFFECT_STYLE_CALM);
    DakAffectProfile alert = profile_for(DAK_AFFECT_STYLE_ALERT);
    DakAffectProfile blended;
    DakAffectError error;

    assert(dak_affect_profile_blend(&calm, &alert, 0U, &blended, &error) == DAK_AFFECT_OK);
    assert(blended.valence == calm.valence);
    assert(blended.warmth == calm.warmth);

    assert(dak_affect_profile_blend(&calm, &alert, 1000U, &blended, &error) == DAK_AFFECT_OK);
    assert(blended.valence == alert.valence);
    assert(blended.warmth == alert.warmth);

    assert(dak_affect_profile_blend(&calm, &alert, 500U, &blended, &error) == DAK_AFFECT_OK);
    assert(blended.valence == 0);
    assert(blended.arousal == 475U);
    assert(blended.provenance == DAK_AFFECT_PROVENANCE_USER_SELECTED);
    assert(blended.style == DAK_AFFECT_STYLE_CUSTOM);

    alert.provenance = DAK_AFFECT_PROVENANCE_APPLICATION_SELECTED;
    assert(dak_affect_profile_blend(&calm, &alert, 500U, &blended, &error) == DAK_AFFECT_OK);
    assert(blended.provenance == DAK_AFFECT_PROVENANCE_MIXED);
    assert(dak_affect_profile_blend(&calm, &alert, 1001U, &blended, &error) == DAK_AFFECT_OUT_OF_RANGE);
}

static void test_directives_and_guardrails(void) {
    DakAffectProfile profile = profile_for(DAK_AFFECT_STYLE_DEESCALATING);
    DakAffectDirectives directives;
    DakAffectError error;

    assert(dak_affect_language_directives(&profile, &directives, &error) == DAK_AFFECT_OK);
    assert(directives.register_level == DAK_AFFECT_REGISTER_PLAIN);
    assert(directives.sentence_shape == DAK_AFFECT_SENTENCE_BALANCED);
    assert(directives.expression_level == DAK_AFFECT_EXPRESSION_RESTRAINED);
    assert(directives.deescalate == 1U);
    assert((directives.constraints & DAK_AFFECT_REQUIRED_CONSTRAINTS) == DAK_AFFECT_REQUIRED_CONSTRAINTS);

    profile = profile_for(DAK_AFFECT_STYLE_FORMAL);
    assert(dak_affect_language_directives(&profile, &directives, &error) == DAK_AFFECT_OK);
    assert(directives.register_level == DAK_AFFECT_REGISTER_FORMAL);
    assert(directives.sentence_shape == DAK_AFFECT_SENTENCE_BALANCED);

    profile = profile_for(DAK_AFFECT_STYLE_SUPPORTIVE);
    assert(dak_affect_language_directives(&profile, &directives, &error) == DAK_AFFECT_OK);
    assert(directives.register_level == DAK_AFFECT_REGISTER_PLAIN);
    assert(directives.expression_level == DAK_AFFECT_EXPRESSION_WARM);
}

static void test_invalid_inputs_and_abi(void) {
    DakAffectProfile profile = profile_for(DAK_AFFECT_STYLE_NEUTRAL);
    DakAffectModifier modifier = neutral_modifier();
    DakAffectDirectives directives;
    DakAffectError error;

    assert(dak_affect_profile_validate(NULL, &error) == DAK_AFFECT_INVALID_ARGUMENT);
    profile.abi_version = 99U;
    assert(dak_affect_profile_validate(&profile, &error) == DAK_AFFECT_UNSUPPORTED_VERSION);
    profile = profile_for(DAK_AFFECT_STYLE_NEUTRAL);
    profile.struct_size = 1U;
    assert(dak_affect_profile_validate(&profile, &error) == DAK_AFFECT_INVALID_SIZE);
    profile = profile_for(DAK_AFFECT_STYLE_NEUTRAL);
    profile.clarity = 1001U;
    assert(dak_affect_profile_validate(&profile, &error) == DAK_AFFECT_OUT_OF_RANGE);
    profile = profile_for(DAK_AFFECT_STYLE_NEUTRAL);
    profile.reserved = 1U;
    assert(dak_affect_profile_validate(&profile, &error) == DAK_AFFECT_OUT_OF_RANGE);

    modifier.struct_size = 1U;
    assert(dak_affect_modifier_validate(&modifier, &error) == DAK_AFFECT_INVALID_SIZE);
    modifier = neutral_modifier();
    modifier.reserved = 1U;
    assert(dak_affect_modifier_validate(&modifier, &error) == DAK_AFFECT_OUT_OF_RANGE);

    assert(dak_affect_language_directives(&profile, &directives, &error) == DAK_AFFECT_OUT_OF_RANGE);
    assert(dak_affect_profile_default(NULL, &error) == DAK_AFFECT_INVALID_ARGUMENT);
}

int main(void) {
    test_defaults_and_presets();
    test_style_names();
    test_modifier_and_saturation();
    test_modifier_in_place();
    test_blending();
    test_directives_and_guardrails();
    test_invalid_inputs_and_abi();
    puts("DAK Reaper affect contracts: 7 groups passed");
    return 0;
}
