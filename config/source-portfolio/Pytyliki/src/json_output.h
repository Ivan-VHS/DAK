#ifndef PYTYLIKI_JSON_OUTPUT_H
#define PYTYLIKI_JSON_OUTPUT_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Write one valid JSON string value. A null input is serialized as an empty string. */
int pl_json_write_string(FILE *output, const char *value);

#ifdef __cplusplus
}
#endif

#endif
