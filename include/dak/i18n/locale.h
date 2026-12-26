#ifndef DAK_I18N_LOCALE_H
#define DAK_I18N_LOCALE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_I18N_LOCALE_TAG_MAX 64U
#define DAK_I18N_LOCALE_CHAIN_MAX 40U

typedef enum dak_i18n_status {
    DAK_I18N_OK = 0,
    DAK_I18N_INVALID_ARGUMENT,
    DAK_I18N_INVALID_TAG,
    DAK_I18N_BUFFER_TOO_SMALL,
    DAK_I18N_NOT_FOUND
} dak_i18n_status;

typedef enum dak_i18n_direction {
    DAK_I18N_DIRECTION_LTR = 0,
    DAK_I18N_DIRECTION_RTL = 1
} dak_i18n_direction;

/* Catalog adapters return a borrowed UTF-8 string or NULL when the key is absent. */
typedef const char *(*dak_i18n_lookup_fn)(
    void *context, const char *locale_tag, const char *message_id
);

/* Canonicalizes casing and known legacy aliases without allocating memory. */
dak_i18n_status dak_i18n_locale_normalize(
    const char *input, char *output, size_t output_capacity
);

/* Validates a well-formed BCP-47 language tag using bounded ASCII parsing. */
int dak_i18n_locale_is_valid(const char *locale_tag);

/* Uses the registry RTL language metadata compiled into the native runtime. */
dak_i18n_direction dak_i18n_locale_direction(const char *locale_tag);

/* Produces exact -> parent -> source tags. Count is zeroed on failure. */
dak_i18n_status dak_i18n_locale_fallback_chain(
    const char *requested_tag,
    const char *source_tag,
    char output[][DAK_I18N_LOCALE_TAG_MAX],
    size_t output_capacity,
    size_t *output_count
);

/* Resolves a message through the fallback chain and copies it into caller storage. */
dak_i18n_status dak_i18n_translate(
    const char *requested_tag,
    const char *source_tag,
    const char *message_id,
    dak_i18n_lookup_fn lookup,
    void *lookup_context,
    char *output,
    size_t output_capacity,
    char *resolved_locale,
    size_t resolved_locale_capacity
);

#ifdef __cplusplus
}
#endif

#endif
