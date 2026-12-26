#include "dak/platform/layer_registry.h"

#include <string.h>

#define DAK_LAYER_KNOWN_FLAGS ((uint8_t)(DAK_LAYER_FLAG_HARDWARE_BACKED | \
    DAK_LAYER_FLAG_KERNEL | DAK_LAYER_FLAG_USERSPACE | DAK_LAYER_FLAG_HOST_ONLY))

typedef enum DakVisitState {
    DAK_VISIT_UNSEEN = 0,
    DAK_VISIT_ACTIVE = 1,
    DAK_VISIT_COMPLETE = 2
} DakVisitState;

static bool bytes_are_zero(const uint8_t *bytes, size_t count)
{
    size_t index;
    for (index = 0U; index < count; ++index) {
        if (bytes[index] != 0U) {
            return false;
        }
    }
    return true;
}

static int32_t find_index(const DakLayerRegistry *registry, uint16_t layer_id)
{
    uint32_t index;
    for (index = 0U; index < registry->count; ++index) {
        if (registry->entries[index].id == layer_id) {
            return (int32_t)index;
        }
    }
    return -1;
}

static bool evidence_is_zero(const DakLayerEvidence *evidence)
{
    return evidence->source_revision == 0U &&
           evidence->contract_version == 0U &&
           evidence->test_run_id == 0U &&
           evidence->tests_passed == 0U &&
           evidence->qualification_run_id == 0U &&
           evidence->qualification_passed == 0U &&
           evidence->target_profile_id == 0U &&
           evidence->target_kind == DAK_LAYER_TARGET_NONE;
}

static DakLayerRegistryStatus descriptor_validate(
    const DakLayerDescriptor *descriptor)
{
    const void *terminator;
    const uint8_t maturity = descriptor->maturity;
    const DakLayerEvidence *evidence = &descriptor->evidence;
    const uint8_t mutually_exclusive = (uint8_t)(
        ((descriptor->flags & DAK_LAYER_FLAG_KERNEL) != 0U ? 1U : 0U) +
        ((descriptor->flags & DAK_LAYER_FLAG_USERSPACE) != 0U ? 1U : 0U));

    if (descriptor->abi_version != DAK_LAYER_REGISTRY_ABI_VERSION) {
        return DAK_LAYER_REGISTRY_ABI_MISMATCH;
    }
    if (descriptor->struct_size != (uint32_t)sizeof(*descriptor) ||
        descriptor->id == 0U || descriptor->id > DAK_LAYER_REGISTRY_MAX_ID) {
        return DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR;
    }

    /* Validate the ID before shifting: malformed ID 0 must never trigger UB. */
    if (maturity > DAK_LAYER_MATURITY_QUALIFIED ||
        (descriptor->flags & (uint8_t)~DAK_LAYER_KNOWN_FLAGS) != 0U ||
        mutually_exclusive > 1U ||
        ((descriptor->flags & DAK_LAYER_FLAG_HARDWARE_BACKED) != 0U &&
         (descriptor->flags & DAK_LAYER_FLAG_HOST_ONLY) != 0U) ||
        (descriptor->dependencies & (UINT64_C(1) << (descriptor->id - 1U))) != 0U ||
        !bytes_are_zero(evidence->reserved, sizeof(evidence->reserved)) ||
        evidence->reserved0 != 0U || evidence->reserved1 != 0U) {
        return DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR;
    }

    terminator = memchr(descriptor->name, '\0', sizeof(descriptor->name));
    if (terminator == NULL || descriptor->name[0] == '\0') {
        return DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR;
    }

    if (maturity < DAK_LAYER_MATURITY_IMPLEMENTED) {
        if (!evidence_is_zero(evidence)) {
            return DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR;
        }
        return DAK_LAYER_REGISTRY_OK;
    }

    if (evidence->source_revision == 0U || evidence->contract_version == 0U) {
        return DAK_LAYER_REGISTRY_EVIDENCE_MISSING;
    }

    if (maturity < DAK_LAYER_MATURITY_TESTED) {
        if (evidence->test_run_id != 0U || evidence->tests_passed != 0U ||
            evidence->qualification_run_id != 0U ||
            evidence->qualification_passed != 0U ||
            evidence->target_profile_id != 0U ||
            evidence->target_kind != DAK_LAYER_TARGET_NONE) {
            return DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR;
        }
        return DAK_LAYER_REGISTRY_OK;
    }

    if (evidence->test_run_id == 0U || evidence->tests_passed == 0U) {
        return DAK_LAYER_REGISTRY_EVIDENCE_MISSING;
    }

    if (maturity < DAK_LAYER_MATURITY_QUALIFIED) {
        if (evidence->qualification_run_id != 0U ||
            evidence->qualification_passed != 0U ||
            evidence->target_profile_id != 0U ||
            evidence->target_kind != DAK_LAYER_TARGET_NONE) {
            return DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR;
        }
        return DAK_LAYER_REGISTRY_OK;
    }

    if (evidence->qualification_run_id == 0U ||
        evidence->qualification_passed == 0U ||
        evidence->target_profile_id == 0U ||
        evidence->target_kind < DAK_LAYER_TARGET_HOST ||
        evidence->target_kind > DAK_LAYER_TARGET_HARDWARE) {
        return DAK_LAYER_REGISTRY_EVIDENCE_MISSING;
    }
    if ((descriptor->flags & DAK_LAYER_FLAG_HARDWARE_BACKED) != 0U &&
        evidence->target_kind != DAK_LAYER_TARGET_HARDWARE) {
        return DAK_LAYER_REGISTRY_TARGET_MISMATCH;
    }
    if ((descriptor->flags & DAK_LAYER_FLAG_HOST_ONLY) != 0U &&
        evidence->target_kind == DAK_LAYER_TARGET_HARDWARE) {
        return DAK_LAYER_REGISTRY_TARGET_MISMATCH;
    }
    return DAK_LAYER_REGISTRY_OK;
}

void dak_layer_registry_init(DakLayerRegistry *registry)
{
    if (registry == NULL) {
        return;
    }
    (void)memset(registry, 0, sizeof(*registry));
    registry->abi_version = DAK_LAYER_REGISTRY_ABI_VERSION;
    registry->struct_size = (uint32_t)sizeof(*registry);
}

DakLayerRegistryStatus dak_layer_registry_register(
    DakLayerRegistry *registry,
    const DakLayerDescriptor *descriptor)
{
    DakLayerRegistryStatus status;
    if (registry == NULL || descriptor == NULL) {
        return DAK_LAYER_REGISTRY_INVALID_ARGUMENT;
    }
    if (registry->abi_version != DAK_LAYER_REGISTRY_ABI_VERSION ||
        registry->struct_size != (uint32_t)sizeof(*registry)) {
        return DAK_LAYER_REGISTRY_ABI_MISMATCH;
    }
    if (registry->count > DAK_LAYER_REGISTRY_MAX_ENTRIES) {
        return DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR;
    }
    status = descriptor_validate(descriptor);
    if (status != DAK_LAYER_REGISTRY_OK) {
        return status;
    }
    if (find_index(registry, descriptor->id) >= 0) {
        return DAK_LAYER_REGISTRY_DUPLICATE_ID;
    }
    if (registry->count >= DAK_LAYER_REGISTRY_MAX_ENTRIES) {
        return DAK_LAYER_REGISTRY_CAPACITY_REACHED;
    }
    registry->entries[registry->count] = *descriptor;
    ++registry->count;
    return DAK_LAYER_REGISTRY_OK;
}

static DakLayerRegistryStatus visit_dependencies(
    const DakLayerRegistry *registry,
    uint32_t index,
    uint8_t visit_state[DAK_LAYER_REGISTRY_MAX_ENTRIES],
    uint16_t *failed_layer_id)
{
    const DakLayerDescriptor *entry = &registry->entries[index];
    uint16_t dependency_id;

    if (visit_state[index] == DAK_VISIT_ACTIVE) {
        if (failed_layer_id != NULL) {
            *failed_layer_id = entry->id;
        }
        return DAK_LAYER_REGISTRY_DEPENDENCY_CYCLE;
    }
    if (visit_state[index] == DAK_VISIT_COMPLETE) {
        return DAK_LAYER_REGISTRY_OK;
    }

    visit_state[index] = DAK_VISIT_ACTIVE;
    for (dependency_id = 1U; dependency_id <= DAK_LAYER_REGISTRY_MAX_ID;
         ++dependency_id) {
        const uint64_t dependency_bit = UINT64_C(1) << (dependency_id - 1U);
        const int32_t dependency_index = find_index(registry, dependency_id);
        const DakLayerDescriptor *dependency;
        DakLayerRegistryStatus status;

        if ((entry->dependencies & dependency_bit) == 0U) {
            continue;
        }
        if (dependency_index < 0) {
            if (failed_layer_id != NULL) {
                *failed_layer_id = entry->id;
            }
            return DAK_LAYER_REGISTRY_DEPENDENCY_MISSING;
        }

        dependency = &registry->entries[(uint32_t)dependency_index];
        if (entry->maturity >= DAK_LAYER_MATURITY_IMPLEMENTED &&
            dependency->maturity < DAK_LAYER_MATURITY_IMPLEMENTED) {
            if (failed_layer_id != NULL) {
                *failed_layer_id = entry->id;
            }
            return DAK_LAYER_REGISTRY_DEPENDENCY_NOT_READY;
        }
        if (entry->maturity >= DAK_LAYER_MATURITY_TESTED &&
            dependency->maturity < DAK_LAYER_MATURITY_TESTED) {
            if (failed_layer_id != NULL) {
                *failed_layer_id = entry->id;
            }
            return DAK_LAYER_REGISTRY_DEPENDENCY_NOT_READY;
        }
        if (entry->maturity == DAK_LAYER_MATURITY_QUALIFIED &&
            (dependency->maturity != DAK_LAYER_MATURITY_QUALIFIED ||
             dependency->evidence.target_profile_id != entry->evidence.target_profile_id ||
             dependency->evidence.target_kind != entry->evidence.target_kind)) {
            if (failed_layer_id != NULL) {
                *failed_layer_id = entry->id;
            }
            return DAK_LAYER_REGISTRY_DEPENDENCY_NOT_READY;
        }

        status = visit_dependencies(registry, (uint32_t)dependency_index,
                                    visit_state, failed_layer_id);
        if (status != DAK_LAYER_REGISTRY_OK) {
            return status;
        }
    }
    visit_state[index] = DAK_VISIT_COMPLETE;
    return DAK_LAYER_REGISTRY_OK;
}

DakLayerRegistryStatus dak_layer_registry_validate(
    const DakLayerRegistry *registry,
    uint16_t *failed_layer_id)
{
    uint8_t visit_state[DAK_LAYER_REGISTRY_MAX_ENTRIES] = { 0U };
    uint32_t index;
    if (failed_layer_id != NULL) {
        *failed_layer_id = 0U;
    }
    if (registry == NULL) {
        return DAK_LAYER_REGISTRY_INVALID_ARGUMENT;
    }
    if (registry->abi_version != DAK_LAYER_REGISTRY_ABI_VERSION ||
        registry->struct_size != (uint32_t)sizeof(*registry)) {
        return DAK_LAYER_REGISTRY_ABI_MISMATCH;
    }
    if (registry->count > DAK_LAYER_REGISTRY_MAX_ENTRIES || registry->reserved != 0U) {
        return DAK_LAYER_REGISTRY_INVALID_DESCRIPTOR;
    }

    for (index = 0U; index < registry->count; ++index) {
        const DakLayerDescriptor *entry = &registry->entries[index];
        DakLayerRegistryStatus status = descriptor_validate(entry);
        if (status != DAK_LAYER_REGISTRY_OK) {
            if (failed_layer_id != NULL) {
                *failed_layer_id = entry->id;
            }
            return status;
        }
        if (find_index(registry, entry->id) != (int32_t)index) {
            if (failed_layer_id != NULL) {
                *failed_layer_id = entry->id;
            }
            return DAK_LAYER_REGISTRY_DUPLICATE_ID;
        }
    }

    for (index = 0U; index < registry->count; ++index) {
        const DakLayerRegistryStatus status =
            visit_dependencies(registry, index, visit_state, failed_layer_id);
        if (status != DAK_LAYER_REGISTRY_OK) {
            return status;
        }
    }
    return DAK_LAYER_REGISTRY_OK;
}

const DakLayerDescriptor *dak_layer_registry_find(
    const DakLayerRegistry *registry,
    uint16_t layer_id)
{
    int32_t index;
    if (registry == NULL || registry->abi_version != DAK_LAYER_REGISTRY_ABI_VERSION ||
        registry->struct_size != (uint32_t)sizeof(*registry) ||
        registry->count > DAK_LAYER_REGISTRY_MAX_ENTRIES || layer_id == 0U ||
        layer_id > DAK_LAYER_REGISTRY_MAX_ID) {
        return NULL;
    }
    index = find_index(registry, layer_id);
    return index < 0 ? NULL : &registry->entries[(uint32_t)index];
}

bool dak_layer_registry_supports(
    const DakLayerRegistry *registry,
    uint16_t layer_id,
    uint32_t target_profile_id,
    DakLayerTargetKind target_kind)
{
    const DakLayerDescriptor *entry;
    if (target_profile_id == 0U || target_kind < DAK_LAYER_TARGET_HOST ||
        target_kind > DAK_LAYER_TARGET_HARDWARE ||
        dak_layer_registry_validate(registry, NULL) != DAK_LAYER_REGISTRY_OK) {
        return false;
    }
    entry = dak_layer_registry_find(registry, layer_id);
    return entry != NULL && entry->maturity == DAK_LAYER_MATURITY_QUALIFIED &&
           entry->evidence.target_profile_id == target_profile_id &&
           entry->evidence.target_kind == (uint8_t)target_kind;
}
