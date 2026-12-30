#include "initramfs.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint8_t archive[4096];
static uint64_t used;

static void write_hex32(uint8_t *destination, uint32_t value)
{
    static const char digits[] = "0123456789abcdef";

    for (int shift = 28; shift >= 0; shift -= 4) {
        *destination++ = (uint8_t)digits[(value >> shift) & 0x0f];
    }
}

static void align_archive(void)
{
    while ((used & 3u) != 0) {
        archive[used++] = 0;
    }
}

static bool append_entry(const uint8_t *name, uint32_t name_size,
                         uint32_t mode, const uint8_t *data,
                         uint32_t data_size)
{
    const uint32_t fields[13] = {
        1, mode, 0, 0, 1, 0, data_size,
        0, 0, 0, 0, name_size, 0
    };

    if (used + 110 + name_size + data_size + 8 > sizeof(archive)) {
        return false;
    }

    memcpy(archive + used, "070701", 6);
    used += 6;

    for (size_t i = 0; i < 13; ++i) {
        write_hex32(archive + used, fields[i]);
        used += 8;
    }

    memcpy(archive + used, name, name_size);
    used += name_size;
    align_archive();

    if (data_size != 0) {
        memcpy(archive + used, data, data_size);
        used += data_size;
    }
    align_archive();

    return true;
}

static bool finish_archive(void)
{
    static const uint8_t trailer[] = "TRAILER!!!";
    return append_entry(trailer, sizeof(trailer), 0, NULL, 0);
}

static bool validate_one(const uint8_t *name, uint32_t name_size,
                         uint32_t mode, bool expected)
{
    static const uint8_t payload[] = "ok";
    uint64_t entries = 0;
    used = 0;

    if (!append_entry(name, name_size, mode, payload, sizeof(payload) - 1) ||
        !finish_archive()) {
        return false;
    }

    const bool actual = initramfs_validate(archive, used, &entries);
    return actual == expected && (!actual || entries == 1);
}


static bool validate_symlink(const uint8_t *target, uint32_t target_size,
                             bool expected)
{
    static const uint8_t link_name[] = "bin/sh";
    uint64_t entries = 0;
    used = 0;

    if (!append_entry(link_name, sizeof(link_name), 0120777u,
                      target, target_size) || !finish_archive()) {
        return false;
    }

    const bool actual = initramfs_validate(archive, used, &entries);
    return actual == expected && (!actual || entries == 1);
}


static bool test_initramfs_file_read(void)
{
    static const uint8_t init_name[] = "init";
    static const uint8_t regular_payload[] = {'o', 'k'};
    static const uint8_t directory_name[] = "etc";
    static const uint8_t link_name[] = "bin/sh";
    static const uint8_t link_target[] = "busybox";
    static const uint8_t empty_name[] = "empty";
    static const uint8_t duplicate_payload[] = {'x'};
    uint8_t output[8] = {0u};
    uint64_t bytes_read = UINT64_MAX;

    used = 0u;
    if (!append_entry(init_name, sizeof(init_name), 0100755u,
                      regular_payload, sizeof(regular_payload)) ||
        !finish_archive()) {
        return false;
    }
    if (!initramfs_read_file(archive, used, "init", output,
                             sizeof(output), &bytes_read) ||
        bytes_read != sizeof(regular_payload) ||
        output[0] != (uint8_t)'o' || output[1] != (uint8_t)'k') {
        return false;
    }

    memset(output, 0xA5, sizeof(output));
    bytes_read = UINT64_MAX;
    if (initramfs_read_file(archive, used, "init", output, 1u, &bytes_read) ||
        bytes_read != 0u || output[0] != 0xA5u) {
        return false;
    }
    if (initramfs_read_file(archive, used, "init", NULL,
                            sizeof(output), &bytes_read) || bytes_read != 0u) {
        return false;
    }
    if (initramfs_read_file(archive, used, "missing", output,
                            sizeof(output), &bytes_read) || bytes_read != 0u) {
        return false;
    }
    if (initramfs_read_file(archive, used, "../init", output,
                            sizeof(output), &bytes_read) ||
        initramfs_read_file(archive, used, "/init", output,
                            sizeof(output), &bytes_read)) {
        return false;
    }

    used = 0u;
    if (!append_entry(directory_name, sizeof(directory_name), 0040755u,
                      NULL, 0u) || !finish_archive()) {
        return false;
    }
    if (initramfs_read_file(archive, used, "etc", output,
                            sizeof(output), &bytes_read)) {
        return false;
    }

    used = 0u;
    if (!append_entry(link_name, sizeof(link_name), 0120777u,
                      link_target, sizeof(link_target) - 1u) ||
        !finish_archive()) {
        return false;
    }
    if (initramfs_read_file(archive, used, "bin/sh", output,
                            sizeof(output), &bytes_read)) {
        return false;
    }

    used = 0u;
    if (!append_entry(init_name, sizeof(init_name), 0100755u,
                      duplicate_payload, sizeof(duplicate_payload)) ||
        !append_entry(init_name, sizeof(init_name), 0100755u,
                      duplicate_payload, sizeof(duplicate_payload)) ||
        !finish_archive()) {
        return false;
    }
    if (initramfs_read_file(archive, used, "init", output,
                            sizeof(output), &bytes_read)) {
        return false;
    }

    used = 0u;
    if (!append_entry(empty_name, sizeof(empty_name), 0100644u, NULL, 0u) ||
        !finish_archive()) {
        return false;
    }
    bytes_read = UINT64_MAX;
    if (!initramfs_read_file(archive, used, "empty", NULL, 0u, &bytes_read) ||
        bytes_read != 0u) {
        return false;
    }

    bytes_read = UINT64_MAX;
    if (initramfs_read_file(NULL, 0u, "init", output,
                            sizeof(output), &bytes_read) || bytes_read != 0u) {
        return false;
    }
    return true;
}

int main(void)
{
    static const uint8_t regular_name[] = "init";
    static const uint8_t traversal_name[] = "../escape";
    static const uint8_t absolute_name[] = "/etc/passwd";
    static const uint8_t repeated_slash_name[] = "etc//passwd";
    static const uint8_t embedded_nul_name[] = {'i', 'n', 0, 'i', 't', 0};
    static const uint8_t safe_link_target[] = "busybox";
    static const uint8_t escaping_link_target[] = "../../etc/passwd";

    if (!validate_symlink(safe_link_target, sizeof(safe_link_target) - 1, true)) {
        fputs("safe relative symlink was rejected\n", stderr);
        return 1;
    }

    if (!validate_symlink(escaping_link_target, sizeof(escaping_link_target) - 1, false)) {
        fputs("escaping symlink target was accepted\n", stderr);
        return 1;
    }

    if (!validate_one(regular_name, sizeof(regular_name), 0100755u, true)) {
        fputs("valid regular-file archive was rejected\n", stderr);
        return 1;
    }

    if (!validate_one(traversal_name, sizeof(traversal_name), 0100644u, false)) {
        fputs("path traversal was accepted\n", stderr);
        return 1;
    }

    if (!validate_one(absolute_name, sizeof(absolute_name), 0100644u, false)) {
        fputs("absolute archive path was accepted\n", stderr);
        return 1;
    }

    if (!validate_one(repeated_slash_name, sizeof(repeated_slash_name), 0100644u, false)) {
        fputs("empty path component was accepted\n", stderr);
        return 1;
    }

    if (!validate_one(embedded_nul_name, sizeof(embedded_nul_name), 0100644u, false)) {
        fputs("embedded NUL in archive path was accepted\n", stderr);
        return 1;
    }

    if (!validate_one(regular_name, sizeof(regular_name), 0020600u, false)) {
        fputs("character/block device entry was accepted\n", stderr);
        return 1;
    }

    used = 0;
    if (!append_entry(regular_name, sizeof(regular_name), 0100644u, NULL, 0)) {
        fputs("could not construct truncated-archive fixture\n", stderr);
        return 1;
    }

    uint64_t entries = 0;
    if (initramfs_validate(archive, used, &entries)) {
        fputs("archive without trailer was accepted\n", stderr);
        return 1;
    }

    used = 0;
    if (!append_entry(regular_name, sizeof(regular_name), 0100755u,
                      (const uint8_t *)"ok", 2u) || !finish_archive()) {
        fputs("could not construct metadata fixture\\n", stderr);
        return 1;
    }
    duck_initramfs_entry_info metadata;
    if (!initramfs_entry_at(archive, used, 0u, &metadata) ||
        strcmp(metadata.name, "init") != 0 || metadata.file_size != 2u ||
        metadata.mode != 0100755u || metadata.data_offset >= used ||
        initramfs_entry_at(archive, used, 1u, &metadata)) {
        fputs("CPIO metadata enumeration failed\\n", stderr);
        return 1;
    }

    if (!test_initramfs_file_read()) {
        fputs("bounded initramfs file read failed\\n", stderr);
        return 1;
    }

    puts("initramfs validator: all tests passed");
    return 0;
}
