#include "duck_vfs.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

static int test_vfs(void)
{
    duck_vfs vfs;
    duck_vfs_stat stat;
    duck_vfs_dirent entry;
    uint64_t handle = 0u;
    size_t count = 0u;
    uint32_t cursor = 0u;
    uint32_t iteration;
    char output[16] = {0};
    const char message[] = "duck-vfs";

    duck_vfs_init(&vfs);
    CHECK(duck_vfs_mkdir(&vfs, "/etc") == DUCK_VFS_OK);
    CHECK(duck_vfs_mkdir(&vfs, "/etc/config") == DUCK_VFS_OK);
    CHECK(duck_vfs_create_file(&vfs, "/etc/config/system.conf", 64u,
                               DUCK_VFS_READ_CAP, DUCK_VFS_WRITE_CAP) == DUCK_VFS_OK);
    CHECK(duck_vfs_create_file(&vfs, "/etc/../escape", 32u, 0u, 0u) == DUCK_VFS_INVALID_PATH);
    CHECK(duck_vfs_open(&vfs, "/etc/config/system.conf",
                        DUCK_VFS_OPEN_WRITE | DUCK_VFS_OPEN_READ,
                        42u, DUCK_VFS_READ_CAP, &handle) == DUCK_VFS_PERMISSION_DENIED);
    CHECK(duck_vfs_open(&vfs, "/etc/config/system.conf",
                        DUCK_VFS_OPEN_WRITE | DUCK_VFS_OPEN_READ,
                        42u, DUCK_VFS_READ_CAP | DUCK_VFS_WRITE_CAP, &handle) == DUCK_VFS_OK);
    CHECK(duck_vfs_write(&vfs, handle, 42u, message, sizeof(message), &count) == DUCK_VFS_OK);
    CHECK(count == sizeof(message));
    CHECK(duck_vfs_close(&vfs, handle, 42u) == DUCK_VFS_OK);
    CHECK(duck_vfs_open(&vfs, "/etc/config/system.conf", DUCK_VFS_OPEN_READ,
                        43u, DUCK_VFS_READ_CAP, &handle) == DUCK_VFS_OK);
    CHECK(duck_vfs_read(&vfs, handle, 44u, output, sizeof(output), &count) == DUCK_VFS_BAD_HANDLE);
    CHECK(duck_vfs_read(&vfs, handle, 43u, output, sizeof(output), &count) == DUCK_VFS_OK);
    CHECK(count == sizeof(message) && strcmp(output, message) == 0);
    CHECK(duck_vfs_unlink(&vfs, "/etc/config/system.conf") == DUCK_VFS_BUSY);
    CHECK(duck_vfs_seek(&vfs, handle, 43u, 65u) == DUCK_VFS_NO_SPACE);
    CHECK(duck_vfs_stat_path(&vfs, "/etc/config/system.conf", &stat) == DUCK_VFS_OK);
    CHECK(stat.size == sizeof(message) && stat.type == DUCK_VFS_REGULAR);
    CHECK(duck_vfs_close(&vfs, handle, 43u) == DUCK_VFS_OK);

    cursor = 0u;
    CHECK(duck_vfs_readdir(&vfs, "/etc", &cursor, &entry) == DUCK_VFS_OK);
    CHECK(strcmp(entry.name, "config") == 0 && entry.type == DUCK_VFS_DIRECTORY);
    CHECK(duck_vfs_readdir(&vfs, "/etc", &cursor, &entry) == DUCK_VFS_NOT_FOUND);
    CHECK(duck_vfs_unlink(&vfs, "/etc") == DUCK_VFS_NOT_EMPTY);
    CHECK(duck_vfs_unlink(&vfs, "/etc/config/system.conf") == DUCK_VFS_OK);
    CHECK(duck_vfs_create_file(&vfs, "/etc/config/system.conf", 32u,
                               DUCK_VFS_READ_CAP, DUCK_VFS_WRITE_CAP) == DUCK_VFS_OK);
    for (iteration = 0u; iteration < 300u; ++iteration) {
        CHECK(duck_vfs_open(&vfs, "/etc/config/system.conf", DUCK_VFS_OPEN_READ,
                            90u, DUCK_VFS_READ_CAP, &handle) == DUCK_VFS_OK);
        CHECK(duck_vfs_close(&vfs, handle, 90u) == DUCK_VFS_OK);
    }
    CHECK(duck_vfs_unlink(&vfs, "/etc/config/system.conf") == DUCK_VFS_OK);
    CHECK(duck_vfs_unlink(&vfs, "/etc/config") == DUCK_VFS_OK);
    CHECK(duck_vfs_unlink(&vfs, "/etc") == DUCK_VFS_OK);
    return 1;
}

int main(void)
{
    if (!test_vfs()) return 1;
    puts("Duck VFS tests: ok");
    return 0;
}
