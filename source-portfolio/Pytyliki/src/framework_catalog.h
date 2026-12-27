#ifndef PYTYLIKI_FRAMEWORK_CATALOG_H
#define PYTYLIKI_FRAMEWORK_CATALOG_H

#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_FRAMEWORK_CATALOG_VERSION 1u
#define PL_FRAMEWORK_CATALOG_LIMIT 43u

typedef enum {
    PL_FRAMEWORK_IMPLEMENTED = 0,
    PL_FRAMEWORK_PARTIAL,
    PL_FRAMEWORK_IN_REVIEW,
    PL_FRAMEWORK_PEER,
    PL_FRAMEWORK_PLANNED
} pl_framework_status;

typedef struct {
    const char *id;
    const char *name;
    const char *domain;
    pl_framework_status status;
    const char *summary;
    const char *evidence;
    const char *dependencies;
} pl_framework_descriptor;

size_t pl_framework_catalog_count(void);
const pl_framework_descriptor *pl_framework_catalog_at(size_t index);
const pl_framework_descriptor *pl_framework_catalog_find(const char *id);
const char *pl_framework_status_name(pl_framework_status status);
int pl_framework_catalog_validate(void);
int pl_framework_catalog_write_json(FILE *output);

#ifdef __cplusplus
}
#endif

#endif
