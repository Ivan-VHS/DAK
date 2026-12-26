#include "duck_vfs.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct FakeFs {
    const char *expected_path;
    const char *contents;
} FakeFs;

static DuckVfsStatus fake_stat(void *context, const char *path,
                              const DuckVfsCredentials *credentials,
                              DuckVfsMetadata *metadata)
{
    FakeFs *fs = context;
    (void)credentials;
    if (strcmp(path, fs->expected_path) != 0) return DUCK_VFS_BACKEND_ERROR;
    metadata->size = strlen(fs->contents);
    metadata->mode = 0444U;
    metadata->uid = 0U;
    metadata->gid = 0U;
    metadata->kind = 1U;
    return DUCK_VFS_OK;
}

static DuckVfsStatus fake_read(void *context, const char *path,
                              const DuckVfsCredentials *credentials,
                              uint64_t offset, void *buffer,
                              size_t capacity, size_t *bytes_read)
{
    FakeFs *fs = context;
    const size_t length = strlen(fs->contents);
    (void)credentials;
    if (strcmp(path, fs->expected_path) != 0) return DUCK_VFS_BACKEND_ERROR;
    if (offset >= length) {
        *bytes_read = 0U;
        return DUCK_VFS_OK;
    }
    size_t amount = length - (size_t)offset;
    if (amount > capacity) amount = capacity;
    memcpy(buffer, fs->contents + (size_t)offset, amount);
    *bytes_read = amount;
    return DUCK_VFS_OK;
}

static DuckVfsStatus fake_write(void *context, const char *path,
                               const DuckVfsCredentials *credentials,
                               uint64_t offset, const void *buffer,
                               size_t length, size_t *bytes_written)
{
    (void)context;
    (void)path;
    (void)credentials;
    (void)offset;
    (void)buffer;
    (void)length;
    *bytes_written = 0U;
    return DUCK_VFS_READ_ONLY;
}

int main(void)
{
    DuckVfs vfs;
    DuckVfsCredentials credentials = {1000U, 1000U};
    FakeFs root_fs = {"/hello.txt", "duck-vfs"};
    FakeFs data_fs = {"/hello.txt", "mounted-data"};
    DuckVfsBackend root_backend = {&root_fs, fake_stat, fake_read, fake_write};
    DuckVfsBackend data_backend = {&data_fs, fake_stat, fake_read, 0};
    DuckVfsMetadata metadata;
    char buffer[32] = {0};
    size_t bytes_read = 0U;
    size_t bytes_written = 0U;

    assert(duck_vfs_init(&vfs) == DUCK_VFS_OK);
    assert(duck_vfs_mount(&vfs, "/", "ramfs", &root_backend) == DUCK_VFS_OK);
    assert(duck_vfs_mount(&vfs, "/data", "testfs", &data_backend) == DUCK_VFS_OK);
    assert(duck_vfs_mount(&vfs, "/data", "testfs", &data_backend) == DUCK_VFS_ALREADY_MOUNTED);
    assert(duck_vfs_stat(&vfs, "/hello.txt", &credentials, &metadata) == DUCK_VFS_OK);
    assert(metadata.size == strlen("duck-vfs"));
    assert(duck_vfs_read(&vfs, "/hello.txt", &credentials, 0U,
                         buffer, sizeof(buffer), &bytes_read) == DUCK_VFS_OK);
    assert(bytes_read == strlen("duck-vfs"));
    assert(memcmp(buffer, "duck-vfs", bytes_read) == 0);

    memset(buffer, 0, sizeof(buffer));
    assert(duck_vfs_read(&vfs, "/data/hello.txt", &credentials, 0U,
                         buffer, sizeof(buffer), &bytes_read) == DUCK_VFS_OK);
    assert(bytes_read == strlen("mounted-data"));
    assert(memcmp(buffer, "mounted-data", bytes_read) == 0);
    assert(duck_vfs_write(&vfs, "/data/hello.txt", &credentials, 0U,
                          "x", 1U, &bytes_written) == DUCK_VFS_READ_ONLY);
    assert(duck_vfs_stat(&vfs, "/data2/hello.txt", &credentials, &metadata) ==
           DUCK_VFS_BACKEND_ERROR);
    assert(duck_vfs_stat(&vfs, "/../etc/passwd", &credentials, &metadata) ==
           DUCK_VFS_INVALID_ARGUMENT);
    assert(duck_vfs_unmount(&vfs, "/data") == DUCK_VFS_OK);
    assert(duck_vfs_stat(&vfs, "/data/hello.txt", &credentials, &metadata) ==
           DUCK_VFS_BACKEND_ERROR);
    assert(duck_vfs_unmount(&vfs, "/") == DUCK_VFS_INVALID_ARGUMENT);

    puts("duck-vfs-router: PASS");
    return 0;
}
