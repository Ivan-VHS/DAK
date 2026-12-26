#ifndef DUCK_SERVICE_YARD_H
#define DUCK_SERVICE_YARD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_SERVICE_YARD_MAX_SERVICES 64u
#define DUCK_SERVICE_YARD_MAX_DEPENDENCIES 8u
#define DUCK_SERVICE_YARD_NAME_BYTES 48u

typedef int (*duck_service_start_fn)(void *context);
typedef int (*duck_service_stop_fn)(void *context);
typedef int (*duck_service_health_fn)(void *context);

typedef enum duck_service_state {
    DUCK_SERVICE_UNREGISTERED = 0,
    DUCK_SERVICE_STOPPED = 1,
    DUCK_SERVICE_STARTING = 2,
    DUCK_SERVICE_RUNNING = 3,
    DUCK_SERVICE_STOPPING = 4,
    DUCK_SERVICE_FAILED = 5
} duck_service_state;

typedef struct duck_service_descriptor_v1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t service_id;
    uint32_t dependency_count;
    uint64_t required_capabilities;
    uint32_t dependencies[DUCK_SERVICE_YARD_MAX_DEPENDENCIES];
    uint32_t restart_limit;
    char name[DUCK_SERVICE_YARD_NAME_BYTES];
    duck_service_start_fn start;
    duck_service_stop_fn stop;
    duck_service_health_fn health;
    void *context;
} duck_service_descriptor_v1;

typedef struct duck_service_slot {
    duck_service_descriptor_v1 descriptor;
    uint32_t restart_count;
    uint8_t state;
    uint8_t reserved[3];
} duck_service_slot;

typedef struct duck_service_yard {
    uint32_t lock_word;
    uint32_t service_count;
    uint64_t generation;
    duck_service_slot services[DUCK_SERVICE_YARD_MAX_SERVICES];
} duck_service_yard;

typedef enum duck_service_status {
    DUCK_SERVICE_OK = 0,
    DUCK_SERVICE_INVALID_ARGUMENT = 1,
    DUCK_SERVICE_INVALID_DESCRIPTOR = 2,
    DUCK_SERVICE_DUPLICATE_ID = 3,
    DUCK_SERVICE_NOT_FOUND = 4,
    DUCK_SERVICE_CAPACITY = 5,
    DUCK_SERVICE_DEPENDENCY_MISSING = 6,
    DUCK_SERVICE_DEPENDENCY_NOT_READY = 7,
    DUCK_SERVICE_DEPENDENTS_ACTIVE = 8,
    DUCK_SERVICE_CAPABILITY_DENIED = 9,
    DUCK_SERVICE_INVALID_STATE = 10,
    DUCK_SERVICE_CALLBACK_FAILED = 11,
    DUCK_SERVICE_RESTART_LIMIT = 12,
    DUCK_SERVICE_HEALTH_FAILED = 13
} duck_service_status;

/* Reaper owns policy; this host runtime owns bounded service lifecycle transitions. */
void duck_service_yard_init(duck_service_yard *yard);
duck_service_status duck_service_register(
    duck_service_yard *yard, const duck_service_descriptor_v1 *descriptor,
    uint64_t granted_capabilities
);
duck_service_status duck_service_start(duck_service_yard *yard, uint32_t service_id);
duck_service_status duck_service_stop(duck_service_yard *yard, uint32_t service_id);
duck_service_status duck_service_restart(duck_service_yard *yard, uint32_t service_id);
duck_service_status duck_service_health_check(duck_service_yard *yard, uint32_t service_id);
duck_service_status duck_service_shutdown_all(duck_service_yard *yard);
duck_service_status duck_service_query(
    duck_service_yard *yard, uint32_t service_id,
    duck_service_state *state, uint32_t *restart_count
);
int duck_service_yard_invariants_valid(duck_service_yard *yard);
const char *duck_service_status_name(duck_service_status status);

#ifdef __cplusplus
}
#endif

#endif
