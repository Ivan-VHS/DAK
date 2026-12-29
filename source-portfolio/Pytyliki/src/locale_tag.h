#ifndef PYTYLIKI_NATIVE_LOCALE_TAG_H
#define PYTYLIKI_NATIVE_LOCALE_TAG_H

#include <stddef.h>

#define PL_LOCALE_TAG_MAX_BYTES 255u

typedef enum {
    PL_LOCALE_TAG_OK = 0,
    PL_LOCALE_TAG_INVALID_ARGUMENT,
    PL_LOCALE_TAG_EMPTY,
    PL_LOCALE_TAG_TOO_LONG,
    PL_LOCALE_TAG_MALFORMED,
    PL_LOCALE_TAG_DUPLICATE_SUBTAG
} PlLocaleTagStatus;

typedef struct {
    char value[PL_LOCALE_TAG_MAX_BYTES + 1u];
    size_t length;
} PlLocaleTag;

/* Syntax validation and casing normalization only; no IANA registry lookup. */
PlLocaleTagStatus pl_locale_tag_parse(const char *input, PlLocaleTag *out);
const char *pl_locale_tag_status_name(PlLocaleTagStatus status);

#endif
