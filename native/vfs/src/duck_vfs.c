#include "duck_vfs.h"

#include <stdbool.h>

static size_t text_length(const char *text)
{
    size_t length = 0U;
    if (text == 0) return 0U;
    while (text[length] != '\0') ++length;
    return length;
}

static bool text_equal(const char *left, const char *right)
{
    size_t i = 0U;
    if (left == 0 || right == 0) return false;
    while (left[i] != '\0' && right[i] != '\0') {
        if (left[i] != right[i]) return false;
        ++i;
    }
    return left[i] == right[i];
}

static void text_copy(char *destination, const char *source, size_t capacity)
{
    size_t i = 0U;
    if (destination == 0 || source == 0 || capacity == 0U) return;
    while (i + 1U < capacity && source[i] != '\0') {
        destination[i] = source[i];
        ++i;
    }
    destination[i] = '\0';
}

static bool valid_path(const char *path)
{
    size_t length;
    size_t component_start = 1U;
    if (path == 0 || path[0] != '/') return false;
    length = text_length(path);
    if (length == 0U || length >= DUCK_VFS_PATH_MAX) return false;
    if (length == 1U) return true;
    if (path[length - 1U] == '/') return false;

    for (size_t i = 1U; i <= length; ++i) {
        const bool at_end = i == length;
        const char ch = at_end ? '/' : path[i];
        if (ch != '/' && !at_end) continue;
        const size_t component_length = i - component_start;
        if (component_length == 0U ||
            (component_length == 1U && path[component_start] == '.') ||
            (component_length == 2U && path[component_start] == '.' &&
             path[component_start + 1U] == '.')) {
            return false;
        }
        component_start = i + 1U;
    }
    return true;
}

static bool valid_filesystem_name(const char *name)
{
    const size_t length = text_length(name);
    if (name == 0 || length == 0U || length >= DUCK_VFS_TYPE_MAX) return false;
    for (size_t i = 0U; i < length; ++i) {
        const char ch = name[i];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '_' || ch == '-')) {
            return false;
        }
    }
    return true;
}

static bool mount_matches(const char *target, const char *path)
{
    const size_t length = text_length(target);
    if (length == 1U) return path[0] == '/';
    for (size_t i = 0U; i < length; ++i) {
        if (target[i] != path[i]) return false;
    }
    return path[length] == '\0' || path[length] == '/';
}

static DuckVfsMount *resolve_mount(DuckVfs *vfs, const char *path,
                                   char relative[DUCK_VFS_PATH_MAX])
{
    DuckVfsMount *best = 0;
    size_t best_length = 0U;
    for (size_t i = 0U; i < DUCK_VFS_MAX_MOUNTS; ++i) {
        DuckVfsMount *mount = &vfs->mounts[i];
        if (mount->used == 0U || !mount_matches(mount->target, path)) continue;
        const size_t length = text_length(mount->target);
        if (length > best_length) {
            best = mount;
            best_length = length;
        }
    }
    if (best == 0) return 0;

    if (best_length == 1U) {
        text_copy(relative, path, DUCK_VFS_PATH_MAX);
    } else if (path[best_length] == '\0') {
        text_copy(relative, "/", DUCK_VFS_PATH_MAX);
    } else {
        text_copy(relative, path + best_length, DUCK_VFS_PATH_MAX);
    }
    return best;
}

DuckVfsStatus duck_vfs_init(DuckVfs *vfs)
{
    if (vfs == 0) return DUCK_VFS_INVALID_ARGUMENT;
    for (size_t i = 0U; i < DUCK_VFS_MAX_MOUNTS; ++i) {
        vfs->mounts[i].used = 0U;
        vfs->mounts[i].target[0] = '\0';
        vfs->mounts[i].filesystem[0] = '\0';
        vfs->mounts[i].backend.context = 0;
        vfs->mounts[i].backend.stat = 0;
        vfs->mounts[i].backend.read = 0;
        vfs->mounts[i].backend.write = 0;
    }
    vfs->mount_count = 0U;
    return DUCK_VFS_OK;
}

DuckVfsStatus duck_vfs_mount(DuckVfs *vfs, const char *target,
                             const char *filesystem,
                             const DuckVfsBackend *backend)
{
    if (vfs == 0 || backend == 0 || backend->context == 0 ||
        backend->stat == 0 || backend->read == 0 || !valid_path(target) ||
        !valid_filesystem_name(filesystem)) {
        return DUCK_VFS_INVALID_ARGUMENT;
    }
    for (size_t i = 0U; i < DUCK_VFS_MAX_MOUNTS; ++i) {
        if (vfs->mounts[i].used != 0U &&
            text_equal(vfs->mounts[i].target, target)) {
            return DUCK_VFS_ALREADY_MOUNTED;
        }
    }
    for (size_t i = 0U; i < DUCK_VFS_MAX_MOUNTS; ++i) {
        DuckVfsMount *mount = &vfs->mounts[i];
        if (mount->used != 0U) continue;
        text_copy(mount->target, target, sizeof(mount->target));
        text_copy(mount->filesystem, filesystem, sizeof(mount->filesystem));
        mount->backend = *backend;
        mount->used = 1U;
        ++vfs->mount_count;
        return DUCK_VFS_OK;
    }
    return DUCK_VFS_MOUNT_TABLE_FULL;
}

DuckVfsStatus duck_vfs_unmount(DuckVfs *vfs, const char *target)
{
    if (vfs == 0 || !valid_path(target)) return DUCK_VFS_INVALID_ARGUMENT;
    for (size_t i = 0U; i < DUCK_VFS_MAX_MOUNTS; ++i) {
        DuckVfsMount *mount = &vfs->mounts[i];
        if (mount->used == 0U || !text_equal(mount->target, target)) continue;
        if (text_equal(target, "/")) return DUCK_VFS_INVALID_ARGUMENT;
        mount->used = 0U;
        mount->target[0] = '\0';
        mount->filesystem[0] = '\0';
        mount->backend.context = 0;
        mount->backend.stat = 0;
        mount->backend.read = 0;
        mount->backend.write = 0;
        --vfs->mount_count;
        return DUCK_VFS_OK;
    }
    return DUCK_VFS_NOT_MOUNTED;
}

DuckVfsStatus duck_vfs_stat(DuckVfs *vfs, const char *path,
                            const DuckVfsCredentials *credentials,
                            DuckVfsMetadata *metadata)
{
    char relative[DUCK_VFS_PATH_MAX];
    DuckVfsMount *mount;
    if (vfs == 0 || credentials == 0 || metadata == 0 || !valid_path(path))
        return DUCK_VFS_INVALID_ARGUMENT;
    mount = resolve_mount(vfs, path, relative);
    if (mount == 0) return DUCK_VFS_NOT_MOUNTED;
    return mount->backend.stat(mount->backend.context, relative,
                               credentials, metadata);
}

DuckVfsStatus duck_vfs_read(DuckVfs *vfs, const char *path,
                            const DuckVfsCredentials *credentials,
                            uint64_t offset, void *buffer, size_t capacity,
                            size_t *bytes_read)
{
    char relative[DUCK_VFS_PATH_MAX];
    DuckVfsMount *mount;
    if (vfs == 0 || credentials == 0 || bytes_read == 0 ||
        (capacity != 0U && buffer == 0) || !valid_path(path))
        return DUCK_VFS_INVALID_ARGUMENT;
    mount = resolve_mount(vfs, path, relative);
    if (mount == 0) return DUCK_VFS_NOT_MOUNTED;
    return mount->backend.read(mount->backend.context, relative,
                               credentials, offset, buffer, capacity, bytes_read);
}

DuckVfsStatus duck_vfs_write(DuckVfs *vfs, const char *path,
                             const DuckVfsCredentials *credentials,
                             uint64_t offset, const void *buffer, size_t length,
                             size_t *bytes_written)
{
    char relative[DUCK_VFS_PATH_MAX];
    DuckVfsMount *mount;
    if (vfs == 0 || credentials == 0 || bytes_written == 0 ||
        (length != 0U && buffer == 0) || !valid_path(path))
        return DUCK_VFS_INVALID_ARGUMENT;
    mount = resolve_mount(vfs, path, relative);
    if (mount == 0) return DUCK_VFS_NOT_MOUNTED;
    if (mount->backend.write == 0) return DUCK_VFS_READ_ONLY;
    return mount->backend.write(mount->backend.context, relative,
                                credentials, offset, buffer, length, bytes_written);
}
