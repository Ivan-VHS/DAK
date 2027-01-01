#include "vhs_polyglot_v2.h"

#include <string.h>

#define VHS_POLYGLOT_V2_REGISTRY_MAGIC UINT32_C(0x56505232)

static int bytes_are_token(const char *data, uint32_t bytes, uint32_t max_bytes,
                           int allow_plus)
{
    uint32_t i;

    if (data == NULL || bytes == 0u || bytes > max_bytes) return 0;
    for (i = 0u; i < bytes; ++i) {
        const unsigned char ch = (unsigned char)data[i];
        const int alpha = (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
                          (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z');
        const int digit = ch >= (unsigned char)'0' && ch <= (unsigned char)'9';
        const int punctuation = ch == (unsigned char)'.' ||
                                ch == (unsigned char)'_' ||
                                ch == (unsigned char)'-' ||
                                (allow_plus && ch == (unsigned char)'+');
        if (!(alpha || digit || punctuation)) return 0;
    }
    return 1;
}

static int text_is_valid(vhs_polyglot_text_v2 text, uint32_t max_bytes,
                         int allow_plus)
{
    if (text.reserved != 0u) return 0;
    return bytes_are_token(text.data, text.bytes, max_bytes, allow_plus);
}

static int language_is_supported(vhs_polyglot_text_v2 language)
{
    static const char *const supported[] = {
        "c11", "cpp17", "rust", "reaper", "pytyliki", "x86_64-asm",
        "python", "csharp", "typescript", "qml", "lua", "zig", "odin",
        "dart", "glsl", "ada", "spark"
    };
    size_t i;

    for (i = 0u; i < sizeof supported / sizeof supported[0]; ++i) {
        const size_t length = strlen(supported[i]);
        if (language.bytes == (uint32_t)length &&
            memcmp(language.data, supported[i], length) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Public identifier membership: this is metadata admission, not execution. */
int32_t vhs_polyglot_v2_language_supported(const char *language_id,
                                           uint32_t language_id_bytes)
{
    vhs_polyglot_text_v2 language;
    if (!bytes_are_token(language_id, language_id_bytes,
                         VHS_POLYGLOT_V2_MAX_LANGUAGE_ID, 0)) return 0;
    language.data = language_id;
    language.bytes = language_id_bytes;
    language.reserved = 0u;
    return language_is_supported(language) ? 1 : 0;
}

static uint64_t capabilities_required_by_effects(uint64_t effects)
{
    uint64_t required = 0u;

    if ((effects & VHS_POLYGLOT_V2_EFFECT_READ_STORAGE) != 0u)
        required |= VHS_POLYGLOT_V2_CAP_FILE_READ;
    if ((effects & VHS_POLYGLOT_V2_EFFECT_WRITE_STORAGE) != 0u)
        required |= VHS_POLYGLOT_V2_CAP_FILE_WRITE;
    if ((effects & VHS_POLYGLOT_V2_EFFECT_NETWORK) != 0u)
        required |= VHS_POLYGLOT_V2_CAP_NETWORK_CLIENT;
    if ((effects & VHS_POLYGLOT_V2_EFFECT_DEVICE_IO) != 0u)
        required |= VHS_POLYGLOT_V2_CAP_DEVICE_CONTROL;
    if ((effects & VHS_POLYGLOT_V2_EFFECT_PROCESS_SPAWN) != 0u)
        required |= VHS_POLYGLOT_V2_CAP_PROCESS_SPAWN;
    if ((effects & VHS_POLYGLOT_V2_EFFECT_UI_RENDER) != 0u)
        required |= VHS_POLYGLOT_V2_CAP_UI_RENDER;
    if ((effects & (VHS_POLYGLOT_V2_EFFECT_AUDIO_OUTPUT |
                    VHS_POLYGLOT_V2_EFFECT_AUDIO_CAPTURE)) != 0u)
        required |= VHS_POLYGLOT_V2_CAP_AUDIO;
    if ((effects & VHS_POLYGLOT_V2_EFFECT_SETTINGS_WRITE) != 0u)
        required |= VHS_POLYGLOT_V2_CAP_SETTINGS_WRITE;

    return required;
}

static vhs_polyglot_v2_status validate_policy(
    const vhs_polyglot_host_policy_v2 *policy)
{
    if (policy == NULL) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
    if (policy->struct_size < (uint32_t)sizeof(*policy))
        return VHS_POLYGLOT_V2_E_STRUCT_TOO_SMALL;
    if (policy->abi_major != VHS_POLYGLOT_V2_ABI_MAJOR ||
        policy->abi_minor > VHS_POLYGLOT_V2_ABI_MINOR)
        return VHS_POLYGLOT_V2_E_ABI_MISMATCH;
    if (policy->flags != 0u) return VHS_POLYGLOT_V2_E_UNKNOWN_FLAGS;
    if (policy->reserved[0] != 0u || policy->reserved[1] != 0u)
        return VHS_POLYGLOT_V2_E_RESERVED_NONZERO;
    if ((policy->granted_capabilities & ~VHS_POLYGLOT_V2_KNOWN_CAPABILITIES) != 0u ||
        (policy->allowed_effects & ~VHS_POLYGLOT_V2_KNOWN_EFFECTS) != 0u)
        return VHS_POLYGLOT_V2_E_INVALID_DESCRIPTOR;
    if (policy->max_memory_bytes == 0u ||
        policy->max_execution_budget_us == 0u)
        return VHS_POLYGLOT_V2_E_INVALID_DESCRIPTOR;
    return VHS_POLYGLOT_V2_OK;
}

static vhs_polyglot_v2_status validate_module(
    const vhs_polyglot_module_v2 *module,
    const vhs_polyglot_host_policy_v2 *policy)
{
    vhs_polyglot_v2_status status;

    if (module == NULL) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
    if (module->struct_size < (uint32_t)sizeof(*module))
        return VHS_POLYGLOT_V2_E_STRUCT_TOO_SMALL;
    if (module->abi_major != VHS_POLYGLOT_V2_ABI_MAJOR ||
        module->abi_minor > VHS_POLYGLOT_V2_ABI_MINOR ||
        module->abi_minor > policy->abi_minor)
        return VHS_POLYGLOT_V2_E_ABI_MISMATCH;
    if ((module->flags & ~VHS_POLYGLOT_V2_KNOWN_FLAGS) != 0u ||
        (module->flags & VHS_POLYGLOT_V2_FLAG_USER_MODE_ONLY) == 0u)
        return VHS_POLYGLOT_V2_E_UNKNOWN_FLAGS;
    if (module->reserved[0] != 0u || module->reserved[1] != 0u)
        return VHS_POLYGLOT_V2_E_RESERVED_NONZERO;

    if (!text_is_valid(module->module_id, VHS_POLYGLOT_V2_MAX_MODULE_ID, 0) ||
        !text_is_valid(module->module_version, VHS_POLYGLOT_V2_MAX_VERSION, 1) ||
        !text_is_valid(module->language_id, VHS_POLYGLOT_V2_MAX_LANGUAGE_ID, 0) ||
        !text_is_valid(module->language_version, VHS_POLYGLOT_V2_MAX_VERSION, 1))
        return VHS_POLYGLOT_V2_E_INVALID_TEXT;

    if (!language_is_supported(module->language_id))
        return VHS_POLYGLOT_V2_E_UNSUPPORTED_LANGUAGE;

    if ((module->required_capabilities & ~VHS_POLYGLOT_V2_KNOWN_CAPABILITIES) != 0u ||
        (module->declared_effects & ~VHS_POLYGLOT_V2_KNOWN_EFFECTS) != 0u)
        return VHS_POLYGLOT_V2_E_INVALID_DESCRIPTOR;

    if ((module->required_capabilities &
         capabilities_required_by_effects(module->declared_effects)) !=
        capabilities_required_by_effects(module->declared_effects))
        return VHS_POLYGLOT_V2_E_EFFECT_CAPABILITY_MISMATCH;

    if ((module->required_capabilities & ~policy->granted_capabilities) != 0u)
        return VHS_POLYGLOT_V2_E_CAPABILITY_DENIED;
    if ((module->declared_effects & ~policy->allowed_effects) != 0u)
        return VHS_POLYGLOT_V2_E_EFFECT_DENIED;

    if (module->memory_limit_bytes == 0u ||
        module->memory_limit_bytes > policy->max_memory_bytes)
        return VHS_POLYGLOT_V2_E_MEMORY_LIMIT;
    if (module->execution_budget_us == 0u ||
        module->execution_budget_us > policy->max_execution_budget_us)
        return VHS_POLYGLOT_V2_E_EXECUTION_LIMIT;

    status = VHS_POLYGLOT_V2_OK;
    return status;
}

uint32_t vhs_polyglot_v2_abi_major(void)
{
    return VHS_POLYGLOT_V2_ABI_MAJOR;
}

uint32_t vhs_polyglot_v2_abi_minor(void)
{
    return VHS_POLYGLOT_V2_ABI_MINOR;
}

vhs_polyglot_v2_status vhs_polyglot_v2_validate_and_negotiate(
    const vhs_polyglot_module_v2 *module,
    const vhs_polyglot_host_policy_v2 *policy,
    vhs_polyglot_negotiated_v2 *negotiated)
{
    vhs_polyglot_v2_status status;

    if (negotiated == NULL) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
    if (negotiated->struct_size < (uint32_t)sizeof(*negotiated))
        return VHS_POLYGLOT_V2_E_STRUCT_TOO_SMALL;

    memset((void *)negotiated, 0, sizeof(*negotiated));
    negotiated->struct_size = (uint32_t)sizeof(*negotiated);
    negotiated->abi_major = VHS_POLYGLOT_V2_ABI_MAJOR;
    negotiated->abi_minor = VHS_POLYGLOT_V2_ABI_MINOR;

    status = validate_policy(policy);
    if (status == VHS_POLYGLOT_V2_OK)
        status = validate_module(module, policy);

    negotiated->status = status;
    if (status != VHS_POLYGLOT_V2_OK) return status;

    negotiated->abi_minor = module->abi_minor;
    negotiated->admitted_capabilities = module->required_capabilities;
    negotiated->admitted_effects = module->declared_effects;
    negotiated->memory_limit_bytes = module->memory_limit_bytes;
    negotiated->execution_budget_us = module->execution_budget_us;
    return VHS_POLYGLOT_V2_OK;
}

const char *vhs_polyglot_v2_status_name(vhs_polyglot_v2_status status)
{
    switch (status) {
    case VHS_POLYGLOT_V2_OK: return "ok";
    case VHS_POLYGLOT_V2_E_NULL_ARGUMENT: return "null_argument";
    case VHS_POLYGLOT_V2_E_ABI_MISMATCH: return "abi_mismatch";
    case VHS_POLYGLOT_V2_E_STRUCT_TOO_SMALL: return "struct_too_small";
    case VHS_POLYGLOT_V2_E_INVALID_DESCRIPTOR: return "invalid_descriptor";
    case VHS_POLYGLOT_V2_E_INVALID_TEXT: return "invalid_text";
    case VHS_POLYGLOT_V2_E_UNSUPPORTED_LANGUAGE: return "unsupported_language";
    case VHS_POLYGLOT_V2_E_UNKNOWN_FLAGS: return "unknown_flags";
    case VHS_POLYGLOT_V2_E_RESERVED_NONZERO: return "reserved_nonzero";
    case VHS_POLYGLOT_V2_E_CAPABILITY_DENIED: return "capability_denied";
    case VHS_POLYGLOT_V2_E_EFFECT_DENIED: return "effect_denied";
    case VHS_POLYGLOT_V2_E_MEMORY_LIMIT: return "memory_limit";
    case VHS_POLYGLOT_V2_E_EXECUTION_LIMIT: return "execution_limit";
    case VHS_POLYGLOT_V2_E_DUPLICATE_MODULE: return "duplicate_module";
    case VHS_POLYGLOT_V2_E_REGISTRY_FULL: return "registry_full";
    case VHS_POLYGLOT_V2_E_NOT_FOUND: return "not_found";
    case VHS_POLYGLOT_V2_E_NOT_INITIALIZED: return "not_initialized";
    case VHS_POLYGLOT_V2_E_EFFECT_CAPABILITY_MISMATCH: return "effect_capability_mismatch";
    default: return "unknown_status";
    }
}

static int registry_is_ready(const vhs_polyglot_registry_v2 *registry)
{
    uint32_t i;
    uint32_t active = 0u;

    if (registry == NULL ||
        registry->struct_size < (uint32_t)sizeof(*registry) ||
        registry->initialized != VHS_POLYGLOT_V2_REGISTRY_MAGIC ||
        registry->abi_major != VHS_POLYGLOT_V2_ABI_MAJOR ||
        registry->records == NULL ||
        registry->capacity == 0u ||
        registry->capacity > VHS_POLYGLOT_V2_MAX_REGISTRY_ENTRIES ||
        registry->count > registry->capacity ||
        registry->reserved != 0u) {
        return 0;
    }

    for (i = 0u; i < registry->capacity; ++i) {
        const vhs_polyglot_record_v2 *record = &registry->records[i];
        if (record->struct_size == 0u) continue;
        if (record->struct_size < (uint32_t)sizeof(*record) ||
            record->abi_major != VHS_POLYGLOT_V2_ABI_MAJOR ||
            record->module_id[0] == '\0' ||
            record->module_version[0] == '\0' ||
            record->language_id[0] == '\0' ||
            record->language_version[0] == '\0' ||
            memchr(record->module_id, '\0', sizeof(record->module_id)) == NULL ||
            memchr(record->module_version, '\0', sizeof(record->module_version)) == NULL ||
            memchr(record->language_id, '\0', sizeof(record->language_id)) == NULL ||
            memchr(record->language_version, '\0', sizeof(record->language_version)) == NULL) {
            return 0;
        }
        ++active;
    }

    return active == registry->count;
}

static int record_matches(const vhs_polyglot_record_v2 *record,
                          const char *module_id, uint32_t module_id_bytes)
{
    const size_t stored = strlen(record->module_id);
    return stored == (size_t)module_id_bytes &&
           memcmp(record->module_id, module_id, stored) == 0;
}

vhs_polyglot_v2_status vhs_polyglot_v2_registry_init(
    vhs_polyglot_registry_v2 *registry,
    vhs_polyglot_record_v2 *storage,
    uint32_t capacity,
    const vhs_polyglot_host_policy_v2 *policy)
{
    vhs_polyglot_v2_status status;

    if (registry == NULL || storage == NULL)
        return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
    if (registry->struct_size < (uint32_t)sizeof(*registry))
        return VHS_POLYGLOT_V2_E_STRUCT_TOO_SMALL;
    if (capacity == 0u || capacity > VHS_POLYGLOT_V2_MAX_REGISTRY_ENTRIES)
        return VHS_POLYGLOT_V2_E_INVALID_DESCRIPTOR;

    status = validate_policy(policy);
    if (status != VHS_POLYGLOT_V2_OK) return status;

    memset(storage, 0, sizeof(*storage) * (size_t)capacity);
    memset(registry, 0, sizeof(*registry));
    registry->struct_size = (uint32_t)sizeof(*registry);
    registry->abi_major = VHS_POLYGLOT_V2_ABI_MAJOR;
    registry->capacity = capacity;
    registry->records = storage;
    registry->policy = *policy;
    registry->initialized = VHS_POLYGLOT_V2_REGISTRY_MAGIC;
    return VHS_POLYGLOT_V2_OK;
}

vhs_polyglot_v2_status vhs_polyglot_v2_registry_register(
    vhs_polyglot_registry_v2 *registry,
    const vhs_polyglot_module_v2 *module)
{
    vhs_polyglot_negotiated_v2 negotiated;
    vhs_polyglot_v2_status status;
    uint32_t i;
    uint32_t free_index = UINT32_MAX;
    vhs_polyglot_record_v2 *record;

    if (!registry_is_ready(registry)) return VHS_POLYGLOT_V2_E_NOT_INITIALIZED;

    memset(&negotiated, 0, sizeof negotiated);
    negotiated.struct_size = (uint32_t)sizeof negotiated;
    status = vhs_polyglot_v2_validate_and_negotiate(
        module, &registry->policy, &negotiated);
    if (status != VHS_POLYGLOT_V2_OK) return status;

    for (i = 0u; i < registry->capacity; ++i) {
        if (registry->records[i].struct_size == 0u) {
            if (free_index == UINT32_MAX) free_index = i;
        } else if (record_matches(&registry->records[i],
                                  module->module_id.data,
                                  module->module_id.bytes)) {
            return VHS_POLYGLOT_V2_E_DUPLICATE_MODULE;
        }
    }
    if (free_index == UINT32_MAX) return VHS_POLYGLOT_V2_E_REGISTRY_FULL;

    record = &registry->records[free_index];
    memset(record, 0, sizeof(*record));
    record->struct_size = (uint32_t)sizeof(*record);
    record->abi_major = VHS_POLYGLOT_V2_ABI_MAJOR;
    record->abi_minor = negotiated.abi_minor;
    record->flags = module->flags;
    record->admitted_capabilities = negotiated.admitted_capabilities;
    record->admitted_effects = negotiated.admitted_effects;
    record->memory_limit_bytes = negotiated.memory_limit_bytes;
    record->execution_budget_us = negotiated.execution_budget_us;

    memcpy(record->module_id, module->module_id.data, module->module_id.bytes);
    memcpy(record->module_version, module->module_version.data, module->module_version.bytes);
    memcpy(record->language_id, module->language_id.data, module->language_id.bytes);
    memcpy(record->language_version, module->language_version.data, module->language_version.bytes);
    ++registry->count;
    return VHS_POLYGLOT_V2_OK;
}

vhs_polyglot_v2_status vhs_polyglot_v2_registry_find(
    const vhs_polyglot_registry_v2 *registry,
    const char *module_id,
    uint32_t module_id_bytes,
    vhs_polyglot_record_v2 *record)
{
    uint32_t i;

    if (!registry_is_ready(registry)) return VHS_POLYGLOT_V2_E_NOT_INITIALIZED;
    if (module_id == NULL || record == NULL)
        return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
    if (record->struct_size < (uint32_t)sizeof(*record))
        return VHS_POLYGLOT_V2_E_STRUCT_TOO_SMALL;
    if (!bytes_are_token(module_id, module_id_bytes,
                         VHS_POLYGLOT_V2_MAX_MODULE_ID, 0))
        return VHS_POLYGLOT_V2_E_INVALID_TEXT;

    for (i = 0u; i < registry->capacity; ++i) {
        if (registry->records[i].struct_size != 0u &&
            record_matches(&registry->records[i], module_id, module_id_bytes)) {
            *record = registry->records[i];
            return VHS_POLYGLOT_V2_OK;
        }
    }
    return VHS_POLYGLOT_V2_E_NOT_FOUND;
}

vhs_polyglot_v2_status vhs_polyglot_v2_registry_unregister(
    vhs_polyglot_registry_v2 *registry,
    const char *module_id,
    uint32_t module_id_bytes)
{
    uint32_t i;

    if (!registry_is_ready(registry)) return VHS_POLYGLOT_V2_E_NOT_INITIALIZED;
    if (module_id == NULL) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
    if (!bytes_are_token(module_id, module_id_bytes,
                         VHS_POLYGLOT_V2_MAX_MODULE_ID, 0))
        return VHS_POLYGLOT_V2_E_INVALID_TEXT;

    for (i = 0u; i < registry->capacity; ++i) {
        if (registry->records[i].struct_size != 0u &&
            record_matches(&registry->records[i], module_id, module_id_bytes)) {
            memset(&registry->records[i], 0, sizeof(registry->records[i]));
            --registry->count;
            return VHS_POLYGLOT_V2_OK;
        }
    }
    return VHS_POLYGLOT_V2_E_NOT_FOUND;
}

uint32_t vhs_polyglot_v2_registry_count(
    const vhs_polyglot_registry_v2 *registry)
{
    return registry_is_ready(registry) ? registry->count : 0u;
}

vhs_polyglot_v2_status vhs_polyglot_v2_registry_get_at(
    const vhs_polyglot_registry_v2 *registry,
    uint32_t ordinal,
    vhs_polyglot_record_v2 *record)
{
    uint32_t i;
    uint32_t seen = 0u;

    if (!registry_is_ready(registry)) return VHS_POLYGLOT_V2_E_NOT_INITIALIZED;
    if (record == NULL) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;
    if (record->struct_size < (uint32_t)sizeof(*record))
        return VHS_POLYGLOT_V2_E_STRUCT_TOO_SMALL;

    for (i = 0u; i < registry->capacity; ++i) {
        if (registry->records[i].struct_size == 0u) continue;
        if (seen == ordinal) {
            *record = registry->records[i];
            return VHS_POLYGLOT_V2_OK;
        }
        ++seen;
    }
    return VHS_POLYGLOT_V2_E_NOT_FOUND;
}

vhs_polyglot_v2_status vhs_polyglot_v2_registry_apply_policy(
    vhs_polyglot_registry_v2 *registry,
    const vhs_polyglot_host_policy_v2 *policy,
    uint32_t *removed_count)
{
    vhs_polyglot_v2_status status;
    uint32_t removed = 0u;
    uint32_t i;

    if (!registry_is_ready(registry)) return VHS_POLYGLOT_V2_E_NOT_INITIALIZED;
    if (removed_count == NULL) return VHS_POLYGLOT_V2_E_NULL_ARGUMENT;

    status = validate_policy(policy);
    if (status != VHS_POLYGLOT_V2_OK) return status;

    for (i = 0u; i < registry->capacity; ++i) {
        const vhs_polyglot_record_v2 *record = &registry->records[i];
        const int denied_capability =
            (record->admitted_capabilities & ~policy->granted_capabilities) != 0u;
        const int denied_effect =
            (record->admitted_effects & ~policy->allowed_effects) != 0u;
        const int over_memory = record->memory_limit_bytes > policy->max_memory_bytes;
        const int over_budget =
            record->execution_budget_us > policy->max_execution_budget_us;

        if (record->struct_size == 0u) continue;
        if (denied_capability || denied_effect || over_memory || over_budget) {
            memset(&registry->records[i], 0, sizeof(registry->records[i]));
            --registry->count;
            ++removed;
        }
    }

    registry->policy = *policy;
    *removed_count = removed;
    return VHS_POLYGLOT_V2_OK;
}

void vhs_polyglot_v2_registry_clear(vhs_polyglot_registry_v2 *registry)
{
    if (!registry_is_ready(registry)) return;
    memset(registry->records, 0,
           sizeof(*registry->records) * (size_t)registry->capacity);
    registry->count = 0u;
}
