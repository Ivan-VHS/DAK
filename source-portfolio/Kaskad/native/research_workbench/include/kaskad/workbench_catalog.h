#ifndef KASKAD_WORKBENCH_CATALOG_H
#define KASKAD_WORKBENCH_CATALOG_H

#include <stddef.h>

typedef enum kw_source_kind {
    KW_SOURCE_FILE = 0,
    KW_SOURCE_FUNCTION_CATALOG
} kw_source_kind;

typedef struct kw_source {
    const char *id;
    const char *title;
    const char *path;
    const char *area;
    const char *boundary;
    kw_source_kind kind;
} kw_source;

const kw_source *kw_catalog_sources(size_t *count);
const kw_source *kw_catalog_find(const char *id);
int kw_catalog_validate(void);

#endif
