#ifndef DUCK_VFS_H
#define DUCK_VFS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_VFS_MAX_NODES 128u
#define DUCK_VFS_MAX_HANDLES 128u
#define DUCK_VFS_PATH_MAX 160u
#define DUCK_VFS_STORAGE_BYTES 65536u
#define DUCK_VFS_NAME_MAX 64u

#define DUCK_VFS_OPEN_READ  UINT32_C(0x01)
#define DUCK_VFS_OPEN_WRITE UINT32_C(0x02)
#define DUCK_VFS_READ_CAP   UINT64_C(0x01)
#define DUCK_VFS_WRITE_CAP  UINT64_C(0x02)

typedef enum duck_vfs_node_type {
    DUCK_VFS_DIRECTORY = 1,
    DUCK_VFS_REGULAR = 2
} duck_vfs_node_type;

typedef struct duck_vfs_node {
    uint64_t inode;
    char path[DUCK_VFS_PATH_MAX];
    uint32_t storage_offset;
    uint32_t capacity;
    uint32_t length;
    uint64_t read_capabilities;
    uint64_t write_capabilities;
    uint8_t type;
    uint8_t active;
    uint16_t reserved;
} duck_vfs_node;

typedef struct duck_vfs_handle {
    uint64_t handle_id;
    uint64_t owner_id;
    uint32_t node_index;
    uint32_t position;
    uint32_t flags;
    uint8_t active;
    uint8_t reserved[3];
} duck_vfs_handle;

typedef enum duck_vfs_security_operation {
    DUCK_VFS_SECURITY_OPEN = 1u,
    DUCK_VFS_SECURITY_WRITE = 2u,
    DUCK_VFS_SECURITY_UNLINK = 3u,
    DUCK_VFS_SECURITY_EXECUTE = 4u
} duck_vfs_security_operation;

typedef int (*duck_vfs_security_admit_fn)(
    void *context, uint32_t operation, uint64_t owner_id,
    const char *path, const void *bytes, size_t byte_count);
typedef void (*duck_vfs_security_observe_fn)(
    void *context, uint32_t operation, uint64_t owner_id,
    uint64_t inode, const char *path, const void *bytes, size_t byte_count);

typedef struct duck_vfs_security_hooks {
    void *context;
    duck_vfs_security_admit_fn admit;
    duck_vfs_security_observe_fn observe;
} duck_vfs_security_hooks;

typedef struct duck_vfs {
    uint64_t next_inode;
    uint64_t next_handle;
    uint32_t node_count;
    uint32_t handle_count;
    uint32_t storage_used;
    uint32_t reserved;
    duck_vfs_node nodes[DUCK_VFS_MAX_NODES];
    duck_vfs_handle handles[DUCK_VFS_MAX_HANDLES];
    uint8_t storage[DUCK_VFS_STORAGE_BYTES];
    duck_vfs_security_hooks security_hooks;
} duck_vfs;

typedef struct duck_vfs_stat {
    uint64_t inode;
    uint32_t size;
    uint32_t capacity;
    uint8_t type;
    uint8_t reserved[7];
} duck_vfs_stat;

typedef struct duck_vfs_dirent {
    uint64_t inode;
    char name[DUCK_VFS_NAME_MAX];
    uint8_t type;
    uint8_t reserved[7];
} duck_vfs_dirent;

typedef enum duck_vfs_status {
    DUCK_VFS_OK = 0,
    DUCK_VFS_INVALID_ARGUMENT = 1,
    DUCK_VFS_INVALID_PATH = 2,
    DUCK_VFS_NOT_FOUND = 3,
    DUCK_VFS_ALREADY_EXISTS = 4,
    DUCK_VFS_NOT_DIRECTORY = 5,
    DUCK_VFS_IS_DIRECTORY = 6,
    DUCK_VFS_PERMISSION_DENIED = 7,
    DUCK_VFS_NO_SPACE = 8,
    DUCK_VFS_CAPACITY = 9,
    DUCK_VFS_BAD_HANDLE = 10,
    DUCK_VFS_NOT_EMPTY = 11,
    DUCK_VFS_BUSY = 12
} duck_vfs_status;

void duck_vfs_init(duck_vfs *vfs);
duck_vfs_status duck_vfs_set_security_hooks(
    duck_vfs *vfs, const duck_vfs_security_hooks *hooks);
duck_vfs_status duck_vfs_admit_execute(
    duck_vfs *vfs, const char *path, uint64_t owner_id);
duck_vfs_status duck_vfs_mkdir(duck_vfs *vfs, const char *path);
duck_vfs_status duck_vfs_create_file(
    duck_vfs *vfs, const char *path, uint32_t capacity,
    uint64_t read_capabilities, uint64_t write_capabilities
);
duck_vfs_status duck_vfs_open(
    duck_vfs *vfs, const char *path, uint32_t flags,
    uint64_t owner_id, uint64_t caller_capabilities, uint64_t *handle_id
);
duck_vfs_status duck_vfs_read(
    duck_vfs *vfs, uint64_t handle_id, uint64_t owner_id,
    void *buffer, size_t length, size_t *bytes_read
);
duck_vfs_status duck_vfs_write(
    duck_vfs *vfs, uint64_t handle_id, uint64_t owner_id,
    const void *buffer, size_t length, size_t *bytes_written
);
duck_vfs_status duck_vfs_seek(
    duck_vfs *vfs, uint64_t handle_id, uint64_t owner_id, uint32_t position
);
duck_vfs_status duck_vfs_close(duck_vfs *vfs, uint64_t handle_id, uint64_t owner_id);
duck_vfs_status duck_vfs_unlink(duck_vfs *vfs, const char *path);
duck_vfs_status duck_vfs_stat_path(const duck_vfs *vfs, const char *path, duck_vfs_stat *out);
duck_vfs_status duck_vfs_readdir(
    const duck_vfs *vfs, const char *path, uint32_t *cursor,
    duck_vfs_dirent *entry
);

#ifdef __cplusplus
}
#endif

#endif
