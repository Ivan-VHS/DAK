#ifndef PYTYLIKI_LINGUISTIC_SYSTEM_H
#define PYTYLIKI_LINGUISTIC_SYSTEM_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PYTYLIKI_LINGUISTIC_SYSTEM_ABI_VERSION 1u

typedef struct {
    const char *id;
    const char *label;
    const char *category;
    const char *definition;
    const char *broader_id;
    const char *const *aliases;
    size_t alias_count;
} pl_linguistic_concept_v1;

/* Read-only static catalogue. Returned pointers remain valid for process lifetime. */
size_t pl_linguistic_system_count(void);
const pl_linguistic_concept_v1 *pl_linguistic_system_at(size_t index);
const pl_linguistic_concept_v1 *pl_linguistic_system_find_id(const char *id);

/*
 * Exact label/alias lookup. ASCII letters are case-insensitive; non-ASCII UTF-8
 * bytes are compared exactly. Returns the total number of matches, even when
 * matches is NULL or capacity is smaller. Polysemous aliases may return >1.
 */
size_t pl_linguistic_system_lookup(
    const char *label,
    const pl_linguistic_concept_v1 **matches,
    size_t capacity
);

/* Checks identifiers, aliases, parent references and hierarchy cycles. */
int pl_linguistic_system_validate(void);

#ifdef __cplusplus
}
#endif

#endif
