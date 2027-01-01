#include "duck_vfs.h"

#include <stddef.h>

static size_t text_length(const char *text, size_t maximum)
{
    size_t length = 0u;
    if (text == NULL) return maximum;
    while (length < maximum && text[length] != '\0') ++length;
    return length;
}

static void copy_text(char *destination, const char *source, size_t capacity)
{
    size_t index = 0u;
    while (index + 1u < capacity && source[index] != '\0') {
        destination[index] = source[index];
        ++index;
    }
    destination[index] = '\0';
}

static int path_valid(const char *path)
{
    size_t length, index, segment_start;
    if (path == NULL || path[0] != '/') return 0;
    length = text_length(path, DUCK_VFS_PATH_MAX);
    if (length == 0u || length >= DUCK_VFS_PATH_MAX) return 0;
    if (length == 1u) return 1;
    if (path[length - 1u] == '/') return 0;
    segment_start = 1u;
    for (index = 1u; index <= length; ++index) {
        const char ch = path[index];
        if (ch == '/' || ch == '\0') {
            const size_t segment_length = index - segment_start;
            if (segment_length == 0u ||
                (segment_length == 1u && path[segment_start] == '.') ||
                (segment_length == 2u && path[segment_start] == '.' &&
                 path[segment_start + 1u] == '.')) return 0;
            segment_start = index + 1u;
        } else if ((unsigned char)ch < 0x20u || ch == '\\') {
            return 0;
        }
    }
    return 1;
}

static duck_vfs_node *find_node(duck_vfs *vfs, const char *path, uint32_t *index)
{
    uint32_t item;
    for (item = 0u; item < vfs->node_count; ++item) {
        duck_vfs_node *node = &vfs->nodes[item];
        if (node->active != 0u) {
            size_t a = text_length(node->path, sizeof(node->path));
            size_t b = text_length(path, DUCK_VFS_PATH_MAX);
            size_t i;
            if (a != b) continue;
            for (i = 0u; i < a; ++i) if (node->path[i] != path[i]) break;
            if (i == a) {
                if (index != NULL) *index = item;
                return node;
            }
        }
    }
    return NULL;
}

static int parent_path(const char *path, char parent[DUCK_VFS_PATH_MAX])
{
    size_t length = text_length(path, DUCK_VFS_PATH_MAX);
    size_t slash = length;
    if (!path_valid(path) || length <= 1u) return 0;
    while (slash > 0u && path[slash - 1u] != '/') --slash;
    if (slash <= 1u) {
        parent[0] = '/'; parent[1] = '\0';
    } else {
        size_t index;
        for (index = 0u; index < slash - 1u; ++index) parent[index] = path[index];
        parent[slash - 1u] = '\0';
    }
    return 1;
}

static duck_vfs_status create_node(
    duck_vfs *vfs, const char *path, duck_vfs_node_type type,
    uint32_t capacity, uint64_t read_caps, uint64_t write_caps
)
{
    char parent[DUCK_VFS_PATH_MAX];
    duck_vfs_node *parent_node;
    duck_vfs_node *node;
    if (vfs == NULL || !path_valid(path) || path[0] == '\0')
        return DUCK_VFS_INVALID_PATH;
    if (find_node(vfs, path, NULL) != NULL) return DUCK_VFS_ALREADY_EXISTS;
    if (!parent_path(path, parent)) return DUCK_VFS_INVALID_PATH;
    parent_node = find_node(vfs, parent, NULL);
    if (parent_node == NULL) return DUCK_VFS_NOT_FOUND;
    if (parent_node->type != DUCK_VFS_DIRECTORY) return DUCK_VFS_NOT_DIRECTORY;
    {
        uint32_t slot_index;
        for (slot_index = 0u; slot_index < vfs->node_count; ++slot_index) {
            if (vfs->nodes[slot_index].active == 0u) break;
        }
        if (slot_index == vfs->node_count) {
            if (vfs->node_count >= DUCK_VFS_MAX_NODES) return DUCK_VFS_CAPACITY;
            node = &vfs->nodes[vfs->node_count++];
        } else {
            node = &vfs->nodes[slot_index];
        }
    }
    if (type == DUCK_VFS_REGULAR) {
        if (capacity == 0u || capacity > DUCK_VFS_STORAGE_BYTES - vfs->storage_used)
            return DUCK_VFS_NO_SPACE;
    }
    node->inode = vfs->next_inode++;
    copy_text(node->path, path, sizeof(node->path));
    node->storage_offset = 0u;
    node->capacity = capacity;
    node->length = 0u;
    node->read_capabilities = read_caps;
    node->write_capabilities = write_caps;
    node->type = (uint8_t)type;
    node->active = 1u;
    if (type == DUCK_VFS_REGULAR) {
        node->storage_offset = vfs->storage_used;
        vfs->storage_used += capacity;
    }
    return DUCK_VFS_OK;
}

static duck_vfs_handle *find_handle(duck_vfs *vfs, uint64_t handle_id)
{
    uint32_t index;
    for (index = 0u; index < vfs->handle_count; ++index) {
        duck_vfs_handle *handle = &vfs->handles[index];
        if (handle->active != 0u && handle->handle_id == handle_id) return handle;
    }
    return NULL;
}

void duck_vfs_init(duck_vfs *vfs)
{
    uint8_t *bytes;
    size_t index;
    if (vfs == NULL) return;
    bytes = (uint8_t *)vfs;
    for (index = 0u; index < sizeof(*vfs); ++index) bytes[index] = 0u;
    vfs->next_inode = 2u;
    vfs->next_handle = 1u;
    vfs->node_count = 1u;
    vfs->nodes[0].inode = 1u;
    vfs->nodes[0].path[0] = '/';
    vfs->nodes[0].path[1] = '\0';
    vfs->nodes[0].type = DUCK_VFS_DIRECTORY;
    vfs->nodes[0].active = 1u;
}

duck_vfs_status duck_vfs_mkdir(duck_vfs *vfs, const char *path)
{
    return create_node(vfs, path, DUCK_VFS_DIRECTORY, 0u, 0u, 0u);
}

duck_vfs_status duck_vfs_create_file(
    duck_vfs *vfs, const char *path, uint32_t capacity,
    uint64_t read_capabilities, uint64_t write_capabilities
)
{
    return create_node(vfs, path, DUCK_VFS_REGULAR, capacity,
                       read_capabilities, write_capabilities);
}

duck_vfs_status duck_vfs_open(
    duck_vfs *vfs, const char *path, uint32_t flags,
    uint64_t owner_id, uint64_t caller_capabilities, uint64_t *handle_id
)
{
    uint32_t node_index;
    duck_vfs_node *node;
    duck_vfs_handle *handle;
    if (handle_id != NULL) *handle_id = 0u;
    if (vfs == NULL || handle_id == NULL || owner_id == 0u ||
        (flags & (DUCK_VFS_OPEN_READ | DUCK_VFS_OPEN_WRITE)) == 0u ||
        (flags & ~(DUCK_VFS_OPEN_READ | DUCK_VFS_OPEN_WRITE)) != 0u ||
        !path_valid(path)) return DUCK_VFS_INVALID_ARGUMENT;
    node = find_node(vfs, path, &node_index);
    if (node == NULL) return DUCK_VFS_NOT_FOUND;
    if (node->type == DUCK_VFS_DIRECTORY) return DUCK_VFS_IS_DIRECTORY;
    if ((flags & DUCK_VFS_OPEN_READ) != 0u &&
        (caller_capabilities & node->read_capabilities) != node->read_capabilities)
        return DUCK_VFS_PERMISSION_DENIED;
    if ((flags & DUCK_VFS_OPEN_WRITE) != 0u &&
        (caller_capabilities & node->write_capabilities) != node->write_capabilities)
        return DUCK_VFS_PERMISSION_DENIED;
    if (vfs->security_hooks.admit != NULL &&
        vfs->security_hooks.admit(vfs->security_hooks.context,
            DUCK_VFS_SECURITY_OPEN, owner_id, node->path,
            vfs->storage + node->storage_offset, node->length) == 0)
        return DUCK_VFS_PERMISSION_DENIED;
    {
        uint32_t slot_index;
        for (slot_index = 0u; slot_index < vfs->handle_count; ++slot_index) {
            if (vfs->handles[slot_index].active == 0u) break;
        }
        if (slot_index == vfs->handle_count) {
            if (vfs->handle_count >= DUCK_VFS_MAX_HANDLES) return DUCK_VFS_CAPACITY;
            handle = &vfs->handles[vfs->handle_count++];
        } else {
            handle = &vfs->handles[slot_index];
        }
    }
    if (vfs->next_handle == 0u) return DUCK_VFS_CAPACITY;
    handle->handle_id = vfs->next_handle++;
    handle->owner_id = owner_id;
    handle->node_index = node_index;
    handle->position = 0u;
    handle->flags = flags;
    handle->active = 1u;
    *handle_id = handle->handle_id;
    if (vfs->security_hooks.observe != NULL)
        vfs->security_hooks.observe(vfs->security_hooks.context,
            DUCK_VFS_SECURITY_OPEN, owner_id, node->inode, node->path,
            vfs->storage + node->storage_offset, node->length);
    return DUCK_VFS_OK;
}

duck_vfs_status duck_vfs_read(
    duck_vfs *vfs, uint64_t handle_id, uint64_t owner_id,
    void *buffer, size_t length, size_t *bytes_read
)
{
    duck_vfs_handle *handle;
    duck_vfs_node *node;
    size_t available, count, index;
    if (bytes_read != NULL) *bytes_read = 0u;
    if (vfs == NULL || buffer == NULL || bytes_read == NULL || length == 0u)
        return DUCK_VFS_INVALID_ARGUMENT;
    handle = find_handle(vfs, handle_id);
    if (handle == NULL || handle->owner_id != owner_id ||
        (handle->flags & DUCK_VFS_OPEN_READ) == 0u) return DUCK_VFS_BAD_HANDLE;
    node = &vfs->nodes[handle->node_index];
    if (node->active == 0u || node->type != DUCK_VFS_REGULAR) return DUCK_VFS_BAD_HANDLE;
    available = node->length > handle->position ? (size_t)(node->length - handle->position) : 0u;
    count = length < available ? length : available;
    for (index = 0u; index < count; ++index)
        ((uint8_t *)buffer)[index] = vfs->storage[node->storage_offset + handle->position + index];
    handle->position += (uint32_t)count;
    *bytes_read = count;
    return DUCK_VFS_OK;
}

duck_vfs_status duck_vfs_write(
    duck_vfs *vfs, uint64_t handle_id, uint64_t owner_id,
    const void *buffer, size_t length, size_t *bytes_written
)
{
    duck_vfs_handle *handle;
    duck_vfs_node *node;
    size_t index;
    if (bytes_written != NULL) *bytes_written = 0u;
    if (vfs == NULL || buffer == NULL || bytes_written == NULL || length == 0u)
        return DUCK_VFS_INVALID_ARGUMENT;
    handle = find_handle(vfs, handle_id);
    if (handle == NULL || handle->owner_id != owner_id ||
        (handle->flags & DUCK_VFS_OPEN_WRITE) == 0u) return DUCK_VFS_BAD_HANDLE;
    node = &vfs->nodes[handle->node_index];
    if (node->active == 0u || node->type != DUCK_VFS_REGULAR) return DUCK_VFS_BAD_HANDLE;
    if (handle->position > node->capacity || length > node->capacity - handle->position)
        return DUCK_VFS_NO_SPACE;
    if (vfs->security_hooks.admit != NULL &&
        vfs->security_hooks.admit(vfs->security_hooks.context,
            DUCK_VFS_SECURITY_WRITE, owner_id, node->path, buffer, length) == 0)
        return DUCK_VFS_PERMISSION_DENIED;
    for (index = 0u; index < length; ++index)
        vfs->storage[node->storage_offset + handle->position + index] = ((const uint8_t *)buffer)[index];
    handle->position += (uint32_t)length;
    if (handle->position > node->length) node->length = handle->position;
    *bytes_written = length;
    if (vfs->security_hooks.observe != NULL)
        vfs->security_hooks.observe(vfs->security_hooks.context,
            DUCK_VFS_SECURITY_WRITE, owner_id, node->inode, node->path,
            vfs->storage + node->storage_offset, node->length);
    return DUCK_VFS_OK;
}

duck_vfs_status duck_vfs_seek(
    duck_vfs *vfs, uint64_t handle_id, uint64_t owner_id, uint32_t position
)
{
    duck_vfs_handle *handle;
    duck_vfs_node *node;
    if (vfs == NULL) return DUCK_VFS_INVALID_ARGUMENT;
    handle = find_handle(vfs, handle_id);
    if (handle == NULL || handle->owner_id != owner_id) return DUCK_VFS_BAD_HANDLE;
    node = &vfs->nodes[handle->node_index];
    if (position > node->capacity) return DUCK_VFS_NO_SPACE;
    handle->position = position;
    return DUCK_VFS_OK;
}

duck_vfs_status duck_vfs_close(duck_vfs *vfs, uint64_t handle_id, uint64_t owner_id)
{
    duck_vfs_handle *handle;
    if (vfs == NULL) return DUCK_VFS_INVALID_ARGUMENT;
    handle = find_handle(vfs, handle_id);
    if (handle == NULL || handle->owner_id != owner_id) return DUCK_VFS_BAD_HANDLE;
    handle->active = 0u;
    return DUCK_VFS_OK;
}

duck_vfs_status duck_vfs_unlink(duck_vfs *vfs, const char *path)
{
    uint32_t index, child;
    duck_vfs_node *node;
    size_t length;
    if (vfs == NULL || path == NULL || !path_valid(path)) return DUCK_VFS_INVALID_ARGUMENT;
    node = find_node(vfs, path, &index);
    if (node == NULL || index == 0u) return DUCK_VFS_NOT_FOUND;
    for (child = 0u; child < vfs->handle_count; ++child) {
        const duck_vfs_handle *handle = &vfs->handles[child];
        if (handle->active != 0u && handle->node_index == index)
            return DUCK_VFS_BUSY;
    }
    if (node->type == DUCK_VFS_REGULAR &&
        vfs->security_hooks.admit != NULL &&
        vfs->security_hooks.admit(vfs->security_hooks.context,
            DUCK_VFS_SECURITY_UNLINK, 0u, node->path,
            vfs->storage + node->storage_offset, node->length) == 0)
        return DUCK_VFS_PERMISSION_DENIED;
    if (node->type == DUCK_VFS_DIRECTORY) {
        length = text_length(path, DUCK_VFS_PATH_MAX);
        for (child = 0u; child < vfs->node_count; ++child) {
            const duck_vfs_node *candidate = &vfs->nodes[child];
            size_t prefix_index;
            size_t child_length;
            if (candidate->active == 0u || child == index) continue;
            child_length = text_length(candidate->path, sizeof(candidate->path));
            if (child_length <= length || candidate->path[length] != '/') continue;
            for (prefix_index = 0u; prefix_index < length; ++prefix_index) {
                if (candidate->path[prefix_index] != path[prefix_index]) break;
            }
            if (prefix_index == length) return DUCK_VFS_NOT_EMPTY;
        }
    }
    node->active = 0u;
    if (vfs->security_hooks.observe != NULL)
        vfs->security_hooks.observe(vfs->security_hooks.context,
            DUCK_VFS_SECURITY_UNLINK, 0u, node->inode, node->path,
            vfs->storage + node->storage_offset, node->length);
    return DUCK_VFS_OK;
}

duck_vfs_status duck_vfs_stat_path(const duck_vfs *vfs, const char *path, duck_vfs_stat *out)
{
    uint32_t index;
    const duck_vfs_node *node = NULL;
    if (vfs == NULL || out == NULL || !path_valid(path)) return DUCK_VFS_INVALID_ARGUMENT;
    for (index = 0u; index < vfs->node_count; ++index) {
        const duck_vfs_node *candidate = &vfs->nodes[index];
        size_t i, a, b;
        if (candidate->active == 0u) continue;
        a = text_length(candidate->path, sizeof(candidate->path));
        b = text_length(path, DUCK_VFS_PATH_MAX);
        if (a != b) continue;
        for (i = 0u; i < a && candidate->path[i] == path[i]; ++i) {}
        if (i == a) { node = candidate; break; }
    }
    if (node == NULL) return DUCK_VFS_NOT_FOUND;
    out->inode = node->inode;
    out->size = node->length;
    out->capacity = node->capacity;
    out->type = node->type;
    return DUCK_VFS_OK;
}

duck_vfs_status duck_vfs_readdir(
    const duck_vfs *vfs, const char *path, uint32_t *cursor,
    duck_vfs_dirent *entry
)
{
    uint32_t parent_index, index;
    const duck_vfs_node *parent = NULL;
    size_t parent_length;
    if (vfs == NULL || cursor == NULL || entry == NULL || !path_valid(path))
        return DUCK_VFS_INVALID_ARGUMENT;
    for (index = 0u; index < vfs->node_count; ++index) {
        const duck_vfs_node *candidate = &vfs->nodes[index];
        size_t i, length;
        if (candidate->active == 0u) continue;
        length = text_length(candidate->path, sizeof(candidate->path));
        parent_length = text_length(path, DUCK_VFS_PATH_MAX);
        if (length != parent_length) continue;
        for (i = 0u; i < length && candidate->path[i] == path[i]; ++i) {}
        if (i == length) { parent = candidate; parent_index = index; break; }
    }
    if (parent == NULL) return DUCK_VFS_NOT_FOUND;
    if (parent->type != DUCK_VFS_DIRECTORY) return DUCK_VFS_NOT_DIRECTORY;
    parent_length = text_length(parent->path, sizeof(parent->path));
    for (index = *cursor; index < vfs->node_count; ++index) {
        const duck_vfs_node *candidate = &vfs->nodes[index];
        size_t prefix_index, name_length = 0u, candidate_length;
        const char *name;
        if (candidate->active == 0u || index == parent_index) continue;
        candidate_length = text_length(candidate->path, sizeof(candidate->path));
        if (parent_length == 1u) {
            if (candidate->path[0] != '/' || candidate_length <= 1u) continue;
            name = candidate->path + 1u;
        } else {
            if (candidate_length <= parent_length ||
                candidate->path[parent_length] != '/') continue;
            for (prefix_index = 0u; prefix_index < parent_length; ++prefix_index) {
                if (candidate->path[prefix_index] != parent->path[prefix_index]) break;
            }
            if (prefix_index != parent_length) continue;
            name = candidate->path + parent_length + 1u;
        }
        while (name[name_length] != '\0' && name[name_length] != '/') ++name_length;
        if (name[name_length] == '/') continue;
        if (name_length == 0u || name_length >= DUCK_VFS_NAME_MAX)
            return DUCK_VFS_INVALID_PATH;
        for (prefix_index = 0u; prefix_index < name_length; ++prefix_index)
            entry->name[prefix_index] = name[prefix_index];
        entry->name[name_length] = '\0';
        entry->inode = candidate->inode;
        entry->type = candidate->type;
        *cursor = index + 1u;
        return DUCK_VFS_OK;
    }
    return DUCK_VFS_NOT_FOUND;
}

duck_vfs_status duck_vfs_set_security_hooks(
    duck_vfs *vfs, const duck_vfs_security_hooks *hooks)
{
    if (vfs == NULL) return DUCK_VFS_INVALID_ARGUMENT;
    if (hooks == NULL) {
        vfs->security_hooks.context = NULL;
        vfs->security_hooks.admit = NULL;
        vfs->security_hooks.observe = NULL;
        return DUCK_VFS_OK;
    }
    vfs->security_hooks = *hooks;
    return DUCK_VFS_OK;
}

duck_vfs_status duck_vfs_admit_execute(
    duck_vfs *vfs, const char *path, uint64_t owner_id)
{
    duck_vfs_node *node;
    if (vfs == NULL || owner_id == 0u || !path_valid(path))
        return DUCK_VFS_INVALID_ARGUMENT;
    node = find_node(vfs, path, NULL);
    if (node == NULL) return DUCK_VFS_NOT_FOUND;
    if (node->type != DUCK_VFS_REGULAR) return DUCK_VFS_IS_DIRECTORY;
    if (vfs->security_hooks.admit != NULL &&
        vfs->security_hooks.admit(vfs->security_hooks.context,
            DUCK_VFS_SECURITY_EXECUTE, owner_id, node->path,
            vfs->storage + node->storage_offset, node->length) == 0)
        return DUCK_VFS_PERMISSION_DENIED;
    if (vfs->security_hooks.observe != NULL)
        vfs->security_hooks.observe(vfs->security_hooks.context,
            DUCK_VFS_SECURITY_EXECUTE, owner_id, node->inode, node->path,
            vfs->storage + node->storage_offset, node->length);
    return DUCK_VFS_OK;
}
