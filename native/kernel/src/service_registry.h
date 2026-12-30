#ifndef DUCKOS_SERVICE_REGISTRY_H
#define DUCKOS_SERVICE_REGISTRY_H
#include <stddef.h>
#include <stdint.h>
#define DUCK_SERVICE_REGISTRY_CAPACITY 24u
#define DUCK_SERVICE_NAME_CAPACITY 32u
typedef enum {
    DUCK_SERVICE_STOPPED=0, DUCK_SERVICE_STARTING, DUCK_SERVICE_READY,
    DUCK_SERVICE_DEGRADED, DUCK_SERVICE_FAILED
} duck_service_state;
typedef struct {
    uint32_t id;
    uint32_t generation;
    duck_service_state state;
    uint32_t health_code;
    uint64_t started_tick;
    uint64_t heartbeat_tick;
    char name[DUCK_SERVICE_NAME_CAPACITY];
} duck_service_record;
typedef struct {
    duck_service_record records[DUCK_SERVICE_REGISTRY_CAPACITY];
    size_t count;
    uint64_t revision;
} duck_service_registry;
void duck_service_registry_init(duck_service_registry *registry);
int duck_service_register(duck_service_registry *registry,uint32_t id,
                          const char *name,duck_service_state initial_state,
                          uint64_t tick);
int duck_service_set_state(duck_service_registry *registry,uint32_t id,
                           duck_service_state state,uint32_t health_code,
                           uint64_t tick);
int duck_service_heartbeat(duck_service_registry *registry,uint32_t id,
                           uint64_t tick);
const duck_service_record *duck_service_find(const duck_service_registry *registry,
                                              uint32_t id);
size_t duck_service_count_ready(const duck_service_registry *registry);
#endif
