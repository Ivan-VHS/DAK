#include "duck_platform_abi.h"

#include <stddef.h>

static int ascii_module_id_valid(const char *value, uint32_t length)
{
    uint32_t index;

    if (value == NULL || length == 0u || length > DUCK_PLATFORM_MODULE_ID_MAX) {
        return 0;
    }
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        const int alpha = (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
                          (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z');
        const int digit = ch >= (unsigned char)'0' && ch <= (unsigned char)'9';
        if (!(alpha || digit || ch == (unsigned char)'.' ||
              ch == (unsigned char)'_' || ch == (unsigned char)'-')) {
            return 0;
        }
        if (index == 0u && !alpha && !digit) {
            return 0;
        }
    }
    return 1;
}

static int ascii_version_valid(const char *value, uint32_t length)
{
    uint32_t index;

    if (value == NULL || length == 0u || length > DUCK_PLATFORM_MODULE_VERSION_MAX) {
        return 0;
    }
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        const int alpha = (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
                          (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z');
        const int digit = ch >= (unsigned char)'0' && ch <= (unsigned char)'9';
        if (!(alpha || digit || ch == (unsigned char)'.' ||
              ch == (unsigned char)'-' || ch == (unsigned char)'+' )) {
            return 0;
        }
    }
    return 1;
}

uint32_t duck_platform_abi_version(void)
{
    return DUCK_PLATFORM_ABI_VERSION;
}

duck_platform_status duck_platform_validate_module_v2(
    const duck_platform_module_v2 *module)
{
    if (module == NULL) {
        return DUCK_PLATFORM_E_NULL_ARGUMENT;
    }
    if (module->struct_size < (uint32_t)sizeof(*module)) {
        return DUCK_PLATFORM_E_STRUCT_TOO_SMALL;
    }
    if (module->abi_version != DUCK_PLATFORM_ABI_VERSION) {
        return DUCK_PLATFORM_E_ABI_MISMATCH;
    }
    if (!ascii_module_id_valid(module->module_id_utf8, module->module_id_bytes)) {
        return DUCK_PLATFORM_E_INVALID_MODULE_ID;
    }
    if (!ascii_version_valid(module->module_version_utf8, module->module_version_bytes)) {
        return DUCK_PLATFORM_E_INVALID_MODULE_VERSION;
    }
    if ((module->flags & ~DUCK_PLATFORM_MODULE_KNOWN_FLAGS) != 0u ||
        module->reserved != 0u ||
        (module->flags & DUCK_PLATFORM_MODULE_KNOWN_FLAGS) ==
            DUCK_PLATFORM_MODULE_KNOWN_FLAGS) {
        return DUCK_PLATFORM_E_INVALID_FLAGS;
    }
    if ((module->required_capabilities & module->optional_capabilities) != 0u) {
        return DUCK_PLATFORM_E_INVALID_FLAGS;
    }
    return DUCK_PLATFORM_OK;
}

duck_platform_status duck_platform_authorize_module_v2(
    const duck_platform_module_v2 *module, uint64_t granted_capabilities,
    uint64_t *enabled_optional_capabilities)
{
    duck_platform_status status;

    if (enabled_optional_capabilities == NULL) {
        return DUCK_PLATFORM_E_NULL_ARGUMENT;
    }
    *enabled_optional_capabilities = 0u;
    status = duck_platform_validate_module_v2(module);
    if (status != DUCK_PLATFORM_OK) {
        return status;
    }
    if ((module->required_capabilities & ~granted_capabilities) != 0u) {
        return DUCK_PLATFORM_E_CAPABILITY_DENIED;
    }
    *enabled_optional_capabilities =
        module->optional_capabilities & granted_capabilities;
    return DUCK_PLATFORM_OK;
}

duck_platform_status duck_platform_validate_buffer_v2(
    const duck_platform_buffer_v2 *buffer, uint64_t maximum_bytes)
{
    uint64_t effective_limit = maximum_bytes;

    if (buffer == NULL) {
        return DUCK_PLATFORM_E_NULL_ARGUMENT;
    }
    if (buffer->struct_size < (uint32_t)sizeof(*buffer)) {
        return DUCK_PLATFORM_E_STRUCT_TOO_SMALL;
    }
    if (buffer->abi_version != DUCK_PLATFORM_ABI_VERSION) {
        return DUCK_PLATFORM_E_ABI_MISMATCH;
    }
    if (buffer->reserved != 0u || buffer->flags != 0u ||
        buffer->size_bytes > buffer->capacity_bytes ||
        (buffer->capacity_bytes != 0u && buffer->data == NULL)) {
        return DUCK_PLATFORM_E_INVALID_BUFFER;
    }
    if (effective_limit == 0u || effective_limit > DUCK_PLATFORM_BUFFER_MAX) {
        effective_limit = DUCK_PLATFORM_BUFFER_MAX;
    }
    if (buffer->size_bytes > effective_limit || buffer->capacity_bytes > effective_limit) {
        return DUCK_PLATFORM_E_LIMIT_EXCEEDED;
    }
    return DUCK_PLATFORM_OK;
}

duck_platform_status duck_platform_validate_event_v2(
    const duck_platform_event_v2 *event)
{
    if (event == NULL) {
        return DUCK_PLATFORM_E_NULL_ARGUMENT;
    }
    if (event->struct_size < (uint32_t)sizeof(*event)) {
        return DUCK_PLATFORM_E_STRUCT_TOO_SMALL;
    }
    if (event->abi_version != DUCK_PLATFORM_ABI_VERSION) {
        return DUCK_PLATFORM_E_ABI_MISMATCH;
    }
    if (event->kind < (uint32_t)DUCK_PLATFORM_EVENT_DEVICE ||
        event->kind > (uint32_t)DUCK_PLATFORM_EVENT_SERVICE ||
        event->sequence == 0u || event->timestamp_ns == 0u ||
        event->flags != 0u || event->reserved != 0u ||
        (event->payload_bytes != 0u && event->payload == NULL)) {
        return DUCK_PLATFORM_E_INVALID_EVENT;
    }
    if (event->payload_bytes > DUCK_PLATFORM_EVENT_PAYLOAD_MAX) {
        return DUCK_PLATFORM_E_LIMIT_EXCEEDED;
    }
    return DUCK_PLATFORM_OK;
}

const char *duck_platform_status_name(duck_platform_status status)
{
    switch (status) {
    case DUCK_PLATFORM_OK: return "ok";
    case DUCK_PLATFORM_E_NULL_ARGUMENT: return "null_argument";
    case DUCK_PLATFORM_E_ABI_MISMATCH: return "abi_mismatch";
    case DUCK_PLATFORM_E_STRUCT_TOO_SMALL: return "struct_too_small";
    case DUCK_PLATFORM_E_INVALID_MODULE_ID: return "invalid_module_id";
    case DUCK_PLATFORM_E_INVALID_MODULE_VERSION: return "invalid_module_version";
    case DUCK_PLATFORM_E_INVALID_FLAGS: return "invalid_flags";
    case DUCK_PLATFORM_E_CAPABILITY_DENIED: return "capability_denied";
    case DUCK_PLATFORM_E_INVALID_BUFFER: return "invalid_buffer";
    case DUCK_PLATFORM_E_LIMIT_EXCEEDED: return "limit_exceeded";
    case DUCK_PLATFORM_E_INVALID_EVENT: return "invalid_event";
    default: return "unknown_status";
    }
}
