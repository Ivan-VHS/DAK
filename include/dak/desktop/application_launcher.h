#ifndef DAK_APPLICATION_LAUNCHER_H
#define DAK_APPLICATION_LAUNCHER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_APP_LAUNCHER_ABI 1u
#define DAK_APP_MAX_REGISTERED 64u
#define DAK_APP_ID_BYTES 48u
#define DAK_APP_NAME_BYTES 96u
#define DAK_APP_ENTRY_BYTES 192u
#define DAK_APP_MAX_MANIFEST_BYTES 65536u
#define DAK_APP_MAX_SIGNATURE_BYTES 4096u

typedef enum dak_app_status {
    DAK_APP_OK = 0,
    DAK_APP_INVALID_ARGUMENT = 1,
    DAK_APP_INVALID_DESCRIPTOR = 2,
    DAK_APP_NOT_FOUND = 3,
    DAK_APP_ALREADY_REGISTERED = 4,
    DAK_APP_CAPACITY = 5,
    DAK_APP_SIGNATURE_REJECTED = 6,
    DAK_APP_ABI_UNSUPPORTED = 7,
    DAK_APP_PERMISSION_DENIED = 8,
    DAK_APP_USER_APPROVAL_REQUIRED = 9,
    DAK_APP_CAPABILITY_MISMATCH = 10,
    DAK_APP_SPAWN_FAILED = 11,
    DAK_APP_OVERFLOW = 12
} dak_app_status;

typedef struct dak_app_descriptor_v1 {
    uint32_t struct_size;
    uint32_t version;
    char app_id[DAK_APP_ID_BYTES];
    char display_name[DAK_APP_NAME_BYTES];
    char entry_path[DAK_APP_ENTRY_BYTES];
    uint32_t app_version;
    uint32_t required_abi_version;
    uint64_t required_capabilities;
    uint64_t maximum_image_bytes;
    uint8_t manifest_digest[32];
} dak_app_descriptor_v1;

typedef dak_app_status (*dak_app_verify_signature_fn)(
    void *context,
    const dak_app_descriptor_v1 *descriptor,
    const uint8_t *canonical_manifest,
    size_t manifest_bytes,
    const uint8_t *signature,
    size_t signature_bytes
);

typedef dak_app_status (*dak_app_authorize_fn)(
    void *context,
    uint32_t caller_process,
    const dak_app_descriptor_v1 *descriptor,
    uint64_t granted_capabilities,
    bool user_approved
);

typedef dak_app_status (*dak_app_spawn_fn)(
    void *context,
    uint32_t caller_process,
    const dak_app_descriptor_v1 *descriptor,
    uint64_t granted_capabilities,
    uint32_t *new_process_id
);

typedef struct dak_app_launcher_ops_v1 {
    uint32_t struct_size;
    uint32_t version;
    dak_app_verify_signature_fn verify_signature;
    dak_app_authorize_fn authorize;
    dak_app_spawn_fn spawn;
} dak_app_launcher_ops_v1;

typedef struct dak_registered_app_v1 {
    dak_app_descriptor_v1 descriptor;
    uint32_t generation;
    bool occupied;
    bool signature_verified;
} dak_registered_app_v1;

typedef struct dak_app_launcher {
    dak_app_launcher_ops_v1 operations;
    void *context;
    dak_registered_app_v1 applications[DAK_APP_MAX_REGISTERED];
    uint32_t count;
    uint32_t next_generation;
    uint32_t native_abi_version;
    bool initialized;
} dak_app_launcher;

dak_app_status dak_app_launcher_init(
    dak_app_launcher *launcher,
    uint32_t native_abi_version,
    const dak_app_launcher_ops_v1 *operations,
    void *context
);

dak_app_status dak_app_launcher_register(
    dak_app_launcher *launcher,
    uint32_t registrar_process,
    const dak_app_descriptor_v1 *descriptor,
    const uint8_t *canonical_manifest,
    size_t manifest_bytes,
    const uint8_t *signature,
    size_t signature_bytes
);

dak_app_status dak_app_launcher_unregister(
    dak_app_launcher *launcher,
    uint32_t caller_process,
    const char *app_id
);

dak_app_status dak_app_launcher_launch(
    dak_app_launcher *launcher,
    uint32_t caller_process,
    const char *app_id,
    uint64_t granted_capabilities,
    bool user_approved,
    uint32_t *new_process_id
);

const dak_app_descriptor_v1 *dak_app_launcher_find(
    const dak_app_launcher *launcher,
    const char *app_id
);
const char *dak_app_status_name(dak_app_status status);

#ifdef __cplusplus
}
#endif

#endif
