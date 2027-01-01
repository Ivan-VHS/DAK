#ifndef DAK_PLATFORM_LAYER_REGISTRY_H
#define DAK_PLATFORM_LAYER_REGISTRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_LAYER_REGISTRY_ABI_VERSION UINT32_C(1)
#define DAK_LAYER_REGISTRY_MAX_ENTRIES UINT32_C(64)
#define DAK_LAYER_REGISTRY_NAME_CAPACITY UINT32_C(40)
#define DAK_LAYER_REGISTRY_MAX_ID UINT16_C(64)

typedef enum DakLayerMaturity {
    DAK_LAYER_MATURITY_UNAVAILABLE = 0,
    DAK_LAYER_MATURITY_SPECIFIED = 1,
    DAK_LAYER_MATURITY_IMPLEMENTED = 2,
    DAK_LAYER_MATURITY_TESTED = 3,
    DAK_LAYER_MATURITY_QUALIFIED = 4
} DakLayerMaturity;

typedef enum DakLayerTargetKind {
    DAK_LAYER_TARGET_NONE = 0,
    DAK_LAYER_TARGET_HOST = 1,
    DAK_LAYER_TARGET_EMULATOR = 2,
    DAK_LAYER_TARGET_HARDWARE = 3
} DakLayerTargetKind;

typedef enum DakLayerRegistryStatus {
    DAK_LAYER_REGISTRY_OK = 0,
    DAK_LAYER_REGISTRY_INVALID_ARGUMENT,
    DAK_LAYER_REGISTRY_ABI_MISMATCH,
    DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR,
    DAK_LAYER_REGISTRY_DUPLICATE_ID,
    DAK_LAYER_REGISTRY_CAPACITY_REACHED,
    DAK_LAYER_REGISTRY_LAYER_NOT_FOUND,
    DAK_LAYER_REGISTRY_EVIDENCE_MISSING,
    DAK_LAYER_REGISTRY_DEPENDENCY_MISSING,
    DAK_LAYER_REGISTRY_DEPENDENCY_NOT_READY,
    DAK_LAYER_REGISTRY_DEPENDENCY_CYCLE,
    DAK_LAYER_REGISTRY_TARGET_MISMATCH
} DakLayerRegistryStatus;

enum DakLayerFlags {
    DAK_LAYER_FLAG_HARDWARE_BACKED = UINT8_C(1) << 0,
    DAK_LAYER_FLAG_KERNEL = UINT8_C(1) << 1,
    DAK_LAYER_FLAG_USERSPACE = UINT8_C(1) << 2,
    DAK_LAYER_FLAG_HOST_ONLY = UINT8_C(1) << 3
};

typedef struct DakLayerEvidence {
    uint64_t source_revision;
    uint32_t contract_version;
    uint32_t reserved0;
    uint64_t test_run_id;
    uint32_t tests_passed;
    uint32_t reserved1;
    uint64_t qualification_run_id;
    uint32_t qualification_passed;
    uint32_t target_profile_id;
    uint8_t target_kind;
    uint8_t reserved[3];
} DakLayerEvidence;

typedef struct DakLayerDescriptor {
    uint32_t abi_version;
    uint32_t struct_size;
    uint16_t id;
    uint8_t maturity;
    uint8_t flags;
    uint64_t dependencies;
    char name[DAK_LAYER_REGISTRY_NAME_CAPACITY];
    DakLayerEvidence evidence;
} DakLayerDescriptor;

typedef struct DakLayerRegistry {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t count;
    uint32_t reserved;
    DakLayerDescriptor entries[DAK_LAYER_REGISTRY_MAX_ENTRIES];
} DakLayerRegistry;

/*
 * The registry is fixed-capacity and allocation-free. Build it during a
 * serialized initialization phase, validate it, then treat it as immutable.
 * It records implementation maturity; it does not grant runtime authority.
 */
void dak_layer_registry_init(DakLayerRegistry *registry);

DakLayerRegistryStatus dak_layer_registry_register(
    DakLayerRegistry *registry,
    const DakLayerDescriptor *descriptor);

DakLayerRegistryStatus dak_layer_registry_validate(
    const DakLayerRegistry *registry,
    uint16_t *failed_layer_id);

const DakLayerDescriptor *dak_layer_registry_find(
    const DakLayerRegistry *registry,
    uint16_t layer_id);

/* True only for a qualified layer whose complete dependency graph is
 * qualified for the exact requested target profile and target kind. */
bool dak_layer_registry_supports(
    const DakLayerRegistry *registry,
    uint16_t layer_id,
    uint32_t target_profile_id,
    DakLayerTargetKind target_kind);

#ifdef __cplusplus
}
#endif

#endif
