#include "driver_fabric.h"

#include <string.h>

static int bounded_text(const char *value, size_t maximum) {
    if (value == NULL || value[0] == '\0') return 0;
    for (size_t i = 0u; i <= maximum; ++i) {
        if (value[i] == '\0') return i != 0u;
    }
    return 0;
}

static int valid_digest(const char *digest) {
    if (!bounded_text(digest, 64u) || strlen(digest) != 64u) return 0;
    for (size_t i = 0u; i < 64u; ++i) {
        const char value = digest[i];
        if (!((value >= '0' && value <= '9') ||
              (value >= 'a' && value <= 'f') ||
              (value >= 'A' && value <= 'F'))) return 0;
    }
    return 1;
}

static int has_capability(const dak_driver_component *components, size_t count,
                          const char *capability) {
    for (size_t i = 0u; i < count; ++i) {
        for (size_t j = 0u; j < components[i].provides_count; ++j) {
            const char *provided = components[i].provides[j];
            if (provided != NULL && strcmp(provided, capability) == 0) return 1;
        }
    }
    return 0;
}

dak_driver_check dak_driver_component_check(
    const dak_driver_component *component,
    const dak_driver_target *target,
    const dak_driver_component *selected,
    size_t selected_count
) {
    if (component == NULL || target == NULL ||
        (selected_count != 0u && selected == NULL) ||
        selected_count > DAK_DRIVER_FABRIC_MAX_COMPONENTS ||
        !bounded_text(component->component_id, DAK_DRIVER_FABRIC_ID_BYTES) ||
        !bounded_text(component->abi, DAK_DRIVER_FABRIC_ID_BYTES) ||
        !bounded_text(component->architecture, DAK_DRIVER_FABRIC_ID_BYTES) ||
        !bounded_text(component->bus, DAK_DRIVER_FABRIC_ID_BYTES) ||
        !valid_digest(component->digest_sha256) ||
        !bounded_text(target->abi, DAK_DRIVER_FABRIC_ID_BYTES) ||
        !bounded_text(target->architecture, DAK_DRIVER_FABRIC_ID_BYTES) ||
        !bounded_text(target->bus, DAK_DRIVER_FABRIC_ID_BYTES) ||
        component->provides_count > DAK_DRIVER_FABRIC_MAX_CAPABILITIES ||
        component->requires_count > DAK_DRIVER_FABRIC_MAX_CAPABILITIES ||
        component->role < DAK_DRIVER_ROLE_CORE ||
        component->role > DAK_DRIVER_ROLE_FEATURE) {
        return DAK_DRIVER_CHECK_INVALID;
    }
    if (component->trust != DAK_DRIVER_TRUST_VERIFIED) return DAK_DRIVER_CHECK_UNTRUSTED;
    if (strcmp(component->abi, target->abi) != 0) return DAK_DRIVER_CHECK_ABI_MISMATCH;
    if (strcmp(component->architecture, "any") != 0 &&
        strcmp(component->architecture, target->architecture) != 0) {
        return DAK_DRIVER_CHECK_ARCH_MISMATCH;
    }
    if (strcmp(component->bus, "any") != 0 &&
        strcmp(component->bus, target->bus) != 0) {
        return DAK_DRIVER_CHECK_BUS_MISMATCH;
    }
    for (size_t i = 0u; i < component->provides_count; ++i) {
        if (!bounded_text(component->provides[i], DAK_DRIVER_FABRIC_ID_BYTES))
            return DAK_DRIVER_CHECK_INVALID;
    }
    for (size_t i = 0u; i < component->requires_count; ++i) {
        const char *required = component->requires[i];
        if (!bounded_text(required, DAK_DRIVER_FABRIC_ID_BYTES) ||
            !has_capability(selected, selected_count, required)) {
            return DAK_DRIVER_CHECK_MISSING_CAPABILITY;
        }
    }
    return DAK_DRIVER_CHECK_ACCEPT;
}
