#include "duck_vfs.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct hook_state {
    uint32_t observed[5];
    uint32_t denied;
} hook_state;

static int admit(
    void *context, uint32_t operation, uint64_t owner_id,
    const char *path, const void *bytes, size_t byte_count)
{
    hook_state *state = (hook_state *)context;
    (void)owner_id;
    (void)bytes;
    (void)byte_count;
    if (operation == DUCK_VFS_SECURITY_EXECUTE &&
        strcmp(path, "/bad.exe") == 0) {
        ++state->denied;
        return 0;
    }
    if (operation == DUCK_VFS_SECURITY_OPEN &&
        strcmp(path, "/blocked.dat") == 0) {
        ++state->denied;
        return 0;
    }
    if (operation == DUCK_VFS_SECURITY_UNLINK &&
        strcmp(path, "/protected.dat") == 0) {
        ++state->denied;
        return 0;
    }
    return 1;
}

static void observe(
    void *context, uint32_t operation, uint64_t owner_id,
    uint64_t inode, const char *path, const void *bytes, size_t byte_count)
{
    hook_state *state = (hook_state *)context;
    (void)owner_id;
    (void)inode;
    (void)path;
    (void)bytes;
    (void)byte_count;
    if (operation < sizeof(state->observed) / sizeof(state->observed[0]))
        ++state->observed[operation];
}

int main(void)
{
    static duck_vfs vfs;
    hook_state state = {{0u}, 0u};
    duck_vfs_security_hooks hooks = {&state, admit, observe};
    uint64_t handle = 0u;
    size_t written = 0u;
    const char payload[] = "guarded payload";

    duck_vfs_init(&vfs);
    assert(duck_vfs_set_security_hooks(&vfs, &hooks) == DUCK_VFS_OK);
    assert(duck_vfs_create_file(&vfs, "/good.dat", 128u,
        DUCK_VFS_READ_CAP, DUCK_VFS_WRITE_CAP) == DUCK_VFS_OK);
    assert(duck_vfs_create_file(&vfs, "/blocked.dat", 128u,
        DUCK_VFS_READ_CAP, DUCK_VFS_WRITE_CAP) == DUCK_VFS_OK);
    assert(duck_vfs_create_file(&vfs, "/bad.exe", 128u,
        DUCK_VFS_READ_CAP, DUCK_VFS_WRITE_CAP) == DUCK_VFS_OK);
    assert(duck_vfs_create_file(&vfs, "/good.exe", 128u,
        DUCK_VFS_READ_CAP, DUCK_VFS_WRITE_CAP) == DUCK_VFS_OK);
    assert(duck_vfs_create_file(&vfs, "/protected.dat", 128u,
        DUCK_VFS_READ_CAP, DUCK_VFS_WRITE_CAP) == DUCK_VFS_OK);

    assert(duck_vfs_open(&vfs, "/good.dat", DUCK_VFS_OPEN_WRITE,
        42u, DUCK_VFS_WRITE_CAP, &handle) == DUCK_VFS_OK);
    assert(duck_vfs_write(&vfs, handle, 42u, payload,
        sizeof(payload), &written) == DUCK_VFS_OK);
    assert(written == sizeof(payload));
    assert(duck_vfs_close(&vfs, handle, 42u) == DUCK_VFS_OK);
    assert(state.observed[DUCK_VFS_SECURITY_OPEN] == 1u);
    assert(state.observed[DUCK_VFS_SECURITY_WRITE] == 1u);

    assert(duck_vfs_open(&vfs, "/blocked.dat", DUCK_VFS_OPEN_READ,
        42u, DUCK_VFS_READ_CAP, &handle) == DUCK_VFS_PERMISSION_DENIED);
    assert(handle == 0u);
    assert(duck_vfs_admit_execute(&vfs, "/bad.exe", 42u) ==
        DUCK_VFS_PERMISSION_DENIED);
    assert(duck_vfs_admit_execute(&vfs, "/good.exe", 42u) == DUCK_VFS_OK);
    assert(state.observed[DUCK_VFS_SECURITY_EXECUTE] == 1u);

    assert(duck_vfs_unlink(&vfs, "/protected.dat") == DUCK_VFS_PERMISSION_DENIED);
    assert(duck_vfs_unlink(&vfs, "/good.exe") == DUCK_VFS_OK);
    assert(state.observed[DUCK_VFS_SECURITY_UNLINK] == 1u);
    assert(state.denied == 3u);

    assert(duck_vfs_set_security_hooks(&vfs, NULL) == DUCK_VFS_OK);
    puts("DAK BAV VFS hook tests passed.");
    return 0;
}
