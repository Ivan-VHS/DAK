#include "dak/reaper/affect.h"

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int16_t valence;
    uint16_t arousal;
    uint16_t intensity;
    uint16_t warmth;
    uint16_t empathy;
    uint16_t directness;
    uint16_t formality;
    uint16_t clarity;
    uint16_t deescalation;
    uint16_t caution;
} AffectValues;

static const AffectValues STYLE_VALUES[] = {
    { 0,   0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 0, 300, 250, 350, 250, 600, 450, 750, 250, 550 },
    { 100, 150, 200, 500, 500, 450, 500, 800, 750, 650 },
    { 350, 350, 350, 850, 850, 500, 350, 800, 700, 550 },
    { 600, 650, 600, 750, 600, 650, 300, 750, 500, 500 },
    { 250, 250, 350, 750, 950, 400, 400, 750, 850, 700 },
    { 0, 500, 500, 400, 400, 900, 600, 900, 400, 800 },
    { -50, 100, 150, 650, 800, 450, 500, 800, 1000, 900 },
    { 0, 200, 200, 250, 300, 650, 950, 900, 300, 750 },
    { 0, 350, 300, 300, 350, 850, 650, 1000, 350, 800 },
    { -100, 800, 700, 200, 400, 950, 500, 950, 350, 1000 }
};

static const char *const STYLE_NAMES[] = {
    "custom", "neutral", "calm", "supportive", "encouraging",
    "empathetic", "assertive", "deescalating", "formal", "focused", "alert"
};

static DakAffectStatus fail(
    DakAffectError *error, DakAffectStatus status, const char *message
) {
    if (error != NULL) {
        error->status = status;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static void clear_error(DakAffectError *error) {
    if (error != NULL) {
        error->status = DAK_AFFECT_OK;
        error->message[0] = '\0';
    }
}

static int valid_provenance(uint8_t provenance) {
    return provenance <= (uint8_t)DAK_AFFECT_PROVENANCE_MIXED;
}

static int profile_has_header(const DakAffectProfile *profile) {
    return profile != NULL &&
        profile->abi_version == DAK_AFFECT_ABI_VERSION &&
        profile->struct_size >= (uint16_t)sizeof *profile;
}

static int modifier_has_header(const DakAffectModifier *modifier) {
    return modifier != NULL &&
        modifier->abi_version == DAK_AFFECT_ABI_VERSION &&
        modifier->struct_size >= (uint16_t)sizeof *modifier;
}

static uint16_t clamp_unsigned(int32_t value) {
    if (value < 0) return 0U;
    if (value > DAK_AFFECT_SCALE) return DAK_AFFECT_SCALE;
    return (uint16_t)value;
}

static int16_t clamp_signed(int32_t value) {
    if (value < -DAK_AFFECT_SCALE) return -DAK_AFFECT_SCALE;
    if (value > DAK_AFFECT_SCALE) return DAK_AFFECT_SCALE;
    return (int16_t)value;
}

static int16_t blend_signed(int16_t left, int16_t right, uint16_t weight) {
    int32_t numerator =
        (int32_t)left * (DAK_AFFECT_SCALE - (int32_t)weight) +
        (int32_t)right * (int32_t)weight;
    if (numerator >= 0) {
        return (int16_t)((numerator + 500) / DAK_AFFECT_SCALE);
    }
    return (int16_t)(-(((-numerator) + 500) / DAK_AFFECT_SCALE));
}

static uint16_t blend_unsigned(uint16_t left, uint16_t right, uint16_t weight) {
    uint32_t numerator =
        (uint32_t)left * (uint32_t)(DAK_AFFECT_SCALE - weight) +
        (uint32_t)right * (uint32_t)weight;
    return (uint16_t)((numerator + 500U) / (uint32_t)DAK_AFFECT_SCALE);
}

const char *dak_affect_style_name(DakAffectStyle style) {
    if ((unsigned)style >= (sizeof STYLE_NAMES / sizeof STYLE_NAMES[0])) {
        return "unknown";
    }
    return STYLE_NAMES[(unsigned)style];
}

const char *dak_affect_status_name(DakAffectStatus status) {
    switch (status) {
        case DAK_AFFECT_OK: return "ok";
        case DAK_AFFECT_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_AFFECT_UNSUPPORTED_VERSION: return "unsupported-version";
        case DAK_AFFECT_INVALID_SIZE: return "invalid-size";
        case DAK_AFFECT_OUT_OF_RANGE: return "out-of-range";
        case DAK_AFFECT_UNKNOWN_STYLE: return "unknown-style";
        default: return "unknown-status";
    }
}

DakAffectStatus dak_affect_profile_validate(
    const DakAffectProfile *profile, DakAffectError *error
) {
    clear_error(error);
    if (profile == NULL) {
        return fail(error, DAK_AFFECT_INVALID_ARGUMENT, "profile is required");
    }
    if (profile->abi_version != DAK_AFFECT_ABI_VERSION) {
        return fail(error, DAK_AFFECT_UNSUPPORTED_VERSION, "unsupported affect profile ABI");
    }
    if (profile->struct_size < (uint16_t)sizeof *profile) {
        return fail(error, DAK_AFFECT_INVALID_SIZE, "affect profile structure is too small");
    }
    if (profile->valence < -DAK_AFFECT_SCALE || profile->valence > DAK_AFFECT_SCALE ||
        profile->arousal > DAK_AFFECT_SCALE ||
        profile->intensity > DAK_AFFECT_SCALE ||
        profile->warmth > DAK_AFFECT_SCALE ||
        profile->empathy > DAK_AFFECT_SCALE ||
        profile->directness > DAK_AFFECT_SCALE ||
        profile->formality > DAK_AFFECT_SCALE ||
        profile->clarity > DAK_AFFECT_SCALE ||
        profile->deescalation > DAK_AFFECT_SCALE ||
        profile->caution > DAK_AFFECT_SCALE) {
        return fail(error, DAK_AFFECT_OUT_OF_RANGE, "profile channel is outside its fixed-point range");
    }
    if (!valid_provenance(profile->provenance) ||
        profile->style > (uint8_t)DAK_AFFECT_STYLE_ALERT ||
        profile->reserved != 0U) {
        return fail(error, DAK_AFFECT_OUT_OF_RANGE, "profile metadata is invalid or reserved bits are set");
    }
    return DAK_AFFECT_OK;
}

DakAffectStatus dak_affect_modifier_validate(
    const DakAffectModifier *modifier, DakAffectError *error
) {
    clear_error(error);
    if (modifier == NULL) {
        return fail(error, DAK_AFFECT_INVALID_ARGUMENT, "modifier is required");
    }
    if (modifier->abi_version != DAK_AFFECT_ABI_VERSION) {
        return fail(error, DAK_AFFECT_UNSUPPORTED_VERSION, "unsupported affect modifier ABI");
    }
    if (modifier->struct_size < (uint16_t)sizeof *modifier) {
        return fail(error, DAK_AFFECT_INVALID_SIZE, "affect modifier structure is too small");
    }
    if (modifier->valence < -DAK_AFFECT_SCALE || modifier->valence > DAK_AFFECT_SCALE ||
        modifier->arousal < -DAK_AFFECT_SCALE || modifier->arousal > DAK_AFFECT_SCALE ||
        modifier->intensity < -DAK_AFFECT_SCALE || modifier->intensity > DAK_AFFECT_SCALE ||
        modifier->warmth < -DAK_AFFECT_SCALE || modifier->warmth > DAK_AFFECT_SCALE ||
        modifier->empathy < -DAK_AFFECT_SCALE || modifier->empathy > DAK_AFFECT_SCALE ||
        modifier->directness < -DAK_AFFECT_SCALE || modifier->directness > DAK_AFFECT_SCALE ||
        modifier->formality < -DAK_AFFECT_SCALE || modifier->formality > DAK_AFFECT_SCALE ||
        modifier->clarity < -DAK_AFFECT_SCALE || modifier->clarity > DAK_AFFECT_SCALE ||
        modifier->deescalation < -DAK_AFFECT_SCALE || modifier->deescalation > DAK_AFFECT_SCALE ||
        modifier->caution < -DAK_AFFECT_SCALE || modifier->caution > DAK_AFFECT_SCALE ||
        modifier->reserved != 0U) {
        return fail(error, DAK_AFFECT_OUT_OF_RANGE, "modifier delta or reserved bits are outside the supported range");
    }
    return DAK_AFFECT_OK;
}

DakAffectStatus dak_affect_profile_from_style(
    DakAffectStyle style,
    DakAffectProvenance provenance,
    DakAffectProfile *out_profile,
    DakAffectError *error
) {
    clear_error(error);
    if (out_profile == NULL) {
        return fail(error, DAK_AFFECT_INVALID_ARGUMENT, "output profile is required");
    }
    if (style < DAK_AFFECT_STYLE_NEUTRAL || style > DAK_AFFECT_STYLE_ALERT) {
        return fail(error, DAK_AFFECT_UNKNOWN_STYLE, "style must name a registered preset");
    }
    if (provenance < DAK_AFFECT_PROVENANCE_POLICY_DEFAULT ||
        provenance > DAK_AFFECT_PROVENANCE_MIXED) {
        return fail(error, DAK_AFFECT_OUT_OF_RANGE, "provenance is invalid");
    }

    const AffectValues *values = &STYLE_VALUES[(unsigned)style];
    *out_profile = (DakAffectProfile){
        .abi_version = DAK_AFFECT_ABI_VERSION,
        .struct_size = (uint16_t)sizeof *out_profile,
        .valence = values->valence,
        .arousal = values->arousal,
        .intensity = values->intensity,
        .warmth = values->warmth,
        .empathy = values->empathy,
        .directness = values->directness,
        .formality = values->formality,
        .clarity = values->clarity,
        .deescalation = values->deescalation,
        .caution = values->caution,
        .provenance = (uint8_t)provenance,
        .style = (uint8_t)style,
        .reserved = 0U
    };
    return DAK_AFFECT_OK;
}

DakAffectStatus dak_affect_profile_default(
    DakAffectProfile *out_profile, DakAffectError *error
) {
    return dak_affect_profile_from_style(
        DAK_AFFECT_STYLE_NEUTRAL,
        DAK_AFFECT_PROVENANCE_POLICY_DEFAULT,
        out_profile,
        error
    );
}

DakAffectStatus dak_affect_profile_apply_modifier(
    const DakAffectProfile *profile,
    const DakAffectModifier *modifier,
    DakAffectProfile *out_profile,
    DakAffectError *error
) {
    DakAffectProfile base;
    DakAffectModifier delta;

    clear_error(error);
    if (profile == NULL || modifier == NULL || out_profile == NULL) {
        return fail(error, DAK_AFFECT_INVALID_ARGUMENT, "profile, modifier and output are required");
    }
    base = *profile;
    delta = *modifier;
    DakAffectStatus status = dak_affect_profile_validate(&base, error);
    if (status != DAK_AFFECT_OK) return status;
    status = dak_affect_modifier_validate(&delta, error);
    if (status != DAK_AFFECT_OK) return status;

    base.valence = clamp_signed((int32_t)base.valence + delta.valence);
    base.arousal = clamp_unsigned((int32_t)base.arousal + delta.arousal);
    base.intensity = clamp_unsigned((int32_t)base.intensity + delta.intensity);
    base.warmth = clamp_unsigned((int32_t)base.warmth + delta.warmth);
    base.empathy = clamp_unsigned((int32_t)base.empathy + delta.empathy);
    base.directness = clamp_unsigned((int32_t)base.directness + delta.directness);
    base.formality = clamp_unsigned((int32_t)base.formality + delta.formality);
    base.clarity = clamp_unsigned((int32_t)base.clarity + delta.clarity);
    base.deescalation = clamp_unsigned((int32_t)base.deescalation + delta.deescalation);
    base.caution = clamp_unsigned((int32_t)base.caution + delta.caution);
    base.style = (uint8_t)DAK_AFFECT_STYLE_CUSTOM;
    *out_profile = base;
    return DAK_AFFECT_OK;
}

DakAffectStatus dak_affect_profile_blend(
    const DakAffectProfile *left,
    const DakAffectProfile *right,
    uint16_t right_weight,
    DakAffectProfile *out_profile,
    DakAffectError *error
) {
    DakAffectProfile a;
    DakAffectProfile b;

    clear_error(error);
    if (left == NULL || right == NULL || out_profile == NULL) {
        return fail(error, DAK_AFFECT_INVALID_ARGUMENT, "both profiles and output are required");
    }
    if (right_weight > DAK_AFFECT_SCALE) {
        return fail(error, DAK_AFFECT_OUT_OF_RANGE, "blend weight must be between 0 and 1000");
    }
    a = *left;
    b = *right;
    DakAffectStatus status = dak_affect_profile_validate(&a, error);
    if (status != DAK_AFFECT_OK) return status;
    status = dak_affect_profile_validate(&b, error);
    if (status != DAK_AFFECT_OK) return status;

    DakAffectProfile result = a;
    result.valence = blend_signed(a.valence, b.valence, right_weight);
    result.arousal = blend_unsigned(a.arousal, b.arousal, right_weight);
    result.intensity = blend_unsigned(a.intensity, b.intensity, right_weight);
    result.warmth = blend_unsigned(a.warmth, b.warmth, right_weight);
    result.empathy = blend_unsigned(a.empathy, b.empathy, right_weight);
    result.directness = blend_unsigned(a.directness, b.directness, right_weight);
    result.formality = blend_unsigned(a.formality, b.formality, right_weight);
    result.clarity = blend_unsigned(a.clarity, b.clarity, right_weight);
    result.deescalation = blend_unsigned(a.deescalation, b.deescalation, right_weight);
    result.caution = blend_unsigned(a.caution, b.caution, right_weight);
    result.style = (uint8_t)DAK_AFFECT_STYLE_CUSTOM;
    result.provenance = a.provenance == b.provenance
        ? a.provenance : (uint8_t)DAK_AFFECT_PROVENANCE_MIXED;
    *out_profile = result;
    return DAK_AFFECT_OK;
}

DakAffectStatus dak_affect_language_directives(
    const DakAffectProfile *profile,
    DakAffectDirectives *out_directives,
    DakAffectError *error
) {
    DakAffectProfile checked;

    clear_error(error);
    if (profile == NULL || out_directives == NULL) {
        return fail(error, DAK_AFFECT_INVALID_ARGUMENT, "profile and directives output are required");
    }
    checked = *profile;
    DakAffectStatus status = dak_affect_profile_validate(&checked, error);
    if (status != DAK_AFFECT_OK) return status;

    DakAffectDirectives result = {
        .abi_version = DAK_AFFECT_ABI_VERSION,
        .struct_size = (uint16_t)sizeof result,
        .register_level = DAK_AFFECT_REGISTER_PLAIN,
        .sentence_shape = DAK_AFFECT_SENTENCE_BALANCED,
        .expression_level = DAK_AFFECT_EXPRESSION_RESTRAINED,
        .deescalate = checked.deescalation >= 600U ? 1U : 0U,
        .empathy = checked.empathy,
        .directness = checked.directness,
        .clarity = checked.clarity,
        .caution = checked.caution,
        .constraints = DAK_AFFECT_REQUIRED_CONSTRAINTS
    };

    if (checked.formality >= 700U) {
        result.register_level = DAK_AFFECT_REGISTER_FORMAL;
    } else if (checked.formality <= 300U && checked.warmth >= 500U) {
        result.register_level = DAK_AFFECT_REGISTER_CONVERSATIONAL;
    }

    if (checked.directness >= 700U && checked.clarity >= 550U) {
        result.sentence_shape = DAK_AFFECT_SENTENCE_CONCISE;
    } else if (checked.clarity >= 800U && checked.directness < 700U) {
        result.sentence_shape = DAK_AFFECT_SENTENCE_EXPLANATORY;
    }

    if (checked.intensity >= 700U) {
        result.expression_level = DAK_AFFECT_EXPRESSION_EXPRESSIVE;
    } else if (checked.warmth >= 650U || checked.empathy >= 700U) {
        result.expression_level = DAK_AFFECT_EXPRESSION_WARM;
    }

    *out_directives = result;
    return DAK_AFFECT_OK;
}

static int equal_ascii_casefold(const char *left, const char *right) {
    if (left == NULL || right == NULL) return 0;
    while (*left != '\0' && *right != '\0') {
        unsigned char a = (unsigned char)*left;
        unsigned char b = (unsigned char)*right;
        if (tolower(a) != tolower(b)) return 0;
        ++left;
        ++right;
    }
    return *left == '\0' && *right == '\0';
}

DakAffectStatus dak_affect_style_from_name(
    const char *name, DakAffectStyle *out_style, DakAffectError *error
) {
    clear_error(error);
    if (name == NULL || out_style == NULL) {
        return fail(error, DAK_AFFECT_INVALID_ARGUMENT, "style name and output are required");
    }
    for (size_t index = 1U; index < sizeof STYLE_NAMES / sizeof STYLE_NAMES[0]; ++index) {
        if (equal_ascii_casefold(name, STYLE_NAMES[index])) {
            *out_style = (DakAffectStyle)index;
            return DAK_AFFECT_OK;
        }
    }
    return fail(error, DAK_AFFECT_UNKNOWN_STYLE, "unknown affect style preset");
}
