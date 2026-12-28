#include "duckos/kernel.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <string.h>

static size_t serial_bytes;

void duckos_serial_write(const char *text)
{
    if (text != NULL) serial_bytes += strlen(text);
}

void duckos_serial_u64(uint64_t value) { (void)value; }
void duckos_serial_hex(uint64_t value) { (void)value; }

int main(void)
{
    char content[64] = {0};
    static const char expected[] = "DuckOS kernel is running.\n";
    int64_t reader;
    int64_t truncate_fd;
    int64_t descriptors[29];

    duckos_vfs_init();
    reader = duckos_vfs_open("/init.txt", 0u);
    assert(reader >= 3);
    assert(duckos_vfs_read(reader, content, sizeof(content)) ==
           (int64_t)(sizeof(expected) - 1u));
    assert(memcmp(content, expected, sizeof(expected) - 1u) == 0);
    assert(duckos_vfs_close(reader) == 0);

    assert(duckos_vfs_open("/../escape", 1u) == -1);
    assert(duckos_vfs_open("/tmp//bad", 1u) == -1);
    assert(duckos_vfs_open("/tmp/", 1u) == -1);
    assert(duckos_vfs_open("/tmp/.", 1u) == -1);
    assert(duckos_vfs_open("relative", 1u) == -1);
    assert(duckos_vfs_open("/missing", 0u) == -2);

    /* An existing reader can be positioned beyond a later truncation. */
    reader = duckos_vfs_open("/init.txt", 0u);
    assert(reader >= 3);
    assert(duckos_vfs_read(reader, content, 8u) == 8);
    truncate_fd = duckos_vfs_open("/init.txt", 1u);
    assert(truncate_fd >= 3);
    assert(duckos_vfs_close(truncate_fd) == 0);
    assert(duckos_vfs_read(reader, content, sizeof(content)) == 0);
    assert(duckos_vfs_close(reader) == 0);

    /* Refill the file, exhaust all descriptors, then ensure failed write-open
       leaves the existing bytes intact instead of truncating before failure. */
    {
        int64_t writer = duckos_vfs_open("/init.txt", 1u);
        assert(writer >= 3);
        assert(duckos_vfs_write(writer, expected, sizeof(expected) - 1u) ==
               (int64_t)(sizeof(expected) - 1u));
        assert(duckos_vfs_close(writer) == 0);
    }
    for (size_t index = 0u; index < 29u; ++index) {
        descriptors[index] = duckos_vfs_open("/init.txt", 0u);
        assert(descriptors[index] >= 3);
    }
    assert(duckos_vfs_open("/init.txt", 1u) == -4);
    memset(content, 0, sizeof(content));
    assert(duckos_vfs_read(descriptors[0], content, sizeof(content)) ==
           (int64_t)(sizeof(expected) - 1u));
    assert(memcmp(content, expected, sizeof(expected) - 1u) == 0);
    for (size_t index = 0u; index < 29u; ++index)
        assert(duckos_vfs_close(descriptors[index]) == 0);

    /* Standard-output byte counts must fit the signed return type. */
    assert(duckos_vfs_write(1, "x", (uint64_t)INT64_MAX + 1u) == -1);
    assert(serial_bytes == 0u);
    return 0;
}
