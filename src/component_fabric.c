#include "dak/component_fabric.h"

#include <string.h>

static size_t component_id_length(const char *value)
{
    size_t length = 0u;

    if (value == NULL) {
        return 0u;
    }

    while (value[length] != '\0' && length <= DAK_COMPONENT_FABRIC_MAX_ID_LENGTH) {
        ++length;
    }

    return length;
}

static int component_id_is_valid(const char *value)
{
    size_t length = component_id_length(value);
    size_t index;

    if (length == 0u || length > DAK_COMPONENT_FABRIC_MAX_ID_LENGTH) {
        return 0;
    }

    if (value[0] == '-' || value[length - 1u] == '-') {
        return 0;
    }

    for (index = 0u; index < length; ++index) {
        char character = value[index];
        int is_lowercase = character >= 'a' && character <= 'z';
        int is_digit = character >= '0' && character <= '9';

        if (!is_lowercase && !is_digit && character != '-') {
            return 0;
        }
    }

    return 1;
}

static size_t find_component(
    const dak_component_descriptor *components,
    size_t component_count,
    const char *id
)
{
    size_t index;

    for (index = 0u; index < component_count; ++index) {
        if (strcmp(components[index].id, id) == 0) {
            return index;
        }
    }

    return component_count;
}

static int dependency_is_resolved(
    const dak_component_descriptor *component,
    const dak_component_descriptor *components,
    size_t component_count,
    const unsigned char *resolved
)
{
    size_t dependency_index;

    for (dependency_index = 0u;
         dependency_index < component->dependency_count;
         ++dependency_index) {
        size_t required_index = find_component(
            components,
            component_count,
            component->depends_on[dependency_index]
        );

        if (required_index == component_count || resolved[required_index] == 0u) {
            return 0;
        }
    }

    return 1;
}

dak_component_fabric_status dak_component_fabric_build_plan(
    const dak_component_descriptor *components,
    size_t component_count,
    dak_component_plan *plan
)
{
    size_t index;
    unsigned char resolved[DAK_COMPONENT_FABRIC_MAX_COMPONENTS] = {0u};

    if (plan == NULL) {
        return DAK_COMPONENT_FABRIC_INVALID_ARGUMENT;
    }
    plan->count = 0u;

    if (component_count > 0u && components == NULL) {
        return DAK_COMPONENT_FABRIC_INVALID_ARGUMENT;
    }
    if (component_count > DAK_COMPONENT_FABRIC_MAX_COMPONENTS) {
        return DAK_COMPONENT_FABRIC_LIMIT_EXCEEDED;
    }

    /* Validate every node before resolving edges that may point forward. */
    for (index = 0u; index < component_count; ++index) {
        size_t previous;
        const dak_component_descriptor *component = &components[index];

        if (!component_id_is_valid(component->id)) {
            return DAK_COMPONENT_FABRIC_INVALID_ID;
        }

        for (previous = 0u; previous < index; ++previous) {
            if (strcmp(components[previous].id, component->id) == 0) {
                return DAK_COMPONENT_FABRIC_DUPLICATE_ID;
            }
        }

        if (component->dependency_count > DAK_COMPONENT_FABRIC_MAX_DEPENDENCIES) {
            return DAK_COMPONENT_FABRIC_LIMIT_EXCEEDED;
        }
        if (component->dependency_count > 0u && component->depends_on == NULL) {
            return DAK_COMPONENT_FABRIC_INVALID_ARGUMENT;
        }
    }

    /* All component IDs are now known to be valid and safe to compare. */
    for (index = 0u; index < component_count; ++index) {
        size_t dependency_index;
        const dak_component_descriptor *component = &components[index];

        for (dependency_index = 0u;
             dependency_index < component->dependency_count;
             ++dependency_index) {
            const char *dependency = component->depends_on[dependency_index];
            size_t earlier_dependency;

            if (!component_id_is_valid(dependency)) {
                return DAK_COMPONENT_FABRIC_INVALID_ID;
            }
            if (strcmp(component->id, dependency) == 0) {
                return DAK_COMPONENT_FABRIC_SELF_DEPENDENCY;
            }

            for (earlier_dependency = 0u;
                 earlier_dependency < dependency_index;
                 ++earlier_dependency) {
                if (strcmp(component->depends_on[earlier_dependency], dependency) == 0) {
                    return DAK_COMPONENT_FABRIC_DUPLICATE_DEPENDENCY;
                }
            }

            if (find_component(components, component_count, dependency) == component_count) {
                return DAK_COMPONENT_FABRIC_UNKNOWN_DEPENDENCY;
            }
        }
    }

    while (plan->count < component_count) {
        size_t candidate = component_count;

        for (index = 0u; index < component_count; ++index) {
            if (resolved[index] == 0u &&
                dependency_is_resolved(&components[index], components, component_count, resolved)) {
                candidate = index;
                break;
            }
        }

        if (candidate == component_count) {
            plan->count = 0u;
            return DAK_COMPONENT_FABRIC_CYCLE;
        }

        resolved[candidate] = 1u;
        plan->ordered_indices[plan->count] = candidate;
        ++plan->count;
    }

    return DAK_COMPONENT_FABRIC_OK;
}

const char *dak_component_fabric_status_string(dak_component_fabric_status status)
{
    switch (status) {
        case DAK_COMPONENT_FABRIC_OK:
            return "ok";
        case DAK_COMPONENT_FABRIC_INVALID_ARGUMENT:
            return "invalid argument";
        case DAK_COMPONENT_FABRIC_LIMIT_EXCEEDED:
            return "configured limit exceeded";
        case DAK_COMPONENT_FABRIC_INVALID_ID:
            return "invalid component identifier";
        case DAK_COMPONENT_FABRIC_DUPLICATE_ID:
            return "duplicate component identifier";
        case DAK_COMPONENT_FABRIC_DUPLICATE_DEPENDENCY:
            return "duplicate dependency";
        case DAK_COMPONENT_FABRIC_UNKNOWN_DEPENDENCY:
            return "unknown dependency";
        case DAK_COMPONENT_FABRIC_SELF_DEPENDENCY:
            return "self dependency";
        case DAK_COMPONENT_FABRIC_CYCLE:
            return "dependency cycle";
        default:
            return "unknown status";
    }
}
