#ifndef DUCK_PLATFORM_ABI_H
#define DUCK_PLATFORM_ABI_H

#include <stdint.h>

#if defined(_WIN32) && defined(VHS_POLYGLOT_BUILD)
#  define DUCK_PLATFORM_API __declspec(dllexport)
#elif defined(_WIN32)
#  define DUCK_PLATFORM_API __declspec(dllimport)
#elif defined(__GNUC__) || defined(__clang__)
#  define DUCK_PLATFORM_API __attribute__((visibility("default")))
#else
#  define DUCK_PLATFORM_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_PLATFORM_ABI_VERSION 2u
#define DUCK_PLATFORM_MODULE_ID_MAX 128u
#define DUCK_PLATFORM_MODULE_VERSION_MAX 64u
#define DUCK_PLATFORM_EVENT_PAYLOAD_MAX (1024u * 1024u)
#define DUCK_PLATFORM_BUFFER_MAX (64u * 1024u * 1024u)

#define DUCK_PLATFORM_MODULE_HOSTED       (1u << 0u)
#define DUCK_PLATFORM_MODULE_FREESTANDING (1u << 1u)
#define DUCK_PLATFORM_MODULE_KNOWN_FLAGS  \
    (DUCK_PLATFORM_MODULE_HOSTED | DUCK_PLATFORM_MODULE_FREESTANDING)

typedef int32_t duck_platform_status;
enum {
    DUCK_PLATFORM_OK = 0,
    DUCK_PLATFORM_E_NULL_ARGUMENT = 1,
    DUCK_PLATFORM_E_ABI_MISMATCH = 2,
    DUCK_PLATFORM_E_STRUCT_TOO_SMALL = 3,
    DUCK_PLATFORM_E_INVALID_MODULE_ID = 4,
    DUCK_PLATFORM_E_INVALID_MODULE_VERSION = 5,
    DUCK_PLATFORM_E_INVALID_FLAGS = 6,
    DUCK_PLATFORM_E_CAPABILITY_DENIED = 7,
    DUCK_PLATFORM_E_INVALID_BUFFER = 8,
    DUCK_PLATFORM_E_LIMIT_EXCEEDED = 9,
    DUCK_PLATFORM_E_INVALID_EVENT = 10
};

typedef enum duck_platform_event_kind {
    DUCK_PLATFORM_EVENT_DEVICE = 1,
    DUCK_PLATFORM_EVENT_DISPLAY = 2,
    DUCK_PLATFORM_EVENT_INPUT = 3,
    DUCK_PLATFORM_EVENT_WINDOW = 4,
    DUCK_PLATFORM_EVENT_SERVICE = 5
} duck_platform_event_kind;

/*
 * Versioned module descriptor. Strings are bounded, length-prefixed ASCII byte spans (a UTF-8 subset);
 * the ABI never scans beyond the supplied lengths. The memory is borrowed
 * only for the duration of the call. Required and optional capability masks
 * must be disjoint.
 */
typedef struct duck_platform_module_v2 {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *module_id_utf8;
    uint32_t module_id_bytes;
    const char *module_version_utf8;
    uint32_t module_version_bytes;
    uint64_t required_capabilities;
    uint64_t optional_capabilities;
    uint32_t flags;
    uint32_t reserved;
} duck_platform_module_v2;

/* A borrowed byte span. No allocation or ownership transfer occurs here. */
typedef struct duck_platform_buffer_v2 {
    uint32_t abi_version;
    uint32_t struct_size;
    const uint8_t *data;
    uint64_t size_bytes;
    uint64_t capacity_bytes;
    uint32_t flags;
    uint32_t reserved;
} duck_platform_buffer_v2;

/* A bounded, language-neutral event envelope for user-space IPC adapters. */
typedef struct duck_platform_event_v2 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t kind;
    uint32_t flags;
    uint64_t sequence;
    uint64_t timestamp_ns;
    uint64_t actor_id;
    uint64_t object_id;
    const uint8_t *payload;
    uint32_t payload_bytes;
    uint32_t reserved;
} duck_platform_event_v2;

DUCK_PLATFORM_API uint32_t duck_platform_abi_version(void);
DUCK_PLATFORM_API duck_platform_status duck_platform_validate_module_v2(
    const duck_platform_module_v2 *module);
DUCK_PLATFORM_API duck_platform_status duck_platform_authorize_module_v2(
    const duck_platform_module_v2 *module, uint64_t granted_capabilities,
    uint64_t *enabled_optional_capabilities);
DUCK_PLATFORM_API duck_platform_status duck_platform_validate_buffer_v2(
    const duck_platform_buffer_v2 *buffer, uint64_t maximum_bytes);
DUCK_PLATFORM_API duck_platform_status duck_platform_validate_event_v2(
    const duck_platform_event_v2 *event);
DUCK_PLATFORM_API const char *duck_platform_status_name(duck_platform_status status);

#ifdef __cplusplus
}
#endif

#endif
