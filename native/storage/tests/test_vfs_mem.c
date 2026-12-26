#include "dak/storage/vfs.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_create_permissions_and_directory_listing(void)
{
    dak_vfs vfs;
    uint32_t home_id = 0u;
    uint32_t user_id = 0u;
    uint32_t file_id = 0u;
    uint8_t storage[32] = {0};
    dak_vfs_dirent entries[2];
    size_t entry_count = 0u;

    CHECK(dak_vfs_init(&vfs) == DAK_VFS_OK);
    CHECK(dak_vfs_mkdir(&vfs, 1u, "/home", 42u, UINT32_C(0755), &home_id) ==
          DAK_VFS_OK);
    CHECK(dak_vfs_mkdir(&vfs, 42u, "/home/user", 42u, UINT32_C(0750), &user_id) ==
          DAK_VFS_OK);
    CHECK(dak_vfs_create_file(&vfs, 42u, "/home/user/report.txt", 42u,
                              UINT32_C(0640), storage, sizeof(storage), &file_id) ==
          DAK_VFS_OK);
    CHECK(home_id != 0u && user_id != 0u && file_id != 0u);
    CHECK(dak_vfs_create_file(&vfs, 7u, "/home/user/forbidden.txt", 7u,
                              UINT32_C(0600), storage, sizeof(storage), &file_id) ==
          DAK_VFS_PERMISSION_DENIED);
    CHECK(dak_vfs_create_file(&vfs, 42u, "/home/user/report.txt", 42u,
                              UINT32_C(0600), storage, sizeof(storage), &file_id) ==
          DAK_VFS_ALREADY_EXISTS);
    CHECK(dak_vfs_list_directory(&vfs, 42u, "/home/user", NULL, 0u, &entry_count) ==
          DAK_VFS_CAPACITY);
    CHECK(entry_count == 1u);
    CHECK(dak_vfs_list_directory(&vfs, 42u, "/home/user", entries, 2u, &entry_count) ==
          DAK_VFS_OK);
    CHECK(entry_count == 1u);
    CHECK(strcmp(entries[0].name, "report.txt") == 0);
    CHECK(dak_vfs_list_directory(&vfs, 7u, "/home/user", entries, 2u, &entry_count) ==
          DAK_VFS_PERMISSION_DENIED);
    return 1;
}

static int test_file_handles_read_write_and_ownership(void)
{
    dak_vfs vfs;
    uint8_t storage[16] = {0};
    uint32_t file_id = 0u;
    uint32_t handle = 0u;
    size_t written = 0u;
    size_t read = 0u;
    char buffer[16] = {0};
    dak_vfs_stat info;

    CHECK(dak_vfs_init(&vfs) == DAK_VFS_OK);
    CHECK(dak_vfs_mkdir(&vfs, 1u, "/users", 42u, UINT32_C(0755), &file_id) ==
          DAK_VFS_OK);
    CHECK(dak_vfs_create_file(&vfs, 42u, "/users/data.bin", 42u,
                              UINT32_C(0600), storage, sizeof(storage), &file_id) ==
          DAK_VFS_OK);
    CHECK(dak_vfs_open(&vfs, 7u, "/users/data.bin",
                       DAK_VFS_OPEN_READ, &handle) == DAK_VFS_PERMISSION_DENIED);
    CHECK(dak_vfs_open(&vfs, 42u, "/users/data.bin",
                       DAK_VFS_OPEN_READ | DAK_VFS_OPEN_WRITE, &handle) == DAK_VFS_OK);
    CHECK(dak_vfs_read(&vfs, 7u, handle, buffer, sizeof(buffer), &read) ==
          DAK_VFS_PERMISSION_DENIED);
    CHECK(dak_vfs_write(&vfs, 42u, handle, "Duck", 4u, &written) == DAK_VFS_OK);
    CHECK(written == 4u);
    CHECK(dak_vfs_seek(&vfs, 42u, handle, 0u) == DAK_VFS_OK);
    CHECK(dak_vfs_read(&vfs, 42u, handle, buffer, sizeof(buffer), &read) == DAK_VFS_OK);
    CHECK(read == 4u);
    CHECK(memcmp(buffer, "Duck", 4u) == 0);
    CHECK(dak_vfs_seek(&vfs, 42u, handle, 99u) == DAK_VFS_CAPACITY);
    CHECK(dak_vfs_stat_path(&vfs, 42u, "/users/data.bin", &info) == DAK_VFS_OK);
    CHECK(info.type == DAK_VFS_NODE_FILE && info.size == 4u);
    CHECK(dak_vfs_close(&vfs, 7u, handle) == DAK_VFS_PERMISSION_DENIED);
    CHECK(dak_vfs_close(&vfs, 42u, handle) == DAK_VFS_OK);
    CHECK(dak_vfs_read(&vfs, 42u, handle, buffer, sizeof(buffer), &read) ==
          DAK_VFS_INVALID_HANDLE);
    return 1;
}

static int test_rename_unlink_and_path_traversal(void)
{
    dak_vfs vfs;
    uint8_t storage[8] = {0};
    uint32_t file_id = 0u;
    uint32_t handle = 0u;
    dak_vfs_stat info;

    CHECK(dak_vfs_init(&vfs) == DAK_VFS_OK);
    CHECK(dak_vfs_mkdir(&vfs, 1u, "/home", 42u, UINT32_C(0755), &file_id) ==
          DAK_VFS_OK);
    CHECK(dak_vfs_create_file(&vfs, 42u, "/home/a.txt", 42u,
                              UINT32_C(0600), storage, sizeof(storage), &file_id) ==
          DAK_VFS_OK);
    CHECK(dak_vfs_open(&vfs, 42u, "/home/a.txt",
                       DAK_VFS_OPEN_READ, &handle) == DAK_VFS_OK);
    CHECK(dak_vfs_unlink(&vfs, 42u, "/home/a.txt") == DAK_VFS_BUSY);
    CHECK(dak_vfs_rename(&vfs, 42u, "/home/a.txt", "/home/b.txt") == DAK_VFS_OK);
    CHECK(dak_vfs_stat_path(&vfs, 42u, "/home/a.txt", &info) == DAK_VFS_NOT_FOUND);
    CHECK(dak_vfs_stat_path(&vfs, 42u, "/home/b.txt", &info) == DAK_VFS_OK);
    CHECK(dak_vfs_unlink(&vfs, 42u, "/home/b.txt") == DAK_VFS_BUSY);
    CHECK(dak_vfs_close(&vfs, 42u, handle) == DAK_VFS_OK);
    CHECK(dak_vfs_unlink(&vfs, 42u, "/home/b.txt") == DAK_VFS_OK);
    CHECK(dak_vfs_unlink(&vfs, 1u, "/home") == DAK_VFS_OK);
    CHECK(dak_vfs_stat_path(&vfs, 1u, "/home", &info) == DAK_VFS_NOT_FOUND);
    CHECK(dak_vfs_stat_path(&vfs, 1u, "/home/../etc/passwd", &info) ==
          DAK_VFS_PERMISSION_DENIED);
    CHECK(dak_vfs_unlink(&vfs, 1u, "/") == DAK_VFS_PERMISSION_DENIED);
    return 1;
}


static int test_sparse_write_zeroes_the_gap(void)
{
    dak_vfs vfs;
    uint8_t storage[8];
    uint32_t directory_id = 0u;
    uint32_t file_id = 0u;
    uint32_t handle = 0u;
    size_t written = 0u;
    size_t read = 0u;
    uint8_t output[8];

    memset(storage, 0xA5, sizeof(storage));
    memset(output, 0xCC, sizeof(output));
    CHECK(dak_vfs_init(&vfs) == DAK_VFS_OK);
    CHECK(dak_vfs_mkdir(&vfs, 1u, "/user", 42u, UINT32_C(0755),
                        &directory_id) == DAK_VFS_OK);
    CHECK(dak_vfs_create_file(&vfs, 42u, "/user/sparse.bin", 42u,
                              UINT32_C(0600), storage, sizeof(storage),
                              &file_id) == DAK_VFS_OK);
    CHECK(dak_vfs_open(&vfs, 42u, "/user/sparse.bin",
                       DAK_VFS_OPEN_READ | DAK_VFS_OPEN_WRITE,
                       &handle) == DAK_VFS_OK);
    CHECK(dak_vfs_seek(&vfs, 42u, handle, 4u) == DAK_VFS_OK);
    CHECK(dak_vfs_write(&vfs, 42u, handle, "X", 1u, &written) == DAK_VFS_OK);
    CHECK(written == 1u);
    CHECK(dak_vfs_seek(&vfs, 42u, handle, 0u) == DAK_VFS_OK);
    CHECK(dak_vfs_read(&vfs, 42u, handle, output, 5u, &read) == DAK_VFS_OK);
    CHECK(read == 5u);
    CHECK(output[0] == 0u && output[1] == 0u &&
          output[2] == 0u && output[3] == 0u && output[4] == (uint8_t)'X');
    return 1;
}

int main(void)
{
    if (!test_create_permissions_and_directory_listing() ||
        !test_file_handles_read_write_and_ownership() ||
        !test_rename_unlink_and_path_traversal() ||
        !test_sparse_write_zeroes_the_gap()) {
        return 1;
    }
    (void)puts("Duck bounded VFS tests passed");
    return 0;
}
