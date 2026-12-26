#ifndef VHS_POLYGLOT_V2_H
#define VHS_POLYGLOT_V2_H

#include "vhs_polyglot.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * VHS Polyglot ABI v2 is a user-space admission contract. It is not DABI64,
 * a kernel module ABI, a dynamic loader, or permission to execute a module.
 * All strings are borrowed for the duration of the call and use explicit
 * byte lengths. No allocator or language runtime crosses this boundary.
 */
#define VHS_POLYGLOT_V2_ABI_MAJOR 2u
#define VHS_POLYGLOT_V2_ABI_MINOR 0u

#define VHS_POLYGLOT_V2_MAX_MODULE_ID 96u
#define VHS_POLYGLOT_V2_MAX_VERSION 48u
#define VHS_POLYGLOT_V2_MAX_LANGUAGE_ID 32u
#define VHS_POLYGLOT_V2_MAX_REGISTRY_ENTRIES 64u

#define VHS_POLYGLOT_V2_FLAG_USER_MODE_ONLY (UINT32_C(1) << 0)
#define VHS_POLYGLOT_V2_FLAG_RESTARTABLE    (UINT32_C(1) << 1)
#define VHS_POLYGLOT_V2_FLAG_DETERMINISTIC  (UINT32_C(1) << 2)
#define VHS_POLYGLOT_V2_KNOWN_FLAGS \
    (VHS_POLYGLOT_V2_FLAG_USER_MODE_ONLY | \
     VHS_POLYGLOT_V2_FLAG_RESTARTABLE | \
     VHS_POLYGLOT_V2_FLAG_DETERMINISTIC)

#define VHS_POLYGLOT_V2_CAP_FILE_READ         (UINT64_C(1) << 0)
#define VHS_POLYGLOT_V2_CAP_FILE_WRITE        (UINT64_C(1) << 1)
#define VHS_POLYGLOT_V2_CAP_UI_RENDER         (UINT64_C(1) << 2)
#define VHS_POLYGLOT_V2_CAP_NETWORK_CLIENT    (UINT64_C(1) << 3)
#define VHS_POLYGLOT_V2_CAP_DEVICE_DISCOVERY  (UINT64_C(1) << 4)
#define VHS_POLYGLOT_V2_CAP_DEVICE_CONTROL    (UINT64_C(1) << 5)
#define VHS_POLYGLOT_V2_CAP_PROCESS_SPAWN     (UINT64_C(1) << 6)
#define VHS_POLYGLOT_V2_CAP_AUDIO             (UINT64_C(1) << 7)
#define VHS_POLYGLOT_V2_CAP_SETTINGS_WRITE    (UINT64_C(1) << 8)
#define VHS_POLYGLOT_V2_KNOWN_CAPABILITIES \
    (VHS_POLYGLOT_V2_CAP_FILE_READ | VHS_POLYGLOT_V2_CAP_FILE_WRITE | \
     VHS_POLYGLOT_V2_CAP_UI_RENDER | VHS_POLYGLOT_V2_CAP_NETWORK_CLIENT | \
     VHS_POLYGLOT_V2_CAP_DEVICE_DISCOVERY | VHS_POLYGLOT_V2_CAP_DEVICE_CONTROL | \
     VHS_POLYGLOT_V2_CAP_PROCESS_SPAWN | VHS_POLYGLOT_V2_CAP_AUDIO | \
     VHS_POLYGLOT_V2_CAP_SETTINGS_WRITE)

#define VHS_POLYGLOT_V2_EFFECT_READ_STORAGE    (UINT64_C(1) << 0)
#define VHS_POLYGLOT_V2_EFFECT_WRITE_STORAGE   (UINT64_C(1) << 1)
#define VHS_POLYGLOT_V2_EFFECT_NETWORK         (UINT64_C(1) << 2)
#define VHS_POLYGLOT_V2_EFFECT_DEVICE_IO       (UINT64_C(1) << 3)
#define VHS_POLYGLOT_V2_EFFECT_PROCESS_SPAWN   (UINT64_C(1) << 4)
#define VHS_POLYGLOT_V2_EFFECT_UI_RENDER       (UINT64_C(1) << 5)
#define VHS_POLYGLOT_V2_EFFECT_AUDIO_OUTPUT    (UINT64_C(1) << 6)
#define VHS_POLYGLOT_V2_EFFECT_AUDIO_CAPTURE   (UINT64_C(1) << 7)
#define VHS_POLYGLOT_V2_EFFECT_SETTINGS_WRITE  (UINT64_C(1) << 8)
#define VHS_POLYGLOT_V2_KNOWN_EFFECTS \
    (VHS_POLYGLOT_V2_EFFECT_READ_STORAGE | VHS_POLYGLOT_V2_EFFECT_WRITE_STORAGE | \
     VHS_POLYGLOT_V2_EFFECT_NETWORK | VHS_POLYGLOT_V2_EFFECT_DEVICE_IO | \
     VHS_POLYGLOT_V2_EFFECT_PROCESS_SPAWN | VHS_POLYGLOT_V2_EFFECT_UI_RENDER | \
     VHS_POLYGLOT_V2_EFFECT_AUDIO_OUTPUT | VHS_POLYGLOT_V2_EFFECT_AUDIO_CAPTURE | \
     VHS_POLYGLOT_V2_EFFECT_SETTINGS_WRITE)

typedef int32_t vhs_polyglot_v2_status;

enum {
    VHS_POLYGLOT_V2_OK = 0,
    VHS_POLYGLOT_V2_E_NULL_ARGUMENT = 1,
    VHS_POLYGLOT_V2_E_ABI_MISMATCH = 2,
    VHS_POLYGLOT_V2_E_STRUCT_TOO_SMALL = 3,
    VHS_POLYGLOT_V2_E_INVALID_DESCRIPTOR = 4,
    VHS_POLYGLOT_V2_E_INVALID_TEXT = 5,
    VHS_POLYGLOT_V2_E_UNSUPPORTED_LANGUAGE = 6,
    VHS_POLYGLOT_V2_E_UNKNOWN_FLAGS = 7,
    VHS_POLYGLOT_V2_E_RESERVED_NONZERO = 8,
    VHS_POLYGLOT_V2_E_CAPABILITY_DENIED = 9,
    VHS_POLYGLOT_V2_E_EFFECT_DENIED = 10,
    VHS_POLYGLOT_V2_E_MEMORY_LIMIT = 11,
    VHS_POLYGLOT_V2_E_EXECUTION_LIMIT = 12,
    VHS_POLYGLOT_V2_E_DUPLICATE_MODULE = 13,
    VHS_POLYGLOT_V2_E_REGISTRY_FULL = 14,
    VHS_POLYGLOT_V2_E_NOT_FOUND = 15,
    VHS_POLYGLOT_V2_E_NOT_INITIALIZED = 16,
    VHS_POLYGLOT_V2_E_EFFECT_CAPABILITY_MISMATCH = 17
};

typedef struct vhs_polyglot_text_v2 {
    const char *data;
    uint32_t bytes;
    uint32_t reserved;
} vhs_polyglot_text_v2;

typedef struct vhs_polyglot_module_v2 {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    uint32_t flags;
    vhs_polyglot_text_v2 module_id;
    vhs_polyglot_text_v2 module_version;
    vhs_polyglot_text_v2 language_id;
    vhs_polyglot_text_v2 language_version;
    uint64_t required_capabilities;
    uint64_t declared_effects;
    uint64_t memory_limit_bytes;
    uint64_t execution_budget_us;
    uint64_t reserved[2];
} vhs_polyglot_module_v2;

typedef struct vhs_polyglot_host_policy_v2 {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    uint32_t flags;
    uint64_t granted_capabilities;
    uint64_t allowed_effects;
    uint64_t max_memory_bytes;
    uint64_t max_execution_budget_us;
    uint64_t reserved[2];
} vhs_polyglot_host_policy_v2;

typedef struct vhs_polyglot_negotiated_v2 {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    vhs_polyglot_v2_status status;
    uint64_t admitted_capabilities;
    uint64_t admitted_effects;
    uint64_t memory_limit_bytes;
    uint64_t execution_budget_us;
} vhs_polyglot_negotiated_v2;

/*
 * Registry records own bounded copies of all text. They never retain pointers
 * supplied by a caller. Registry storage is provided by the host; no malloc
 * is used. The host must serialize registry operations.
 */
typedef struct vhs_polyglot_record_v2 {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t abi_minor;
    uint32_t flags;
    uint64_t admitted_capabilities;
    uint64_t admitted_effects;
    uint64_t memory_limit_bytes;
    uint64_t execution_budget_us;
    char module_id[VHS_POLYGLOT_V2_MAX_MODULE_ID + 1u];
    char module_version[VHS_POLYGLOT_V2_MAX_VERSION + 1u];
    char language_id[VHS_POLYGLOT_V2_MAX_LANGUAGE_ID + 1u];
    char language_version[VHS_POLYGLOT_V2_MAX_VERSION + 1u];
} vhs_polyglot_record_v2;

typedef struct vhs_polyglot_registry_v2 {
    uint32_t struct_size;
    uint32_t abi_major;
    uint32_t capacity;
    uint32_t count;
    uint32_t initialized;
    uint32_t reserved;
    vhs_polyglot_record_v2 *records;
    vhs_polyglot_host_policy_v2 policy;
} vhs_polyglot_registry_v2;

/* Identifier membership only; this does not grant execution or kernel privilege. */
VHS_POLYGLOT_API int32_t vhs_polyglot_v2_language_supported(
    const char *language_id, uint32_t language_id_bytes);
VHS_POLYGLOT_API uint32_t vhs_polyglot_v2_abi_major(void);
VHS_POLYGLOT_API uint32_t vhs_polyglot_v2_abi_minor(void);
VHS_POLYGLOT_API vhs_polyglot_v2_status vhs_polyglot_v2_validate_and_negotiate(
    const vhs_polyglot_module_v2 *module,
    const vhs_polyglot_host_policy_v2 *policy,
    vhs_polyglot_negotiated_v2 *negotiated);
VHS_POLYGLOT_API const char *vhs_polyglot_v2_status_name(vhs_polyglot_v2_status status);

/* Set registry->struct_size = sizeof(*registry) before the first init call. */
VHS_POLYGLOT_API vhs_polyglot_v2_status vhs_polyglot_v2_registry_init(
    vhs_polyglot_registry_v2 *registry,
    vhs_polyglot_record_v2 *storage,
    uint32_t capacity,
    const vhs_polyglot_host_policy_v2 *policy);
VHS_POLYGLOT_API vhs_polyglot_v2_status vhs_polyglot_v2_registry_register(
    vhs_polyglot_registry_v2 *registry,
    const vhs_polyglot_module_v2 *module);
VHS_POLYGLOT_API vhs_polyglot_v2_status vhs_polyglot_v2_registry_find(
    const vhs_polyglot_registry_v2 *registry,
    const char *module_id,
    uint32_t module_id_bytes,
    vhs_polyglot_record_v2 *record);
VHS_POLYGLOT_API vhs_polyglot_v2_status vhs_polyglot_v2_registry_unregister(
    vhs_polyglot_registry_v2 *registry,
    const char *module_id,
    uint32_t module_id_bytes);
VHS_POLYGLOT_API vhs_polyglot_v2_status vhs_polyglot_v2_registry_get_at(
    const vhs_polyglot_registry_v2 *registry,
    uint32_t ordinal,
    vhs_polyglot_record_v2 *record);
/*
 * Reconciles admission metadata with a stricter or changed host policy.
 * Entries outside the new capability/effect/resource envelope are removed
 * from the registry. This does not stop or unload a running module; the host
 * lifecycle manager must perform those actions separately.
 */
VHS_POLYGLOT_API vhs_polyglot_v2_status vhs_polyglot_v2_registry_apply_policy(
    vhs_polyglot_registry_v2 *registry,
    const vhs_polyglot_host_policy_v2 *policy,
    uint32_t *removed_count);
VHS_POLYGLOT_API uint32_t vhs_polyglot_v2_registry_count(
    const vhs_polyglot_registry_v2 *registry);
VHS_POLYGLOT_API void vhs_polyglot_v2_registry_clear(
    vhs_polyglot_registry_v2 *registry);

#ifdef __cplusplus
}
#endif

#endif
