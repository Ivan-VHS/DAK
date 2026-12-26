#ifndef DUCK_COMPONENT_RUNTIME_H
#define DUCK_COMPONENT_RUNTIME_H

#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_COMPONENT_ABI_VERSION 1u
#define DUCK_COMPONENT_MAX_COMPONENTS 64u
#define DUCK_COMPONENT_NAME_BYTES 48u
#define DUCK_COMPONENT_VERSION_BYTES 24u
#define DUCK_COMPONENT_SIGNATURE_BYTES 64u
#define DUCK_COMPONENT_HASH_BYTES 32u

typedef int (*duck_component_start_fn)(void *context);
typedef int (*duck_component_stop_fn)(void *context);
typedef int (*duck_component_verify_fn)(
    void *context, const uint8_t artifact_hash[DUCK_COMPONENT_HASH_BYTES],
    const uint8_t *signature, size_t signature_length
);

typedef struct duck_component_manifest_v1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t component_id;
    uint32_t flags;
    uint64_t required_capabilities;
    char name[DUCK_COMPONENT_NAME_BYTES];
    char version[DUCK_COMPONENT_VERSION_BYTES];
    uint8_t artifact_hash[DUCK_COMPONENT_HASH_BYTES];
    uint8_t signature[DUCK_COMPONENT_SIGNATURE_BYTES];
    uint32_t signature_length;
    uint32_t reserved;
    duck_component_start_fn start;
    duck_component_stop_fn stop;
    void *context;
} duck_component_manifest_v1;

typedef enum duck_component_state {
    DUCK_COMPONENT_EMPTY = 0,
    DUCK_COMPONENT_VERIFIED = 1,
    DUCK_COMPONENT_STARTING = 2,
    DUCK_COMPONENT_RUNNING = 3,
    DUCK_COMPONENT_STOPPING = 4,
    DUCK_COMPONENT_FAILED = 5
} duck_component_state;

typedef struct duck_component_slot {
    duck_component_manifest_v1 manifest;
    uint64_t generation;
    uint8_t state;
    uint8_t reserved[7];
} duck_component_slot;

typedef struct duck_component_runtime {
    atomic_flag lock;
    duck_component_verify_fn verifier;
    void *verifier_context;
    uint32_t component_count;
    uint32_t initialized;
    uint64_t next_generation;
    duck_component_slot components[DUCK_COMPONENT_MAX_COMPONENTS];
} duck_component_runtime;

typedef enum duck_component_status {
    DUCK_COMPONENT_OK = 0,
    DUCK_COMPONENT_INVALID_ARGUMENT = 1,
    DUCK_COMPONENT_BAD_MANIFEST = 2,
    DUCK_COMPONENT_SIGNATURE_REJECTED = 3,
    DUCK_COMPONENT_CAPABILITY_DENIED = 4,
    DUCK_COMPONENT_CAPACITY_EXHAUSTED = 5,
    DUCK_COMPONENT_DUPLICATE_ID = 6,
    DUCK_COMPONENT_NOT_FOUND = 7,
    DUCK_COMPONENT_INVALID_STATE = 8,
    DUCK_COMPONENT_LIFECYCLE_FAILED = 9
} duck_component_status;

/* A verifier is mandatory. No dynamic library loading is performed by this registry. */
duck_component_status duck_component_runtime_init(
    duck_component_runtime *runtime,
    duck_component_verify_fn verifier,
    void *verifier_context
);
duck_component_status duck_component_register(
    duck_component_runtime *runtime,
    const duck_component_manifest_v1 *manifest,
    uint64_t granted_capabilities,
    uint64_t *generation
);
duck_component_status duck_component_start(duck_component_runtime *runtime, uint32_t component_id);
duck_component_status duck_component_stop(duck_component_runtime *runtime, uint32_t component_id);
duck_component_status duck_component_unregister(duck_component_runtime *runtime, uint32_t component_id);
duck_component_status duck_component_query(
    const duck_component_runtime *runtime, uint32_t component_id,
    duck_component_state *state, uint64_t *generation
);
const char *duck_component_status_name(duck_component_status status);

#ifdef __cplusplus
}
#endif

#endif
