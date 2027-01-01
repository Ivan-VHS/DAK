#ifndef DAK_STORAGE_VFS_H
#define DAK_STORAGE_VFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_VFS_ABI_VERSION 1u
#define DAK_VFS_MAX_NODES 256u
#define DAK_VFS_MAX_HANDLES 128u
#define DAK_VFS_NAME_BYTES 64u
#define DAK_VFS_PATH_BYTES 256u

#define DAK_VFS_MODE_OWNER_READ  UINT32_C(0400)
#define DAK_VFS_MODE_OWNER_WRITE UINT32_C(0200)
#define DAK_VFS_MODE_OWNER_EXEC  UINT32_C(0100)
#define DAK_VFS_MODE_OTHER_READ  UINT32_C(0004)
#define DAK_VFS_MODE_OTHER_WRITE UINT32_C(0002)
#define DAK_VFS_MODE_OTHER_EXEC  UINT32_C(0001)
#define DAK_VFS_MODE_MASK        UINT32_C(0777)

#define DAK_VFS_OPEN_READ  UINT32_C(1)
#define DAK_VFS_OPEN_WRITE UINT32_C(2)

typedef enum dak_vfs_status {
    DAK_VFS_OK = 0,
    DAK_VFS_INVALID_ARGUMENT = 1,
    DAK_VFS_NOT_FOUND = 2,
    DAK_VFS_ALREADY_EXISTS = 3,
    DAK_VFS_PERMISSION_DENIED = 4,
    DAK_VFS_NOT_DIRECTORY = 5,
    DAK_VFS_IS_DIRECTORY = 6,
    DAK_VFS_CAPACITY = 7,
    DAK_VFS_INVALID_HANDLE = 8,
    DAK_VFS_BUSY = 9,
    DAK_VFS_NOT_EMPTY = 10,
    DAK_VFS_INVALID_PATH = 11,
    DAK_VFS_OVERFLOW = 12
} dak_vfs_status;

typedef enum dak_vfs_node_type {
    DAK_VFS_NODE_DIRECTORY = 1,
    DAK_VFS_NODE_FILE = 2
} dak_vfs_node_type;

typedef struct dak_vfs_node {
    uint32_t id;
    uint32_t generation;
    uint32_t parent_id;
    uint32_t owner_process;
    uint32_t mode;
    dak_vfs_node_type type;
    char name[DAK_VFS_NAME_BYTES];
    uint8_t *storage;
    size_t capacity;
    size_t size;
    bool occupied;
} dak_vfs_node;

typedef struct dak_vfs_handle {
    uint32_t id;
    uint32_t generation;
    uint32_t node_id;
    uint32_t node_generation;
    uint32_t owner_process;
    uint32_t flags;
    size_t offset;
    bool active;
} dak_vfs_handle;

typedef struct dak_vfs {
    dak_vfs_node nodes[DAK_VFS_MAX_NODES];
    dak_vfs_handle handles[DAK_VFS_MAX_HANDLES];
    uint32_t next_node_id;
    uint32_t next_handle_id;
    uint32_t next_generation;
    uint32_t root_node_id;
    bool initialized;
} dak_vfs;

typedef struct dak_vfs_stat {
    uint32_t node_id;
    uint32_t owner_process;
    uint32_t mode;
    dak_vfs_node_type type;
    size_t size;
    size_t capacity;
} dak_vfs_stat;

typedef struct dak_vfs_dirent {
    uint32_t node_id;
    dak_vfs_node_type type;
    char name[DAK_VFS_NAME_BYTES];
} dak_vfs_dirent;

/* The caller owns every file storage buffer and the lifetime of dak_vfs. */
dak_vfs_status dak_vfs_init(dak_vfs *vfs);
dak_vfs_status dak_vfs_mkdir(dak_vfs *vfs, uint32_t caller_process,
                              const char *path, uint32_t owner_process,
                              uint32_t mode, uint32_t *node_id);
dak_vfs_status dak_vfs_create_file(dak_vfs *vfs, uint32_t caller_process,
                                    const char *path, uint32_t owner_process,
                                    uint32_t mode, uint8_t *storage,
                                    size_t capacity, uint32_t *node_id);
dak_vfs_status dak_vfs_open(dak_vfs *vfs, uint32_t caller_process,
                             const char *path, uint32_t flags,
                             uint32_t *handle_id);
dak_vfs_status dak_vfs_read(dak_vfs *vfs, uint32_t caller_process,
                             uint32_t handle_id, void *buffer,
                             size_t requested, size_t *read_bytes);
dak_vfs_status dak_vfs_write(dak_vfs *vfs, uint32_t caller_process,
                              uint32_t handle_id, const void *buffer,
                              size_t requested, size_t *written_bytes);
dak_vfs_status dak_vfs_seek(dak_vfs *vfs, uint32_t caller_process,
                             uint32_t handle_id, size_t offset);
dak_vfs_status dak_vfs_close(dak_vfs *vfs, uint32_t caller_process,
                              uint32_t handle_id);
dak_vfs_status dak_vfs_stat_path(const dak_vfs *vfs, uint32_t caller_process,
                                  const char *path, dak_vfs_stat *out_stat);
dak_vfs_status dak_vfs_list_directory(const dak_vfs *vfs,
                                       uint32_t caller_process,
                                       const char *path,
                                       dak_vfs_dirent *entries,
                                       size_t entry_capacity,
                                       size_t *entry_count);
dak_vfs_status dak_vfs_unlink(dak_vfs *vfs, uint32_t caller_process,
                               const char *path);
dak_vfs_status dak_vfs_rename(dak_vfs *vfs, uint32_t caller_process,
                               const char *old_path, const char *new_path);
const char *dak_vfs_status_name(dak_vfs_status status);

#ifdef __cplusplus
}
#endif

#endif
