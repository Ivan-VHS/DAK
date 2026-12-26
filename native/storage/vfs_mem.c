#include "dak/storage/vfs.h"

#include "dak/desktop/desktop_core.h"

#include <string.h>

#define DAK_VFS_ROOT_PROCESS 1u
#define DAK_VFS_PERMISSION_READ  4u
#define DAK_VFS_PERMISSION_WRITE 2u
#define DAK_VFS_PERMISSION_EXEC  1u

static size_t bounded_length(const char *text, size_t maximum)
{
    size_t length = 0u;
    if (text == NULL) return maximum;
    while (length < maximum && text[length] != '\0') ++length;
    return length;
}

static dak_vfs_status normalize_path(const char *path,
                                     char output[DAK_VFS_PATH_BYTES])
{
    const dak_desktop_status status =
        dak_file_manager_normalize_path(path, output, DAK_VFS_PATH_BYTES);
    if (status == DAK_DESKTOP_OK) return DAK_VFS_OK;
    if (status == DAK_DESKTOP_PERMISSION_DENIED) return DAK_VFS_PERMISSION_DENIED;
    if (status == DAK_DESKTOP_CAPACITY) return DAK_VFS_CAPACITY;
    return DAK_VFS_INVALID_PATH;
}

static dak_vfs_node *find_node_mutable(dak_vfs *vfs, uint32_t node_id)
{
    if (vfs == NULL || node_id == 0u) return NULL;
    for (size_t i = 0u; i < DAK_VFS_MAX_NODES; ++i) {
        if (vfs->nodes[i].occupied && vfs->nodes[i].id == node_id) {
            return &vfs->nodes[i];
        }
    }
    return NULL;
}

static const dak_vfs_node *find_node(const dak_vfs *vfs, uint32_t node_id)
{
    if (vfs == NULL || node_id == 0u) return NULL;
    for (size_t i = 0u; i < DAK_VFS_MAX_NODES; ++i) {
        if (vfs->nodes[i].occupied && vfs->nodes[i].id == node_id) {
            return &vfs->nodes[i];
        }
    }
    return NULL;
}

static bool has_permission(const dak_vfs_node *node,
                           uint32_t caller_process,
                           uint32_t requested)
{
    uint32_t granted;
    if (node == NULL || caller_process == 0u) return false;
    if (caller_process == DAK_VFS_ROOT_PROCESS) return true;
    if (caller_process == node->owner_process) {
        granted = (node->mode >> 6u) & 7u;
    } else {
        granted = node->mode & 7u;
    }
    return (granted & requested) == requested;
}

static const dak_vfs_node *find_child(const dak_vfs *vfs,
                                      uint32_t parent_id,
                                      const char *name,
                                      size_t name_length)
{
    for (size_t i = 0u; i < DAK_VFS_MAX_NODES; ++i) {
        const dak_vfs_node *node = &vfs->nodes[i];
        if (!node->occupied || node->parent_id != parent_id) continue;
        if (strlen(node->name) == name_length &&
            memcmp(node->name, name, name_length) == 0) return node;
    }
    return NULL;
}

static dak_vfs_node *find_free_node(dak_vfs *vfs)
{
    for (size_t i = 0u; i < DAK_VFS_MAX_NODES; ++i) {
        if (!vfs->nodes[i].occupied) return &vfs->nodes[i];
    }
    return NULL;
}

static dak_vfs_status resolve_path(const dak_vfs *vfs,
                                   uint32_t caller_process,
                                   const char *normalized_path,
                                   const dak_vfs_node **out_node)
{
    const dak_vfs_node *current;
    const char *cursor;
    if (vfs == NULL || !vfs->initialized || caller_process == 0u ||
        normalized_path == NULL || out_node == NULL ||
        normalized_path[0] != '/') return DAK_VFS_INVALID_ARGUMENT;
    current = find_node(vfs, vfs->root_node_id);
    if (current == NULL || current->type != DAK_VFS_NODE_DIRECTORY) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    cursor = normalized_path + 1;
    while (*cursor != '\0') {
        const char *segment = cursor;
        size_t segment_length;
        const dak_vfs_node *child;
        if (current->type != DAK_VFS_NODE_DIRECTORY) return DAK_VFS_NOT_DIRECTORY;
        if (!has_permission(current, caller_process, DAK_VFS_PERMISSION_EXEC)) {
            return DAK_VFS_PERMISSION_DENIED;
        }
        while (*cursor != '\0' && *cursor != '/') ++cursor;
        segment_length = (size_t)(cursor - segment);
        if (segment_length == 0u || segment_length >= DAK_VFS_NAME_BYTES) {
            return DAK_VFS_INVALID_PATH;
        }
        child = find_child(vfs, current->id, segment, segment_length);
        if (child == NULL) return DAK_VFS_NOT_FOUND;
        current = child;
        if (*cursor == '/') ++cursor;
    }
    *out_node = current;
    return DAK_VFS_OK;
}

static dak_vfs_status resolve_parent(dak_vfs *vfs,
                                     uint32_t caller_process,
                                     const char *input_path,
                                     dak_vfs_node **out_parent,
                                     char out_name[DAK_VFS_NAME_BYTES])
{
    char path[DAK_VFS_PATH_BYTES];
    char parent_path[DAK_VFS_PATH_BYTES];
    char *last_separator;
    size_t name_length;
    const dak_vfs_node *parent_const;
    dak_vfs_status status = normalize_path(input_path, path);
    if (status != DAK_VFS_OK) return status;
    if (strcmp(path, "/") == 0) return DAK_VFS_PERMISSION_DENIED;

    last_separator = strrchr(path, '/');
    if (last_separator == NULL || last_separator[1] == '\0') return DAK_VFS_INVALID_PATH;
    name_length = bounded_length(last_separator + 1, DAK_VFS_NAME_BYTES);
    if (name_length == 0u || name_length >= DAK_VFS_NAME_BYTES) return DAK_VFS_CAPACITY;

    if (last_separator == path) {
        parent_path[0] = '/';
        parent_path[1] = '\0';
    } else {
        const size_t parent_length = (size_t)(last_separator - path);
        memcpy(parent_path, path, parent_length);
        parent_path[parent_length] = '\0';
    }

    status = resolve_path(vfs, caller_process, parent_path, &parent_const);
    if (status != DAK_VFS_OK) return status;
    if (parent_const->type != DAK_VFS_NODE_DIRECTORY) return DAK_VFS_NOT_DIRECTORY;
    if (!has_permission(parent_const, caller_process,
                        DAK_VFS_PERMISSION_WRITE | DAK_VFS_PERMISSION_EXEC)) {
        return DAK_VFS_PERMISSION_DENIED;
    }
    *out_parent = find_node_mutable(vfs, parent_const->id);
    if (*out_parent == NULL) return DAK_VFS_INVALID_ARGUMENT;
    memcpy(out_name, last_separator + 1, name_length + 1u);
    return DAK_VFS_OK;
}

static dak_vfs_status create_node(dak_vfs *vfs,
                                  uint32_t caller_process,
                                  const char *path,
                                  uint32_t owner_process,
                                  uint32_t mode,
                                  dak_vfs_node_type type,
                                  uint8_t *storage,
                                  size_t capacity,
                                  uint32_t *node_id)
{
    dak_vfs_node *parent;
    dak_vfs_node *slot;
    char name[DAK_VFS_NAME_BYTES] = {0};
    dak_vfs_status status;
    if (vfs == NULL || !vfs->initialized || caller_process == 0u ||
        owner_process == 0u || node_id == NULL ||
        (mode & ~DAK_VFS_MODE_MASK) != 0u) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    if (caller_process != DAK_VFS_ROOT_PROCESS && owner_process != caller_process) {
        return DAK_VFS_PERMISSION_DENIED;
    }
    if (type == DAK_VFS_NODE_FILE) {
        if (storage == NULL || capacity == 0u) return DAK_VFS_INVALID_ARGUMENT;
    } else if (type == DAK_VFS_NODE_DIRECTORY) {
        if (storage != NULL || capacity != 0u) return DAK_VFS_INVALID_ARGUMENT;
    } else {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    status = resolve_parent(vfs, caller_process, path, &parent, name);
    if (status != DAK_VFS_OK) return status;
    if (find_child(vfs, parent->id, name, strlen(name)) != NULL) {
        return DAK_VFS_ALREADY_EXISTS;
    }
    if (vfs->next_node_id == 0u || vfs->next_node_id == UINT32_MAX ||
        vfs->next_generation == 0u || vfs->next_generation == UINT32_MAX) {
        return DAK_VFS_OVERFLOW;
    }
    slot = find_free_node(vfs);
    if (slot == NULL) return DAK_VFS_CAPACITY;

    (void)memset(slot, 0, sizeof(*slot));
    slot->id = vfs->next_node_id++;
    slot->generation = vfs->next_generation++;
    slot->parent_id = parent->id;
    slot->owner_process = owner_process;
    slot->mode = mode;
    slot->type = type;
    memcpy(slot->name, name, strlen(name) + 1u);
    slot->storage = storage;
    slot->capacity = capacity;
    slot->occupied = true;
    *node_id = slot->id;
    return DAK_VFS_OK;
}

dak_vfs_status dak_vfs_init(dak_vfs *vfs)
{
    dak_vfs_node *root;
    if (vfs == NULL) return DAK_VFS_INVALID_ARGUMENT;
    (void)memset(vfs, 0, sizeof(*vfs));
    vfs->next_node_id = 2u;
    vfs->next_handle_id = 1u;
    vfs->next_generation = 2u;
    vfs->root_node_id = 1u;
    vfs->initialized = true;
    root = &vfs->nodes[0];
    root->id = 1u;
    root->generation = 1u;
    root->owner_process = DAK_VFS_ROOT_PROCESS;
    root->mode = UINT32_C(0755);
    root->type = DAK_VFS_NODE_DIRECTORY;
    root->name[0] = '/';
    root->name[1] = '\0';
    root->occupied = true;
    return DAK_VFS_OK;
}

dak_vfs_status dak_vfs_mkdir(dak_vfs *vfs, uint32_t caller_process,
                              const char *path, uint32_t owner_process,
                              uint32_t mode, uint32_t *node_id)
{
    return create_node(vfs, caller_process, path, owner_process, mode,
                       DAK_VFS_NODE_DIRECTORY, NULL, 0u, node_id);
}

dak_vfs_status dak_vfs_create_file(dak_vfs *vfs, uint32_t caller_process,
                                    const char *path, uint32_t owner_process,
                                    uint32_t mode, uint8_t *storage,
                                    size_t capacity, uint32_t *node_id)
{
    return create_node(vfs, caller_process, path, owner_process, mode,
                       DAK_VFS_NODE_FILE, storage, capacity, node_id);
}

static dak_vfs_handle *find_handle_mutable(dak_vfs *vfs, uint32_t handle_id)
{
    for (size_t i = 0u; i < DAK_VFS_MAX_HANDLES; ++i) {
        if (vfs->handles[i].active && vfs->handles[i].id == handle_id) {
            return &vfs->handles[i];
        }
    }
    return NULL;
}

static dak_vfs_status resolve_handle(dak_vfs *vfs,
                                     uint32_t caller_process,
                                     uint32_t handle_id,
                                     uint32_t required_flag,
                                     dak_vfs_handle **out_handle,
                                     dak_vfs_node **out_node)
{
    dak_vfs_handle *handle;
    dak_vfs_node *node;
    if (vfs == NULL || !vfs->initialized || caller_process == 0u ||
        out_handle == NULL || out_node == NULL) return DAK_VFS_INVALID_ARGUMENT;
    handle = find_handle_mutable(vfs, handle_id);
    if (handle == NULL) return DAK_VFS_INVALID_HANDLE;
    if (handle->owner_process != caller_process) return DAK_VFS_PERMISSION_DENIED;
    if ((handle->flags & required_flag) == 0u) return DAK_VFS_PERMISSION_DENIED;
    node = find_node_mutable(vfs, handle->node_id);
    if (node == NULL || node->generation != handle->node_generation ||
        node->type != DAK_VFS_NODE_FILE) return DAK_VFS_INVALID_HANDLE;
    *out_handle = handle;
    *out_node = node;
    return DAK_VFS_OK;
}

dak_vfs_status dak_vfs_open(dak_vfs *vfs, uint32_t caller_process,
                             const char *path, uint32_t flags,
                             uint32_t *handle_id)
{
    char normalized[DAK_VFS_PATH_BYTES];
    const dak_vfs_node *node_const;
    dak_vfs_node *node;
    dak_vfs_handle *slot = NULL;
    dak_vfs_status status;
    uint32_t permissions = 0u;
    if (vfs == NULL || !vfs->initialized || caller_process == 0u ||
        handle_id == NULL || flags == 0u ||
        (flags & ~(DAK_VFS_OPEN_READ | DAK_VFS_OPEN_WRITE)) != 0u) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    status = normalize_path(path, normalized);
    if (status != DAK_VFS_OK) return status;
    status = resolve_path(vfs, caller_process, normalized, &node_const);
    if (status != DAK_VFS_OK) return status;
    if (node_const->type == DAK_VFS_NODE_DIRECTORY) return DAK_VFS_IS_DIRECTORY;
    if ((flags & DAK_VFS_OPEN_READ) != 0u) permissions |= DAK_VFS_PERMISSION_READ;
    if ((flags & DAK_VFS_OPEN_WRITE) != 0u) permissions |= DAK_VFS_PERMISSION_WRITE;
    if (!has_permission(node_const, caller_process, permissions)) {
        return DAK_VFS_PERMISSION_DENIED;
    }
    node = find_node_mutable(vfs, node_const->id);
    if (node == NULL) return DAK_VFS_NOT_FOUND;
    for (size_t i = 0u; i < DAK_VFS_MAX_HANDLES; ++i) {
        if (!vfs->handles[i].active) { slot = &vfs->handles[i]; break; }
    }
    if (slot == NULL) return DAK_VFS_CAPACITY;
    if (vfs->next_handle_id == 0u || vfs->next_handle_id == UINT32_MAX ||
        vfs->next_generation == 0u || vfs->next_generation == UINT32_MAX) {
        return DAK_VFS_OVERFLOW;
    }
    (void)memset(slot, 0, sizeof(*slot));
    slot->id = vfs->next_handle_id++;
    slot->generation = vfs->next_generation++;
    slot->node_id = node->id;
    slot->node_generation = node->generation;
    slot->owner_process = caller_process;
    slot->flags = flags;
    slot->active = true;
    *handle_id = slot->id;
    return DAK_VFS_OK;
}

dak_vfs_status dak_vfs_read(dak_vfs *vfs, uint32_t caller_process,
                             uint32_t handle_id, void *buffer,
                             size_t requested, size_t *read_bytes)
{
    dak_vfs_handle *handle;
    dak_vfs_node *node;
    dak_vfs_status status;
    size_t available;
    size_t amount;
    if (read_bytes == NULL || (requested != 0u && buffer == NULL)) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    *read_bytes = 0u;
    status = resolve_handle(vfs, caller_process, handle_id, DAK_VFS_OPEN_READ,
                            &handle, &node);
    if (status != DAK_VFS_OK) return status;
    if (handle->offset >= node->size) return DAK_VFS_OK;
    available = node->size - handle->offset;
    amount = requested < available ? requested : available;
    if (amount != 0u) memcpy(buffer, node->storage + handle->offset, amount);
    handle->offset += amount;
    *read_bytes = amount;
    return DAK_VFS_OK;
}

dak_vfs_status dak_vfs_write(dak_vfs *vfs, uint32_t caller_process,
                              uint32_t handle_id, const void *buffer,
                              size_t requested, size_t *written_bytes)
{
    dak_vfs_handle *handle;
    dak_vfs_node *node;
    dak_vfs_status status;
    size_t available;
    size_t amount;
    if (written_bytes == NULL || (requested != 0u && buffer == NULL)) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    *written_bytes = 0u;
    status = resolve_handle(vfs, caller_process, handle_id, DAK_VFS_OPEN_WRITE,
                            &handle, &node);
    if (status != DAK_VFS_OK) return status;
    if (handle->offset > node->capacity) return DAK_VFS_CAPACITY;
    available = node->capacity - handle->offset;
    amount = requested < available ? requested : available;
    if (requested != 0u && amount == 0u) return DAK_VFS_CAPACITY;
    if (amount != 0u) {
        /* A seek may create a hole. Zero it before exposing the new file size. */
        if (handle->offset > node->size) {
            memset(node->storage + node->size, 0, handle->offset - node->size);
        }
        memcpy(node->storage + handle->offset, buffer, amount);
        handle->offset += amount;
        if (handle->offset > node->size) node->size = handle->offset;
    }
    *written_bytes = amount;
    return DAK_VFS_OK;
}

dak_vfs_status dak_vfs_seek(dak_vfs *vfs, uint32_t caller_process,
                             uint32_t handle_id, size_t offset)
{
    dak_vfs_handle *handle;
    dak_vfs_node *node;
    dak_vfs_status status;
    if (vfs == NULL || !vfs->initialized || caller_process == 0u) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    handle = find_handle_mutable(vfs, handle_id);
    if (handle == NULL) return DAK_VFS_INVALID_HANDLE;
    if (handle->owner_process != caller_process) return DAK_VFS_PERMISSION_DENIED;
    node = find_node_mutable(vfs, handle->node_id);
    if (node == NULL || node->generation != handle->node_generation) {
        return DAK_VFS_INVALID_HANDLE;
    }
    status = offset <= node->capacity ? DAK_VFS_OK : DAK_VFS_CAPACITY;
    if (status == DAK_VFS_OK) handle->offset = offset;
    return status;
}

dak_vfs_status dak_vfs_close(dak_vfs *vfs, uint32_t caller_process,
                              uint32_t handle_id)
{
    dak_vfs_handle *handle;
    if (vfs == NULL || !vfs->initialized || caller_process == 0u) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    handle = find_handle_mutable(vfs, handle_id);
    if (handle == NULL) return DAK_VFS_INVALID_HANDLE;
    if (handle->owner_process != caller_process) return DAK_VFS_PERMISSION_DENIED;
    (void)memset(handle, 0, sizeof(*handle));
    return DAK_VFS_OK;
}

dak_vfs_status dak_vfs_stat_path(const dak_vfs *vfs, uint32_t caller_process,
                                  const char *path, dak_vfs_stat *out_stat)
{
    char normalized[DAK_VFS_PATH_BYTES];
    const dak_vfs_node *node;
    dak_vfs_status status;
    if (out_stat == NULL) return DAK_VFS_INVALID_ARGUMENT;
    status = normalize_path(path, normalized);
    if (status != DAK_VFS_OK) return status;
    status = resolve_path(vfs, caller_process, normalized, &node);
    if (status != DAK_VFS_OK) return status;
    if (!has_permission(node, caller_process, DAK_VFS_PERMISSION_READ)) {
        return DAK_VFS_PERMISSION_DENIED;
    }
    out_stat->node_id = node->id;
    out_stat->owner_process = node->owner_process;
    out_stat->mode = node->mode;
    out_stat->type = node->type;
    out_stat->size = node->size;
    out_stat->capacity = node->capacity;
    return DAK_VFS_OK;
}

dak_vfs_status dak_vfs_list_directory(const dak_vfs *vfs,
                                       uint32_t caller_process,
                                       const char *path,
                                       dak_vfs_dirent *entries,
                                       size_t entry_capacity,
                                       size_t *entry_count)
{
    char normalized[DAK_VFS_PATH_BYTES];
    const dak_vfs_node *directory;
    dak_vfs_status status;
    size_t required = 0u;
    if (entry_count == NULL || (entry_capacity != 0u && entries == NULL)) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    *entry_count = 0u;
    status = normalize_path(path, normalized);
    if (status != DAK_VFS_OK) return status;
    status = resolve_path(vfs, caller_process, normalized, &directory);
    if (status != DAK_VFS_OK) return status;
    if (directory->type != DAK_VFS_NODE_DIRECTORY) return DAK_VFS_NOT_DIRECTORY;
    if (!has_permission(directory, caller_process,
                        DAK_VFS_PERMISSION_READ | DAK_VFS_PERMISSION_EXEC)) {
        return DAK_VFS_PERMISSION_DENIED;
    }
    for (size_t i = 0u; i < DAK_VFS_MAX_NODES; ++i) {
        if (vfs->nodes[i].occupied && vfs->nodes[i].parent_id == directory->id) {
            ++required;
        }
    }
    *entry_count = required;
    if (required > entry_capacity) return DAK_VFS_CAPACITY;
    required = 0u;
    for (size_t i = 0u; i < DAK_VFS_MAX_NODES; ++i) {
        const dak_vfs_node *node = &vfs->nodes[i];
        if (!node->occupied || node->parent_id != directory->id) continue;
        entries[required].node_id = node->id;
        entries[required].type = node->type;
        memcpy(entries[required].name, node->name, strlen(node->name) + 1u);
        ++required;
    }
    return DAK_VFS_OK;
}

static bool node_has_open_handle(const dak_vfs *vfs, uint32_t node_id)
{
    for (size_t i = 0u; i < DAK_VFS_MAX_HANDLES; ++i) {
        if (vfs->handles[i].active && vfs->handles[i].node_id == node_id) return true;
    }
    return false;
}

dak_vfs_status dak_vfs_unlink(dak_vfs *vfs, uint32_t caller_process,
                               const char *path)
{
    char normalized[DAK_VFS_PATH_BYTES];
    const dak_vfs_node *node_const;
    dak_vfs_node *parent;
    dak_vfs_node *node;
    char name[DAK_VFS_NAME_BYTES];
    dak_vfs_status status;
    if (vfs == NULL || !vfs->initialized || caller_process == 0u) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    status = resolve_parent(vfs, caller_process, path, &parent, name);
    if (status != DAK_VFS_OK) return status;
    if (find_child(vfs, parent->id, name, strlen(name)) == NULL) return DAK_VFS_NOT_FOUND;
    status = normalize_path(path, normalized);
    if (status != DAK_VFS_OK) return status;
    status = resolve_path(vfs, caller_process, normalized, &node_const);
    if (status != DAK_VFS_OK) return status;
    if (node_const->id == vfs->root_node_id) return DAK_VFS_PERMISSION_DENIED;
    if (node_has_open_handle(vfs, node_const->id)) return DAK_VFS_BUSY;
    if (node_const->type == DAK_VFS_NODE_DIRECTORY) {
        for (size_t i = 0u; i < DAK_VFS_MAX_NODES; ++i) {
            if (vfs->nodes[i].occupied && vfs->nodes[i].parent_id == node_const->id) {
                return DAK_VFS_NOT_EMPTY;
            }
        }
    }
    node = find_node_mutable(vfs, node_const->id);
    if (node == NULL) return DAK_VFS_NOT_FOUND;
    (void)memset(node, 0, sizeof(*node));
    return DAK_VFS_OK;
}

dak_vfs_status dak_vfs_rename(dak_vfs *vfs, uint32_t caller_process,
                               const char *old_path, const char *new_path)
{
    char old_normalized[DAK_VFS_PATH_BYTES];
    dak_vfs_node *old_parent;
    dak_vfs_node *new_parent;
    dak_vfs_node *moving;
    const dak_vfs_node *old_const;
    char old_name[DAK_VFS_NAME_BYTES];
    char new_name[DAK_VFS_NAME_BYTES];
    dak_vfs_status status;
    if (vfs == NULL || !vfs->initialized || caller_process == 0u) {
        return DAK_VFS_INVALID_ARGUMENT;
    }
    status = resolve_parent(vfs, caller_process, old_path, &old_parent, old_name);
    if (status != DAK_VFS_OK) return status;
    status = normalize_path(old_path, old_normalized);
    if (status != DAK_VFS_OK) return status;
    status = resolve_path(vfs, caller_process, old_normalized, &old_const);
    if (status != DAK_VFS_OK) return status;
    status = resolve_parent(vfs, caller_process, new_path, &new_parent, new_name);
    if (status != DAK_VFS_OK) return status;
    if (find_child(vfs, new_parent->id, new_name, strlen(new_name)) != NULL) {
        return DAK_VFS_ALREADY_EXISTS;
    }
    moving = find_node_mutable(vfs, old_const->id);
    if (moving == NULL) return DAK_VFS_NOT_FOUND;
    if (moving->type == DAK_VFS_NODE_DIRECTORY) {
        uint32_t ancestor = new_parent->id;
        while (ancestor != vfs->root_node_id) {
            if (ancestor == moving->id) return DAK_VFS_INVALID_ARGUMENT;
            {
                const dak_vfs_node *parent_node = find_node(vfs, ancestor);
                if (parent_node == NULL) return DAK_VFS_INVALID_ARGUMENT;
                ancestor = parent_node->parent_id;
            }
        }
    }
    moving->parent_id = new_parent->id;
    memcpy(moving->name, new_name, strlen(new_name) + 1u);
    return DAK_VFS_OK;
}

const char *dak_vfs_status_name(dak_vfs_status status)
{
    switch (status) {
        case DAK_VFS_OK: return "ok";
        case DAK_VFS_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_VFS_NOT_FOUND: return "not-found";
        case DAK_VFS_ALREADY_EXISTS: return "already-exists";
        case DAK_VFS_PERMISSION_DENIED: return "permission-denied";
        case DAK_VFS_NOT_DIRECTORY: return "not-directory";
        case DAK_VFS_IS_DIRECTORY: return "is-directory";
        case DAK_VFS_CAPACITY: return "capacity";
        case DAK_VFS_INVALID_HANDLE: return "invalid-handle";
        case DAK_VFS_BUSY: return "busy";
        case DAK_VFS_NOT_EMPTY: return "not-empty";
        case DAK_VFS_INVALID_PATH: return "invalid-path";
        case DAK_VFS_OVERFLOW: return "overflow";
        default: return "unknown";
    }
}
