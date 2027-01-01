#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "memento/rift.h"

#include <float.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

#define RIFT_STORE_HEADER_BYTES 32u
#define RIFT_STORE_VERSION 1u
#define RIFT_STORE_PATH_CAP 512u

typedef char rift_double_must_be_binary64[
    (sizeof(double) == sizeof(uint64_t) && FLT_RADIX == 2 && DBL_MANT_DIG == 53) ? 1 : -1
];

static uint16_t read_u16_le(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t read_u32_le(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8u) |
        ((uint32_t)bytes[2] << 16u) |
        ((uint32_t)bytes[3] << 24u);
}

static uint64_t read_u64_le(const uint8_t *bytes)
{
    return (uint64_t)read_u32_le(bytes) |
        ((uint64_t)read_u32_le(bytes + 4u) << 32u);
}

static void write_u16_le(uint8_t *bytes, uint16_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8u);
}

static void write_u32_le(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)value;
    bytes[1] = (uint8_t)(value >> 8u);
    bytes[2] = (uint8_t)(value >> 16u);
    bytes[3] = (uint8_t)(value >> 24u);
}

static void write_u64_le(uint8_t *bytes, uint64_t value)
{
    write_u32_le(bytes, (uint32_t)value);
    write_u32_le(bytes + 4u, (uint32_t)(value >> 32u));
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *bytes, size_t length)
{
    size_t index;
    for (index = 0u; index < length; ++index) {
        unsigned bit;
        crc ^= (uint32_t)bytes[index];
        for (bit = 0u; bit < 8u; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1u) ^ (UINT32_C(0xedb88320) & mask);
        }
    }
    return crc;
}

static int write_bytes(FILE *file, const void *data, size_t length, uint32_t *crc)
{
    if (length != 0u && fwrite(data, 1u, length, file) != length) return 0;
    *crc = crc32_update(*crc, (const uint8_t *)data, length);
    return 1;
}

static int read_bytes(FILE *file, void *data, size_t length, uint32_t *crc)
{
    if (length != 0u && fread(data, 1u, length, file) != length) return 0;
    *crc = crc32_update(*crc, (const uint8_t *)data, length);
    return 1;
}

static int write_u8(FILE *file, uint8_t value, uint32_t *crc)
{
    return write_bytes(file, &value, sizeof(value), crc);
}

static int write_u32(FILE *file, uint32_t value, uint32_t *crc)
{
    uint8_t bytes[4];
    write_u32_le(bytes, value);
    return write_bytes(file, bytes, sizeof(bytes), crc);
}

static int write_u64(FILE *file, uint64_t value, uint32_t *crc)
{
    uint8_t bytes[8];
    write_u64_le(bytes, value);
    return write_bytes(file, bytes, sizeof(bytes), crc);
}

static int read_u8(FILE *file, uint8_t *value, uint32_t *crc)
{
    return read_bytes(file, value, sizeof(*value), crc);
}

static int read_u32(FILE *file, uint32_t *value, uint32_t *crc)
{
    uint8_t bytes[4];
    if (!read_bytes(file, bytes, sizeof(bytes), crc)) return 0;
    *value = read_u32_le(bytes);
    return 1;
}

static int read_u64(FILE *file, uint64_t *value, uint32_t *crc)
{
    uint8_t bytes[8];
    if (!read_bytes(file, bytes, sizeof(bytes), crc)) return 0;
    *value = read_u64_le(bytes);
    return 1;
}

static uint64_t double_bits(double value)
{
    uint64_t bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static double bits_double(uint64_t bits)
{
    double value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

static int write_sticker(FILE *file, const rift_sticker *sticker, uint32_t *crc)
{
    size_t index;
    if (!write_bytes(file, sticker->id, sizeof(sticker->id), crc) ||
        !write_bytes(file, sticker->title, sizeof(sticker->title), crc) ||
        !write_bytes(file, sticker->body, sizeof(sticker->body), crc) ||
        !write_u64(file, sticker->created_ms, crc) ||
        !write_u64(file, sticker->updated_ms, crc) ||
        !write_u64(file, sticker->due_epoch_ms, crc) ||
        !write_u64(file, sticker->half_life_ms, crc) ||
        !write_u64(file, double_bits(sticker->mass), crc) ||
        !write_u64(file, double_bits(sticker->position_x), crc) ||
        !write_u64(file, double_bits(sticker->position_y), crc) ||
        !write_u32(file, (uint32_t)(int32_t)sticker->priority, crc) ||
        !write_u8(file, sticker->tag_count, crc) ||
        !write_u8(file, sticker->type, crc) ||
        !write_u8(file, sticker->status, crc)) return 0;

    for (index = 0u; index < (size_t)sticker->tag_count; ++index) {
        if (!write_bytes(file, sticker->tags[index],
                         sizeof(sticker->tags[index]), crc)) return 0;
    }
    return 1;
}

static int read_sticker(FILE *file, rift_sticker *sticker, uint32_t *crc)
{
    uint64_t mass;
    uint64_t position_x;
    uint64_t position_y;
    uint32_t priority;
    size_t index;

    memset(sticker, 0, sizeof(*sticker));
    if (!read_bytes(file, sticker->id, sizeof(sticker->id), crc) ||
        !read_bytes(file, sticker->title, sizeof(sticker->title), crc) ||
        !read_bytes(file, sticker->body, sizeof(sticker->body), crc) ||
        !read_u64(file, &sticker->created_ms, crc) ||
        !read_u64(file, &sticker->updated_ms, crc) ||
        !read_u64(file, &sticker->due_epoch_ms, crc) ||
        !read_u64(file, &sticker->half_life_ms, crc) ||
        !read_u64(file, &mass, crc) ||
        !read_u64(file, &position_x, crc) ||
        !read_u64(file, &position_y, crc) ||
        !read_u32(file, &priority, crc) ||
        !read_u8(file, &sticker->tag_count, crc) ||
        !read_u8(file, &sticker->type, crc) ||
        !read_u8(file, &sticker->status, crc)) return 0;

    if (sticker->tag_count > RIFT_MAX_TAGS || priority > (uint32_t)INT_MAX) return 0;
    sticker->mass = bits_double(mass);
    sticker->position_x = bits_double(position_x);
    sticker->position_y = bits_double(position_y);
    sticker->priority = (int)priority;

    for (index = 0u; index < (size_t)sticker->tag_count; ++index) {
        if (!read_bytes(file, sticker->tags[index],
                        sizeof(sticker->tags[index]), crc)) return 0;
    }
    return rift_sticker_validate(sticker) == RIFT_OK;
}

static void make_header(uint8_t header[RIFT_STORE_HEADER_BYTES],
                        uint32_t count, uint64_t revision,
                        uint64_t last_sync_ms, uint32_t checksum)
{
    memset(header, 0, RIFT_STORE_HEADER_BYTES);
    header[0] = (uint8_t)'M';
    header[1] = (uint8_t)'R';
    header[2] = (uint8_t)'T';
    header[3] = (uint8_t)'F';
    write_u16_le(header + 4u, RIFT_STORE_VERSION);
    write_u16_le(header + 6u, 0u);
    write_u32_le(header + 8u, count);
    write_u64_le(header + 12u, revision);
    write_u64_le(header + 20u, last_sync_ms);
    write_u32_le(header + 28u, checksum);
}

static FILE *open_read(const char *path)
{
#ifdef _WIN32
    FILE *file = NULL;
    if (fopen_s(&file, path, "rb") != 0) return NULL;
    return file;
#else
    return fopen(path, "rb");
#endif
}

static FILE *open_exclusive_write(const char *path)
{
#ifdef _WIN32
    FILE *file = NULL;
    if (fopen_s(&file, path, "wbx") != 0) return NULL;
    return file;
#else
    return fopen(path, "wbx");
#endif
}

static int flush_durable(FILE *file)
{
    if (fflush(file) != 0) return 0;
#ifdef _WIN32
    return _commit(_fileno(file)) == 0;
#else
    return fsync(fileno(file)) == 0;
#endif
}

static int replace_file(const char *temporary, const char *destination)
{
#ifdef _WIN32
    return MoveFileExA(temporary, destination,
                       MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporary, destination) == 0;
#endif
}

static void remove_file(const char *path)
{
    (void)remove(path);
}

rift_result rift_workspace_save(const char *path, const rift_workspace *workspace)
{
    char temporary[RIFT_STORE_PATH_CAP];
    uint8_t header[RIFT_STORE_HEADER_BYTES];
    uint32_t crc = UINT32_MAX;
    size_t index;
    size_t path_length;
    FILE *file;
    int failed = 0;

    if (path == NULL || workspace == NULL || workspace->count > RIFT_MAX_STICKERS) {
        return RIFT_INVALID_ARGUMENT;
    }
    path_length = strlen(path);
    if (path_length == 0u ||
        path_length + sizeof(".tmp") > sizeof(temporary)) return RIFT_INVALID_ARGUMENT;
    (void)snprintf(temporary, sizeof(temporary), "%s.tmp", path);

    for (index = 0u; index < workspace->count; ++index) {
        const rift_sticker *sticker = &workspace->stickers[index];
        if (rift_sticker_validate(sticker) != RIFT_OK ||
            rift_workspace_find(workspace, sticker->id) != sticker) {
            return RIFT_INVALID_STICKER;
        }
    }

    file = open_exclusive_write(temporary);
    if (file == NULL) return RIFT_IO_ERROR;
    make_header(header, (uint32_t)workspace->count,
                workspace->revision, workspace->last_sync_ms, 0u);
    crc = crc32_update(crc, header, RIFT_STORE_HEADER_BYTES - sizeof(uint32_t));
    if (fwrite(header, 1u, sizeof(header), file) != sizeof(header)) failed = 1;

    for (index = 0u; !failed && index < workspace->count; ++index) {
        if (!write_sticker(file, &workspace->stickers[index], &crc)) failed = 1;
    }

    if (!failed) {
        make_header(header, (uint32_t)workspace->count,
                    workspace->revision, workspace->last_sync_ms,
                    crc ^ UINT32_MAX);
        if (fseek(file, 0L, SEEK_SET) != 0 ||
            fwrite(header, 1u, sizeof(header), file) != sizeof(header)) failed = 1;
    }
    if (!failed && !flush_durable(file)) failed = 1;
    if (fclose(file) != 0) failed = 1;

    if (failed) {
        remove_file(temporary);
        return RIFT_IO_ERROR;
    }
    if (!replace_file(temporary, path)) {
        remove_file(temporary);
        return RIFT_IO_ERROR;
    }
    return RIFT_OK;
}

rift_result rift_workspace_load(const char *path, rift_workspace *workspace)
{
    uint8_t header[RIFT_STORE_HEADER_BYTES];
    uint32_t count;
    uint32_t expected_crc;
    uint32_t crc = UINT32_MAX;
    uint64_t revision;
    uint64_t last_sync_ms;
    FILE *file;
    rift_workspace *candidate;
    size_t index;
    int trailing;
    rift_result result = RIFT_CORRUPT_STORE;

    if (path == NULL || workspace == NULL || path[0] == '\0' ||
        strlen(path) >= RIFT_STORE_PATH_CAP) {
        return RIFT_INVALID_ARGUMENT;
    }
    file = open_read(path);
    if (file == NULL) return RIFT_IO_ERROR;

    if (fread(header, 1u, sizeof(header), file) != sizeof(header)) {
        const int read_error = ferror(file);
        (void)fclose(file);
        return read_error ? RIFT_IO_ERROR : RIFT_CORRUPT_STORE;
    }
    if (header[0] != (uint8_t)'M' || header[1] != (uint8_t)'R' ||
        header[2] != (uint8_t)'T' || header[3] != (uint8_t)'F' ||
        read_u16_le(header + 4u) != RIFT_STORE_VERSION ||
        read_u16_le(header + 6u) != 0u) {
        (void)fclose(file);
        return RIFT_CORRUPT_STORE;
    }

    count = read_u32_le(header + 8u);
    revision = read_u64_le(header + 12u);
    last_sync_ms = read_u64_le(header + 20u);
    expected_crc = read_u32_le(header + 28u);
    crc = crc32_update(crc, header, RIFT_STORE_HEADER_BYTES - sizeof(uint32_t));
    if (count > RIFT_MAX_STICKERS) {
        (void)fclose(file);
        return RIFT_CORRUPT_STORE;
    }

    candidate = (rift_workspace *)calloc(1u, sizeof(*candidate));
    if (candidate == NULL) {
        (void)fclose(file);
        return RIFT_LIMIT_REACHED;
    }
    rift_workspace_init(candidate);

    for (index = 0u; index < (size_t)count; ++index) {
        rift_sticker sticker;
        if (!read_sticker(file, &sticker, &crc) ||
            rift_workspace_find(candidate, sticker.id) != NULL) {
            goto load_done;
        }
        candidate->stickers[index] = sticker;
        ++candidate->count;
    }

    trailing = fgetc(file);
    if (trailing != EOF || ferror(file) ||
        (crc ^ UINT32_MAX) != expected_crc) goto load_done;
    if (fclose(file) != 0) {
        file = NULL;
        result = RIFT_IO_ERROR;
        goto finish;
    }
    file = NULL;
    candidate->revision = revision;
    candidate->last_sync_ms = last_sync_ms;
    memcpy(workspace, candidate, sizeof(*workspace));
    result = RIFT_OK;
    goto finish;

load_done:
    if (ferror(file)) result = RIFT_IO_ERROR;
    (void)fclose(file);
    file = NULL;
finish:
    free(candidate);
    return result;
}
