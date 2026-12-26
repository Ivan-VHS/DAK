#include "dak/desktop/application_launcher.h"

#include <string.h>

#define DAK_APP_SYSTEM_PROCESS 1u
#define DAK_APP_MAX_IMAGE_BYTES (UINT64_C(1) << 30u)

static size_t bounded_length(const char *text, size_t maximum)
{
    size_t length = 0u;
    if (text == NULL) return maximum;
    while (length < maximum && text[length] != '\0') ++length;
    return length;
}

static bool app_id_valid(const char *app_id)
{
    const size_t length = bounded_length(app_id, DAK_APP_ID_BYTES);
    if (length == 0u || length >= DAK_APP_ID_BYTES) return false;
    if (!((app_id[0] >= 'a' && app_id[0] <= 'z') ||
          (app_id[0] >= '0' && app_id[0] <= '9'))) return false;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char ch = (unsigned char)app_id[i];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
              ch == '.' || ch == '_' || ch == '-')) return false;
    }
    return true;
}

static bool display_name_valid(const char *display_name)
{
    const size_t length = bounded_length(display_name, DAK_APP_NAME_BYTES);
    if (length == 0u || length >= DAK_APP_NAME_BYTES) return false;
    for (size_t i = 0u; i < length; ++i) {
        const unsigned char ch = (unsigned char)display_name[i];
        if (ch < 0x20u || ch == 0x7fu) return false;
    }
    return true;
}

static bool entry_path_valid(const char *entry_path)
{
    size_t length;
    size_t cursor = 0u;
    if (entry_path == NULL) return false;
    length = bounded_length(entry_path, DAK_APP_ENTRY_BYTES);
    if (length == 0u || length >= DAK_APP_ENTRY_BYTES ||
        entry_path[length - 1u] == '/' || entry_path[0] == '/' ||
        entry_path[0] == '\\') return false;

    while (cursor < length) {
        size_t start = cursor;
        size_t segment_length;
        while (cursor < length && entry_path[cursor] != '/') {
            const unsigned char ch = (unsigned char)entry_path[cursor];
            if (ch < 0x20u || ch == 0x7fu || ch == '\\' || ch == ':') return false;
            ++cursor;
        }
        segment_length = cursor - start;
        if (segment_length == 0u ||
            (segment_length == 1u && entry_path[start] == '.') ||
            (segment_length == 2u && entry_path[start] == '.' &&
             entry_path[start + 1u] == '.')) return false;
        if (cursor < length) ++cursor;
    }
    return true;
}

static bool descriptor_valid(const dak_app_descriptor_v1 *descriptor)
{
    return descriptor != NULL &&
        descriptor->struct_size == (uint32_t)sizeof(*descriptor) &&
        descriptor->version == DAK_APP_LAUNCHER_ABI &&
        app_id_valid(descriptor->app_id) &&
        display_name_valid(descriptor->display_name) &&
        entry_path_valid(descriptor->entry_path) &&
        descriptor->app_version != 0u &&
        descriptor->required_abi_version != 0u &&
        descriptor->maximum_image_bytes != 0u &&
        descriptor->maximum_image_bytes <= DAK_APP_MAX_IMAGE_BYTES;
}

static dak_registered_app_v1 *find_record_mutable(dak_app_launcher *launcher,
                                                    const char *app_id)
{
    if (launcher == NULL || !app_id_valid(app_id)) return NULL;
    for (size_t i = 0u; i < DAK_APP_MAX_REGISTERED; ++i) {
        dak_registered_app_v1 *record = &launcher->applications[i];
        if (record->occupied && strcmp(record->descriptor.app_id, app_id) == 0) {
            return record;
        }
    }
    return NULL;
}

const dak_app_descriptor_v1 *dak_app_launcher_find(
    const dak_app_launcher *launcher,
    const char *app_id
)
{
    if (launcher == NULL || !launcher->initialized || !app_id_valid(app_id)) return NULL;
    for (size_t i = 0u; i < DAK_APP_MAX_REGISTERED; ++i) {
        const dak_registered_app_v1 *record = &launcher->applications[i];
        if (record->occupied && record->signature_verified &&
            strcmp(record->descriptor.app_id, app_id) == 0) {
            return &record->descriptor;
        }
    }
    return NULL;
}

dak_app_status dak_app_launcher_init(
    dak_app_launcher *launcher,
    uint32_t native_abi_version,
    const dak_app_launcher_ops_v1 *operations,
    void *context
)
{
    if (launcher == NULL || operations == NULL || native_abi_version == 0u) {
        return DAK_APP_INVALID_ARGUMENT;
    }
    if (operations->struct_size != (uint32_t)sizeof(*operations) ||
        operations->version != DAK_APP_LAUNCHER_ABI) {
        return DAK_APP_ABI_UNSUPPORTED;
    }
    if (operations->verify_signature == NULL ||
        operations->authorize == NULL || operations->spawn == NULL) {
        return DAK_APP_INVALID_ARGUMENT;
    }
    (void)memset(launcher, 0, sizeof(*launcher));
    launcher->operations = *operations;
    launcher->context = context;
    launcher->native_abi_version = native_abi_version;
    launcher->next_generation = 1u;
    launcher->initialized = true;
    return DAK_APP_OK;
}

dak_app_status dak_app_launcher_register(
    dak_app_launcher *launcher,
    uint32_t registrar_process,
    const dak_app_descriptor_v1 *descriptor,
    const uint8_t *canonical_manifest,
    size_t manifest_bytes,
    const uint8_t *signature,
    size_t signature_bytes
)
{
    dak_registered_app_v1 *slot = NULL;
    dak_app_status status;
    if (launcher == NULL || !launcher->initialized || registrar_process == 0u ||
        descriptor == NULL || canonical_manifest == NULL || signature == NULL) {
        return DAK_APP_INVALID_ARGUMENT;
    }
    if (registrar_process != DAK_APP_SYSTEM_PROCESS) {
        return DAK_APP_PERMISSION_DENIED;
    }
    if (!descriptor_valid(descriptor)) return DAK_APP_INVALID_DESCRIPTOR;
    if (descriptor->required_abi_version > launcher->native_abi_version) {
        return DAK_APP_ABI_UNSUPPORTED;
    }
    if (manifest_bytes == 0u || manifest_bytes > DAK_APP_MAX_MANIFEST_BYTES ||
        signature_bytes == 0u || signature_bytes > DAK_APP_MAX_SIGNATURE_BYTES) {
        return DAK_APP_INVALID_ARGUMENT;
    }
    if (find_record_mutable(launcher, descriptor->app_id) != NULL) {
        return DAK_APP_ALREADY_REGISTERED;
    }
    if (launcher->count >= DAK_APP_MAX_REGISTERED) return DAK_APP_CAPACITY;
    if (launcher->next_generation == 0u ||
        launcher->next_generation == UINT32_MAX) return DAK_APP_OVERFLOW;
    status = launcher->operations.verify_signature(
        launcher->context, descriptor, canonical_manifest, manifest_bytes,
        signature, signature_bytes
    );
    if (status != DAK_APP_OK) return DAK_APP_SIGNATURE_REJECTED;

    for (size_t i = 0u; i < DAK_APP_MAX_REGISTERED; ++i) {
        if (!launcher->applications[i].occupied) {
            slot = &launcher->applications[i];
            break;
        }
    }
    if (slot == NULL) return DAK_APP_CAPACITY;
    (void)memset(slot, 0, sizeof(*slot));
    slot->descriptor = *descriptor;
    slot->generation = launcher->next_generation++;
    slot->signature_verified = true;
    slot->occupied = true;
    ++launcher->count;
    return DAK_APP_OK;
}

dak_app_status dak_app_launcher_unregister(
    dak_app_launcher *launcher,
    uint32_t caller_process,
    const char *app_id
)
{
    dak_registered_app_v1 *record;
    if (launcher == NULL || !launcher->initialized || caller_process == 0u ||
        !app_id_valid(app_id)) return DAK_APP_INVALID_ARGUMENT;
    if (caller_process != DAK_APP_SYSTEM_PROCESS) return DAK_APP_PERMISSION_DENIED;
    record = find_record_mutable(launcher, app_id);
    if (record == NULL) return DAK_APP_NOT_FOUND;
    (void)memset(record, 0, sizeof(*record));
    --launcher->count;
    return DAK_APP_OK;
}

dak_app_status dak_app_launcher_launch(
    dak_app_launcher *launcher,
    uint32_t caller_process,
    const char *app_id,
    uint64_t granted_capabilities,
    bool user_approved,
    uint32_t *new_process_id
)
{
    const dak_app_descriptor_v1 *descriptor;
    dak_app_status status;
    uint32_t process_id = 0u;
    if (launcher == NULL || !launcher->initialized || caller_process == 0u ||
        new_process_id == NULL || !app_id_valid(app_id)) {
        return DAK_APP_INVALID_ARGUMENT;
    }
    *new_process_id = 0u;
    descriptor = dak_app_launcher_find(launcher, app_id);
    if (descriptor == NULL) return DAK_APP_NOT_FOUND;
    if (descriptor->required_abi_version > launcher->native_abi_version) {
        return DAK_APP_ABI_UNSUPPORTED;
    }
    if (!user_approved) return DAK_APP_USER_APPROVAL_REQUIRED;
    if (granted_capabilities != descriptor->required_capabilities) {
        return DAK_APP_CAPABILITY_MISMATCH;
    }
    status = launcher->operations.authorize(
        launcher->context, caller_process, descriptor,
        granted_capabilities, user_approved
    );
    if (status != DAK_APP_OK) return DAK_APP_PERMISSION_DENIED;
    status = launcher->operations.spawn(
        launcher->context, caller_process, descriptor,
        granted_capabilities, &process_id
    );
    if (status != DAK_APP_OK) return DAK_APP_SPAWN_FAILED;
    if (process_id == 0u || process_id == caller_process) return DAK_APP_SPAWN_FAILED;
    *new_process_id = process_id;
    return DAK_APP_OK;
}

const char *dak_app_status_name(dak_app_status status)
{
    switch (status) {
        case DAK_APP_OK: return "ok";
        case DAK_APP_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_APP_INVALID_DESCRIPTOR: return "invalid-descriptor";
        case DAK_APP_NOT_FOUND: return "not-found";
        case DAK_APP_ALREADY_REGISTERED: return "already-registered";
        case DAK_APP_CAPACITY: return "capacity";
        case DAK_APP_SIGNATURE_REJECTED: return "signature-rejected";
        case DAK_APP_ABI_UNSUPPORTED: return "abi-unsupported";
        case DAK_APP_PERMISSION_DENIED: return "permission-denied";
        case DAK_APP_USER_APPROVAL_REQUIRED: return "user-approval-required";
        case DAK_APP_CAPABILITY_MISMATCH: return "capability-mismatch";
        case DAK_APP_SPAWN_FAILED: return "spawn-failed";
        case DAK_APP_OVERFLOW: return "overflow";
        default: return "unknown";
    }
}
