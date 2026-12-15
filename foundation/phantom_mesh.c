#include "phantom_mesh.h"

#include <limits.h>
#include <string.h>

static int bounded_text(const char *value, size_t capacity) {
    const char *end;
    if (value == NULL) return 0;
    end = (const char *)memchr(value, '\0', capacity);
    return end != NULL && end != value;
}

static int register_valid(const dak_mesh_lww_register *value) {
    return value != NULL && value->lamport != 0u &&
        value->deleted <= 1u &&
        bounded_text(value->replica_id, sizeof value->replica_id);
}

static int component_valid(const dak_mesh_pn_component *component) {
    return component != NULL &&
        bounded_text(component->replica_id, sizeof component->replica_id) &&
        component->positive <= (uint64_t)INT64_MAX &&
        component->negative <= (uint64_t)INT64_MAX;
}

static int counter_valid(const dak_mesh_pn_counter *counter) {
    size_t index;
    size_t other;
    if (counter == NULL || counter->count > DAK_MESH_REPLICA_CAPACITY) return 0;
    for (index = 0u; index < counter->count; ++index) {
        if (!component_valid(&counter->components[index])) return 0;
        for (other = index + 1u; other < counter->count; ++other) {
            if (strcmp(counter->components[index].replica_id,
                       counter->components[other].replica_id) == 0) return 0;
        }
    }
    return 1;
}

dak_mesh_status dak_mesh_lww_merge(
    const dak_mesh_lww_register *left,
    const dak_mesh_lww_register *right,
    dak_mesh_lww_register *out_register
) {
    int order;
    if (out_register == NULL || !register_valid(left) || !register_valid(right))
        return DAK_MESH_INVALID_ARGUMENT;

    if (left->lamport > right->lamport) {
        *out_register = *left;
        return DAK_MESH_OK;
    }
    if (right->lamport > left->lamport) {
        *out_register = *right;
        return DAK_MESH_OK;
    }

    order = strcmp(left->replica_id, right->replica_id);
    if (order > 0) {
        *out_register = *left;
        return DAK_MESH_OK;
    }
    if (order < 0) {
        *out_register = *right;
        return DAK_MESH_OK;
    }

    if (left->value != right->value || left->deleted != right->deleted)
        return DAK_MESH_CONFLICT;

    *out_register = *left;
    return DAK_MESH_OK;
}

dak_mesh_status dak_mesh_pn_counter_merge(
    const dak_mesh_pn_counter *left,
    const dak_mesh_pn_counter *right,
    dak_mesh_pn_counter *out_counter
) {
    dak_mesh_pn_counter merged;
    size_t index;
    if (out_counter == NULL || !counter_valid(left) || !counter_valid(right))
        return DAK_MESH_INVALID_ARGUMENT;

    /* Build off to the side so out_counter may alias either input safely. */
    memset(&merged, 0, sizeof merged);
    for (index = 0u; index < left->count; ++index)
        merged.components[merged.count++] = left->components[index];

    for (index = 0u; index < right->count; ++index) {
        size_t existing;
        for (existing = 0u; existing < merged.count; ++existing) {
            if (strcmp(merged.components[existing].replica_id,
                       right->components[index].replica_id) == 0) break;
        }

        if (existing == merged.count) {
            if (merged.count == DAK_MESH_REPLICA_CAPACITY) {
                memset(&merged, 0, sizeof merged);
                return DAK_MESH_CAPACITY_EXCEEDED;
            }
            merged.components[merged.count++] = right->components[index];
        } else {
            dak_mesh_pn_component *target = &merged.components[existing];
            if (right->components[index].positive > target->positive)
                target->positive = right->components[index].positive;
            if (right->components[index].negative > target->negative)
                target->negative = right->components[index].negative;
        }
    }
    *out_counter = merged;
    return DAK_MESH_OK;
}

dak_mesh_status dak_mesh_pn_counter_value(
    const dak_mesh_pn_counter *counter,
    int64_t *out_value
) {
    uint64_t positive = 0u;
    uint64_t negative = 0u;
    size_t index;

    if (out_value == NULL || !counter_valid(counter))
        return DAK_MESH_INVALID_ARGUMENT;

    for (index = 0u; index < counter->count; ++index) {
        const uint64_t add_positive = counter->components[index].positive;
        const uint64_t add_negative = counter->components[index].negative;
        if (positive > (uint64_t)INT64_MAX - add_positive ||
            negative > (uint64_t)INT64_MAX - add_negative)
            return DAK_MESH_OVERFLOW;
        positive += add_positive;
        negative += add_negative;
    }

    *out_value = (int64_t)positive - (int64_t)negative;
    return DAK_MESH_OK;
}
