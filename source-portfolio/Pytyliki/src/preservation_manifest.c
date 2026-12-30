#include "preservation_manifest.h"
#include "processor_evidence.h"
#include <stdio.h>
#include <string.h>

static int valid_id(const char *id) {
    size_t i;
    if (id == NULL || id[0] == '\0') return 0;
    for (i = 0; i < PL_PRESERVATION_ID_MAX && id[i] != '\0'; ++i) {
        const unsigned char ch = (unsigned char)id[i];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-'))
            return 0;
    }
    return i > 0 && i < PL_PRESERVATION_ID_MAX && id[i] == '\0';
}
static int valid_media(uint32_t value) {
    return value >= PL_PRESERVATION_FILE && value <= PL_PRESERVATION_DATASET;
}
static int valid_digest(const char *value) {
    size_t i;
    if (value == NULL || value[64] != '\0') return 0;
    for (i = 0u; i < 64u; ++i) {
        const unsigned char ch = (unsigned char)value[i];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) return 0;
    }
    return 1;
}
static const char *media_name(uint32_t value) {
    switch (value) {
    case PL_PRESERVATION_FILE: return "file";
    case PL_PRESERVATION_AUDIO: return "audio";
    case PL_PRESERVATION_IMAGE: return "image";
    case PL_PRESERVATION_VIDEO: return "video";
    case PL_PRESERVATION_DOCUMENT: return "document";
    case PL_PRESERVATION_DATASET: return "dataset";
    default: return "unknown";
    }
}
int pl_preservation_measure(const char *asset_id, const void *data, size_t size,
                            uint32_t media_class, pl_preservation_record *output) {
    if (!valid_id(asset_id) || output == NULL || (data == NULL && size != 0u) ||
        !valid_media(media_class)) return -1;
    memset(output, 0, sizeof(*output));
    memcpy(output->asset_id, asset_id, strlen(asset_id) + 1u);
    output->byte_size = (uint64_t)size;
    output->media_class = media_class;
    if (pl_tr_sha256_hex(data, size, output->sha256) != 0) {
        memset(output, 0, sizeof(*output));
        return -1;
    }
    return 0;
}
int pl_preservation_verify(const pl_preservation_record *record,
                           const void *data, size_t size) {
    char digest[PL_TR_SHA256_HEX_SIZE];
    if (record == NULL || !valid_id(record->asset_id) ||
        !valid_media(record->media_class) || (data == NULL && size != 0u) ||
        record->byte_size != (uint64_t)size || !valid_digest(record->sha256) ||
        pl_tr_sha256_hex(data, size, digest) != 0) return -1;
    return strcmp(digest, record->sha256) == 0 ? 0 : 1;
}
size_t pl_preservation_json(const pl_preservation_record *record,
                           char *output, size_t capacity) {
    char buffer[384];
    int length;
    if (record == NULL || !valid_id(record->asset_id) ||
        !valid_media(record->media_class) || record->sha256[64] != '\0')
        return 0u;
    length = snprintf(buffer, sizeof(buffer),
        "{\"schema\":\"pytyliki.preservation-record.v1\","
        "\"asset_id\":\"%s\",\"sha256\":\"%s\","
        "\"byte_size\":%llu,\"media_class\":\"%s\","
        "\"digest_algorithm\":\"sha-256\",\"source_modified\":false}",
        record->asset_id, record->sha256,
        (unsigned long long)record->byte_size, media_name(record->media_class));
    if (length < 0 || (size_t)length >= sizeof(buffer)) return 0u;
    if (output != NULL && capacity > (size_t)length)
        memcpy(output, buffer, (size_t)length + 1u);
    return (size_t)length + 1u;
}
