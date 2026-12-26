#ifndef DUCK_VFS_H
#define DUCK_VFS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_VFS_MAX_MOUNTS 16U
#define DUCK_VFS_PATH_MAX 256U
#define DUCK_VFS_TYPE_MAX 24U

typedef enum DuckVfsStatus {
    DUCK_VFS_OK = 0,
    DUCK_VFS_INVALID_ARGUMENT,
    DUCK_VFS_INVALID_PATH,
    DUCK_VFS_MOUNT_TABLE_FULL,
    DUCK_VFS_ALREADY_MOUNTED,
    DUCK_VFS_NOT_MOUNTED,
    DUCK_VFS_BACKEND_ERROR,
    DUCK_VFS_READ_ONLY
} DuckVfsStatus;

typedef struct DuckVfsCredentials {
    uint32_t uid;
    uint32_t gid;
} DuckVfsCredentials;

typedef struct DuckVfsMetadata {
    uint64_t size;
    uint32_t mode;
    uint32_t uid;
    uint32_t gid;
    uint32_t kind;
} DuckVfsMetadata;

typedef DuckVfsStatus (*DuckVfsStatFn)(void *context, const char *path,
                                       const DuckVfsCredentials *credentials,
                                       DuckVfsMetadata *metadata);
typedef DuckVfsStatus (*DuckVfsReadFn)(void *context, const char *path,
                                       const DuckVfsCredentials *credentials,
                                       uint64_t offset, void *buffer,
                                       size_t capacity, size_t *bytes_read);
typedef DuckVfsStatus (*DuckVfsWriteFn)(void *context, const char *path,
                                        const DuckVfsCredentials *credentials,
                                        uint64_t offset, const void *buffer,
                                        size_t length, size_t *bytes_written);

typedef struct DuckVfsBackend {
    void *context;
    DuckVfsStatFn stat;
    DuckVfsReadFn read;
    DuckVfsWriteFn write;
} DuckVfsBackend;

typedef struct DuckVfsMount {
    char target[DUCK_VFS_PATH_MAX];
    char filesystem[DUCK_VFS_TYPE_MAX];
    DuckVfsBackend backend;
    uint8_t used;
} DuckVfsMount;

typedef struct DuckVfs {
    DuckVfsMount mounts[DUCK_VFS_MAX_MOUNTS];
    size_t mount_count;
} DuckVfs;

DuckVfsStatus duck_vfs_init(DuckVfs *vfs);
DuckVfsStatus duck_vfs_mount(DuckVfs *vfs, const char *target,
                             const char *filesystem,
                             const DuckVfsBackend *backend);
DuckVfsStatus duck_vfs_unmount(DuckVfs *vfs, const char *target);
DuckVfsStatus duck_vfs_stat(DuckVfs *vfs, const char *path,
                            const DuckVfsCredentials *credentials,
                            DuckVfsMetadata *metadata);
DuckVfsStatus duck_vfs_read(DuckVfs *vfs, const char *path,
                            const DuckVfsCredentials *credentials,
                            uint64_t offset, void *buffer, size_t capacity,
                            size_t *bytes_read);
DuckVfsStatus duck_vfs_write(DuckVfs *vfs, const char *path,
                             const DuckVfsCredentials *credentials,
                             uint64_t offset, const void *buffer, size_t length,
                             size_t *bytes_written);

#ifdef __cplusplus
}
#endif

#endif
