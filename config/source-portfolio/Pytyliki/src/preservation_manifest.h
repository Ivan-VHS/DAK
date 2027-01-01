#ifndef PYTYLIKI_PRESERVATION_MANIFEST_H
#define PYTYLIKI_PRESERVATION_MANIFEST_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define PL_PRESERVATION_ID_MAX 96u
#define PL_PRESERVATION_SHA256_HEX_SIZE 65u
typedef enum {
    PL_PRESERVATION_FILE = 1,
    PL_PRESERVATION_AUDIO = 2,
    PL_PRESERVATION_IMAGE = 3,
    PL_PRESERVATION_VIDEO = 4,
    PL_PRESERVATION_DOCUMENT = 5,
    PL_PRESERVATION_DATASET = 6
} pl_preservation_media_class;
typedef struct {
    char asset_id[PL_PRESERVATION_ID_MAX];
    char sha256[PL_PRESERVATION_SHA256_HEX_SIZE];
    uint64_t byte_size;
    uint32_t media_class;
} pl_preservation_record;
/* Computes content fixity; does not read files or mutate storage. */
int pl_preservation_measure(const char *asset_id, const void *data, size_t size,
                            uint32_t media_class, pl_preservation_record *output);
/* Verifies size and digest against a caller-supplied byte buffer. */
int pl_preservation_verify(const pl_preservation_record *record,
                           const void *data, size_t size);
/* Emits deterministic JSON into caller-owned memory; returns required bytes incl. NUL. */
size_t pl_preservation_json(const pl_preservation_record *record,
                            char *output, size_t capacity);
#ifdef __cplusplus
}
#endif
#endif
