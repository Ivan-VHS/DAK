#include "duck/subsystem_registry.h"

#include <string.h>

static bool valid_id(const char *id)
{
    size_t index;

    if (id == NULL || id[0] < 'a' || id[0] > 'z') {
        return false;
    }

    for (index = 1u; id[index] != '\0'; ++index) {
        const char value = id[index];
        const bool valid =
            (value >= 'a' && value <= 'z') ||
            (value >= '0' && value <= '9') ||
            value == '_' || value == '-';

        if (!valid) {
            return false;
        }
    }

    return true;
}

static uint64_t valid_dependency_mask(size_t count)
{
    if (count == DUCK_SUBSYSTEM_MAX_RECORDS) {
        return UINT64_MAX;
    }
    return (UINT64_C(1) << count) - UINT64_C(1);
}

const duck_subsystem_registry *duck_subsystem_registry_default(void)
{
    return &duck_subsystem_catalog_registry;
}

duck_subsystem_status duck_subsystem_registry_validate(
    const duck_subsystem_registry *registry)
{
    uint64_t reachable[DUCK_SUBSYSTEM_MAX_RECORDS];
    uint64_t allowed_mask;
    size_t left;
    size_t right;
    size_t via;

    if (registry == NULL || registry->records == NULL || registry->count == 0u) {
        return DUCK_SUBSYSTEM_INVALID_ARGUMENT;
    }
    if (registry->abi_version != DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION ||
        registry->count > DUCK_SUBSYSTEM_MAX_RECORDS) {
        return DUCK_SUBSYSTEM_INVALID_REGISTRY;
    }

    allowed_mask = valid_dependency_mask(registry->count);
    for (left = 0u; left < registry->count; ++left) {
        const duck_subsystem_descriptor *record = &registry->records[left];

        if (!valid_id(record->id) || record->name == NULL || record->name[0] == '\0') {
            return DUCK_SUBSYSTEM_INVALID_ID;
        }
        if ((record->flags & ~DUCK_SUBSYSTEM_FLAGS_KNOWN) != 0u) {
            return DUCK_SUBSYSTEM_UNKNOWN_FLAGS;
        }
        if (record->maturity > DUCK_MATURITY_RELEASE_VERIFIED) {
            return DUCK_SUBSYSTEM_INVALID_MATURITY;
        }
        if (record->evidence > DUCK_EVIDENCE_RELEASE) {
            return DUCK_SUBSYSTEM_INVALID_EVIDENCE;
        }
        if (record->reserved != 0u ||
            (record->dependencies & ~allowed_mask) != 0u ||
            (record->dependencies & (UINT64_C(1) << left)) != 0u) {
            return DUCK_SUBSYSTEM_INVALID_DEPENDENCY;
        }

        if (record->maturity >= DUCK_MATURITY_IMPLEMENTED &&
            record->evidence < DUCK_EVIDENCE_SOURCE) {
            return DUCK_SUBSYSTEM_INVALID_EVIDENCE;
        }
        if (record->maturity >= DUCK_MATURITY_TESTED &&
            record->evidence < DUCK_EVIDENCE_HOST_TESTS) {
            return DUCK_SUBSYSTEM_INVALID_EVIDENCE;
        }
        if (record->maturity >= DUCK_MATURITY_INTEGRATED &&
            record->evidence < DUCK_EVIDENCE_QEMU) {
            return DUCK_SUBSYSTEM_INVALID_EVIDENCE;
        }
        if (record->maturity == DUCK_MATURITY_RELEASE_VERIFIED &&
            record->evidence != DUCK_EVIDENCE_RELEASE) {
            return DUCK_SUBSYSTEM_INVALID_EVIDENCE;
        }

        reachable[left] = record->dependencies;
        for (right = 0u; right < left; ++right) {
            if (strcmp(record->id, registry->records[right].id) == 0) {
                return DUCK_SUBSYSTEM_DUPLICATE_ID;
            }
        }
    }

    /* Fixed-size transitive closure: no heap and no recursive graph walk. */
    for (via = 0u; via < registry->count; ++via) {
        const uint64_t via_bit = UINT64_C(1) << via;
        for (left = 0u; left < registry->count; ++left) {
            if ((reachable[left] & via_bit) != 0u) {
                reachable[left] |= reachable[via];
            }
        }
    }

    for (left = 0u; left < registry->count; ++left) {
        if ((reachable[left] & (UINT64_C(1) << left)) != 0u) {
            return DUCK_SUBSYSTEM_DEPENDENCY_CYCLE;
        }
    }

    return DUCK_SUBSYSTEM_OK;
}

const duck_subsystem_descriptor *duck_subsystem_find(
    const duck_subsystem_registry *registry,
    const char *id)
{
    size_t index;

    if (registry == NULL || registry->records == NULL || !valid_id(id) ||
        registry->count == 0u || registry->count > DUCK_SUBSYSTEM_MAX_RECORDS) {
        return NULL;
    }

    for (index = 0u; index < registry->count; ++index) {
        if (registry->records[index].id != NULL &&
            strcmp(registry->records[index].id, id) == 0) {
            return &registry->records[index];
        }
    }

    return NULL;
}

bool duck_subsystem_can_advertise(
    const duck_subsystem_registry *registry,
    const char *id,
    duck_subsystem_maturity minimum_maturity,
    duck_subsystem_evidence minimum_evidence)
{
    const duck_subsystem_descriptor *root;
    uint64_t pending;
    uint64_t visited = 0u;
    size_t root_index = 0u;
    size_t index;

    if (registry == NULL || id == NULL ||
        minimum_maturity > DUCK_MATURITY_RELEASE_VERIFIED ||
        minimum_evidence > DUCK_EVIDENCE_RELEASE ||
        duck_subsystem_registry_validate(registry) != DUCK_SUBSYSTEM_OK) {
        return false;
    }

    root = duck_subsystem_find(registry, id);
    if (root == NULL) {
        return false;
    }

    for (index = 0u; index < registry->count; ++index) {
        if (&registry->records[index] == root) {
            root_index = index;
            break;
        }
    }

    pending = UINT64_C(1) << root_index;
    while (pending != 0u) {
        size_t current;
        uint64_t current_bit = 0u;
        const duck_subsystem_descriptor *record;
        duck_subsystem_maturity required_maturity = minimum_maturity;
        duck_subsystem_evidence required_evidence = minimum_evidence;

        for (current = 0u; current < registry->count; ++current) {
            const uint64_t bit = UINT64_C(1) << current;
            if ((pending & bit) != 0u) {
                current_bit = bit;
                break;
            }
        }
        if (current_bit == 0u) {
            return false;
        }
        pending &= ~current_bit;
        if ((visited & current_bit) != 0u) {
            continue;
        }
        visited |= current_bit;

        record = &registry->records[current];

        if ((record->flags & DUCK_SUBSYSTEM_FLAG_PRIVILEGED) != 0u) {
            if (required_maturity < DUCK_MATURITY_INTEGRATED) {
                required_maturity = DUCK_MATURITY_INTEGRATED;
            }
            if (required_evidence < DUCK_EVIDENCE_QEMU) {
                required_evidence = DUCK_EVIDENCE_QEMU;
            }
        }
        if ((record->flags & DUCK_SUBSYSTEM_FLAG_HARDWARE_BOUND) != 0u) {
            if (required_maturity < DUCK_MATURITY_INTEGRATED) {
                required_maturity = DUCK_MATURITY_INTEGRATED;
            }
            if (required_evidence < DUCK_EVIDENCE_HARDWARE) {
                required_evidence = DUCK_EVIDENCE_HARDWARE;
            }
        }

        if (record->maturity < (uint8_t)required_maturity ||
            record->evidence < (uint8_t)required_evidence) {
            return false;
        }

        pending |= record->dependencies & ~visited;
    }

    return true;
}

const char *duck_subsystem_maturity_name(duck_subsystem_maturity maturity)
{
    switch (maturity) {
        case DUCK_MATURITY_SPECIFIED: return "specified";
        case DUCK_MATURITY_IMPLEMENTED: return "implemented";
        case DUCK_MATURITY_TESTED: return "tested";
        case DUCK_MATURITY_INTEGRATED: return "integrated";
        case DUCK_MATURITY_RELEASE_VERIFIED: return "release_verified";
        default: return "invalid";
    }
}

const char *duck_subsystem_evidence_name(duck_subsystem_evidence evidence)
{
    switch (evidence) {
        case DUCK_EVIDENCE_NONE: return "none";
        case DUCK_EVIDENCE_SOURCE: return "source";
        case DUCK_EVIDENCE_HOST_TESTS: return "host_tests";
        case DUCK_EVIDENCE_QEMU: return "qemu";
        case DUCK_EVIDENCE_HARDWARE: return "hardware";
        case DUCK_EVIDENCE_RELEASE: return "release";
        default: return "invalid";
    }
}

const char *duck_subsystem_status_name(duck_subsystem_status status)
{
    switch (status) {
        case DUCK_SUBSYSTEM_OK: return "ok";
        case DUCK_SUBSYSTEM_INVALID_ARGUMENT: return "invalid-argument";
        case DUCK_SUBSYSTEM_INVALID_REGISTRY: return "invalid-registry";
        case DUCK_SUBSYSTEM_INVALID_ID: return "invalid-id";
        case DUCK_SUBSYSTEM_DUPLICATE_ID: return "duplicate-id";
        case DUCK_SUBSYSTEM_INVALID_DEPENDENCY: return "invalid-dependency";
        case DUCK_SUBSYSTEM_DEPENDENCY_CYCLE: return "dependency-cycle";
        case DUCK_SUBSYSTEM_INVALID_MATURITY: return "invalid-maturity";
        case DUCK_SUBSYSTEM_INVALID_EVIDENCE: return "invalid-evidence";
        case DUCK_SUBSYSTEM_UNKNOWN_FLAGS: return "unknown-flags";
        default: return "unknown-status";
    }
}
