#ifndef DAK_PLATFORM_SERVICE_REGISTRY_H
#define DAK_PLATFORM_SERVICE_REGISTRY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SERVICE_REGISTRY_ABI_VERSION 1u
#define DAK_SERVICE_REGISTRY_MAX_SERVICES 64u
#define DAK_SERVICE_NAME_MAX 47u
#define DAK_SERVICE_FLAG_SYSTEM_APP UINT32_C(1)

typedef enum DakServiceStateV1 {
    DAK_SERVICE_REGISTERED = 1u,
    DAK_SERVICE_STARTING = 2u,
    DAK_SERVICE_RUNNING = 3u,
    DAK_SERVICE_STOPPING = 4u,
    DAK_SERVICE_STOPPED = 5u,
    DAK_SERVICE_FAILED = 6u,
    DAK_SERVICE_DISABLED = 7u
} DakServiceStateV1;

typedef enum DakServiceStatusV1 {
    DAK_SERVICE_OK = 0,
    DAK_SERVICE_INVALID_ARGUMENT = -1,
    DAK_SERVICE_ABI_MISMATCH = -2,
    DAK_SERVICE_DUPLICATE = -3,
    DAK_SERVICE_CAPACITY = -4,
    DAK_SERVICE_NOT_FOUND = -5,
    DAK_SERVICE_INVALID_TRANSITION = -6,
    DAK_SERVICE_DEPENDENCY_NOT_READY = -7,
    DAK_SERVICE_OVERFLOW = -8,
    DAK_SERVICE_INVALID_STATE = -9
} DakServiceStatusV1;

typedef struct DakServiceDescriptorV1 {
    uint32_t id;
    uint32_t flags;
    uint64_t dependencies;
    uint32_t state;
    uint32_t restart_count;
    uint64_t generation;
    char name[DAK_SERVICE_NAME_MAX + 1u];
} DakServiceDescriptorV1;

typedef struct DakServiceRegistryV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t count;
    uint32_t reserved;
    uint64_t generation;
    DakServiceDescriptorV1 services[DAK_SERVICE_REGISTRY_MAX_SERVICES];
} DakServiceRegistryV1;

DakServiceStatusV1 dak_service_registry_init(DakServiceRegistryV1 *registry);
DakServiceStatusV1 dak_service_registry_register(
    DakServiceRegistryV1 *registry,
    uint32_t id,
    const char *name,
    uint32_t flags,
    uint64_t dependencies
);
DakServiceStatusV1 dak_service_registry_transition(
    DakServiceRegistryV1 *registry,
    uint32_t id,
    DakServiceStateV1 next_state
);
DakServiceStatusV1 dak_service_registry_validate(
    const DakServiceRegistryV1 *registry
);
/* Snapshot: [service_count, running, failed, dependency_errors, restart_loops, system_apps]. */
DakServiceStatusV1 dak_service_registry_snapshot(
    const DakServiceRegistryV1 *registry,
    uint64_t metrics[6]
);

#ifdef __cplusplus
}
#endif

#endif
