#ifndef DAK_REAPER_AFFECT_H
#define DAK_REAPER_AFFECT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_AFFECT_ABI_VERSION 1U
#define DAK_AFFECT_SCALE 1000
#define DAK_AFFECT_PROFILE_FIELDS 10U

typedef enum {
    DAK_AFFECT_OK = 0,
    DAK_AFFECT_INVALID_ARGUMENT,
    DAK_AFFECT_UNSUPPORTED_VERSION,
    DAK_AFFECT_INVALID_SIZE,
    DAK_AFFECT_OUT_OF_RANGE,
    DAK_AFFECT_UNKNOWN_STYLE
} DakAffectStatus;

typedef enum {
    DAK_AFFECT_STYLE_CUSTOM = 0,
    DAK_AFFECT_STYLE_NEUTRAL = 1,
    DAK_AFFECT_STYLE_CALM,
    DAK_AFFECT_STYLE_SUPPORTIVE,
    DAK_AFFECT_STYLE_ENCOURAGING,
    DAK_AFFECT_STYLE_EMPATHETIC,
    DAK_AFFECT_STYLE_ASSERTIVE,
    DAK_AFFECT_STYLE_DEESCALATING,
    DAK_AFFECT_STYLE_FORMAL,
    DAK_AFFECT_STYLE_FOCUSED,
    DAK_AFFECT_STYLE_ALERT
} DakAffectStyle;

typedef enum {
    DAK_AFFECT_PROVENANCE_POLICY_DEFAULT = 0,
    DAK_AFFECT_PROVENANCE_USER_SELECTED,
    DAK_AFFECT_PROVENANCE_APPLICATION_SELECTED,
    DAK_AFFECT_PROVENANCE_MIXED
} DakAffectProvenance;

/*
 * Values are fixed-point thousandths. Valence is signed [-1000, 1000];
 * all other channels are [0, 1000]. These describe an output style only.
 * They are not measurements or inferences about a person's mental state.
 */
typedef struct {
    uint16_t abi_version;
    uint16_t struct_size;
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
    uint8_t provenance;
    uint8_t style;
    uint16_t reserved;
} DakAffectProfile;

/* A modifier is a signed delta for each profile channel. */
typedef struct {
    uint16_t abi_version;
    uint16_t struct_size;
    int16_t valence;
    int16_t arousal;
    int16_t intensity;
    int16_t warmth;
    int16_t empathy;
    int16_t directness;
    int16_t formality;
    int16_t clarity;
    int16_t deescalation;
    int16_t caution;
    uint16_t reserved;
} DakAffectModifier;

typedef enum {
    DAK_AFFECT_REGISTER_PLAIN = 0,
    DAK_AFFECT_REGISTER_CONVERSATIONAL,
    DAK_AFFECT_REGISTER_FORMAL
} DakAffectRegister;

typedef enum {
    DAK_AFFECT_SENTENCE_CONCISE = 0,
    DAK_AFFECT_SENTENCE_BALANCED,
    DAK_AFFECT_SENTENCE_EXPLANATORY
} DakAffectSentenceShape;

typedef enum {
    DAK_AFFECT_EXPRESSION_RESTRAINED = 0,
    DAK_AFFECT_EXPRESSION_WARM,
    DAK_AFFECT_EXPRESSION_EXPRESSIVE
} DakAffectExpression;

typedef enum {
    DAK_AFFECT_CONSTRAINT_NO_SYSTEM_EMOTION_CLAIMS = UINT32_C(1) << 0,
    DAK_AFFECT_CONSTRAINT_NO_COERCION = UINT32_C(1) << 1,
    DAK_AFFECT_CONSTRAINT_NO_SHAME = UINT32_C(1) << 2,
    DAK_AFFECT_CONSTRAINT_NO_SENSITIVE_INFERENCE = UINT32_C(1) << 3,
    DAK_AFFECT_CONSTRAINT_NO_AUTOMATIC_USER_STATE_INFERENCE = UINT32_C(1) << 4
} DakAffectConstraint;

#define DAK_AFFECT_REQUIRED_CONSTRAINTS ( \
    DAK_AFFECT_CONSTRAINT_NO_SYSTEM_EMOTION_CLAIMS | \
    DAK_AFFECT_CONSTRAINT_NO_COERCION | \
    DAK_AFFECT_CONSTRAINT_NO_SHAME | \
    DAK_AFFECT_CONSTRAINT_NO_SENSITIVE_INFERENCE | \
    DAK_AFFECT_CONSTRAINT_NO_AUTOMATIC_USER_STATE_INFERENCE)

typedef struct {
    uint16_t abi_version;
    uint16_t struct_size;
    uint8_t register_level;
    uint8_t sentence_shape;
    uint8_t expression_level;
    uint8_t deescalate;
    uint16_t empathy;
    uint16_t directness;
    uint16_t clarity;
    uint16_t caution;
    uint32_t constraints;
} DakAffectDirectives;

typedef struct {
    DakAffectStatus status;
    char message[128];
} DakAffectError;

DakAffectStatus dak_affect_profile_default(
    DakAffectProfile *out_profile, DakAffectError *error
);
DakAffectStatus dak_affect_profile_from_style(
    DakAffectStyle style,
    DakAffectProvenance provenance,
    DakAffectProfile *out_profile,
    DakAffectError *error
);
DakAffectStatus dak_affect_profile_validate(
    const DakAffectProfile *profile, DakAffectError *error
);
DakAffectStatus dak_affect_modifier_validate(
    const DakAffectModifier *modifier, DakAffectError *error
);
DakAffectStatus dak_affect_profile_apply_modifier(
    const DakAffectProfile *profile,
    const DakAffectModifier *modifier,
    DakAffectProfile *out_profile,
    DakAffectError *error
);
DakAffectStatus dak_affect_profile_blend(
    const DakAffectProfile *left,
    const DakAffectProfile *right,
    uint16_t right_weight,
    DakAffectProfile *out_profile,
    DakAffectError *error
);
DakAffectStatus dak_affect_language_directives(
    const DakAffectProfile *profile,
    DakAffectDirectives *out_directives,
    DakAffectError *error
);
DakAffectStatus dak_affect_style_from_name(
    const char *name, DakAffectStyle *out_style, DakAffectError *error
);
const char *dak_affect_style_name(DakAffectStyle style);
const char *dak_affect_status_name(DakAffectStatus status);

#ifdef __cplusplus
}
#endif

#endif
