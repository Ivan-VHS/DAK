#include "device_registry.h"

#include <string.h>

static void copy_text(char *destination, size_t capacity, const char *source)
{
    size_t index = 0u;
    if (destination == NULL || capacity == 0u) return;
    if (source == NULL) {
        destination[0] = '\0';
        return;
    }
    while (index + 1u < capacity && source[index] != '\0') {
        destination[index] = source[index];
        ++index;
    }
    destination[index] = '\0';
}

static size_t bounded_length(const char *value, size_t capacity)
{
    size_t length = 0u;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int valid_text(const char *value, size_t capacity, int allow_empty)
{
    size_t index;
    const size_t length = bounded_length(value, capacity);
    if (length == capacity || (!allow_empty && length == 0u)) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (ch < 0x20u && ch != '\t') return 0;
    }
    return 1;
}

static int reserved_is_zero(const uint8_t reserved[6])
{
    size_t index;
    for (index = 0u; index < 6u; ++index) {
        if (reserved[index] != 0u) return 0;
    }
    return 1;
}

static size_t find_index(const duck_device_registry *registry, const char *instance_id)
{
    size_t index;
    if (registry == NULL || instance_id == NULL || instance_id[0] == '\0') {
        return DUCK_DEVICE_MAX;
    }
    for (index = 0u; index < registry->count; ++index) {
        if (strcmp(registry->devices[index].instance_id, instance_id) == 0) {
            return index;
        }
    }
    return DUCK_DEVICE_MAX;
}

static void append_event(
    duck_device_registry *registry,
    const char *instance_id,
    duck_device_state previous,
    duck_device_state next,
    duck_device_result result
)
{
    size_t slot;
    duck_device_event *event;
    if (registry == NULL || instance_id == NULL) return;
    slot = registry->event_head;
    event = &registry->events[slot];
    memset(event, 0, sizeof(*event));
    event->sequence = registry->next_event_sequence++;
    event->revision = registry->revision;
    copy_text(event->instance_id, sizeof(event->instance_id), instance_id);
    event->previous_state = previous;
    event->next_state = next;
    event->result = result;
    registry->event_head = (slot + 1u) % DUCK_DEVICE_EVENT_MAX;
    if (registry->event_count < DUCK_DEVICE_EVENT_MAX) ++registry->event_count;
}

void duck_device_registry_init(duck_device_registry *registry)
{
    if (registry != NULL) {
        memset(registry, 0, sizeof(*registry));
        registry->next_generation = 1u;
        registry->next_event_sequence = 1u;
    }
}

duck_device_result duck_device_record_validate(const duck_device_record *record)
{
    if (record == NULL) return DUCK_DEVICE_INVALID_ARGUMENT;
    if (!valid_text(record->instance_id, sizeof(record->instance_id), 0) ||
        !valid_text(record->friendly_name, sizeof(record->friendly_name), 0) ||
        !valid_text(record->hardware_id, sizeof(record->hardware_id), 0) ||
        !valid_text(record->driver_id, sizeof(record->driver_id), 1) ||
        !valid_text(record->parent_id, sizeof(record->parent_id), 1) ||
        record->bus < DUCK_DEVICE_BUS_UNKNOWN ||
        record->bus > DUCK_DEVICE_BUS_PLATFORM ||
        record->state < DUCK_DEVICE_DISCOVERED ||
        record->state > DUCK_DEVICE_REMOVED ||
        record->removable > 1u || record->critical > 1u ||
        !reserved_is_zero(record->reserved) ||
        record->state == DUCK_DEVICE_REMOVED) {
        return DUCK_DEVICE_INVALID_RECORD;
    }
    if (record->parent_id[0] != '\0' &&
        strcmp(record->instance_id, record->parent_id) == 0) {
        return DUCK_DEVICE_PARENT_CYCLE;
    }
    return DUCK_DEVICE_OK;
}

duck_device_result duck_device_registry_add(
    duck_device_registry *registry,
    const duck_device_record *record,
    uint64_t expected_revision
)
{
    duck_device_result status;
    size_t parent_index;
    duck_device_record copy;
    if (registry == NULL || record == NULL) return DUCK_DEVICE_INVALID_ARGUMENT;
    if (expected_revision != registry->revision) return DUCK_DEVICE_STALE_REVISION;
    status = duck_device_record_validate(record);
    if (status != DUCK_DEVICE_OK) return status;
    if (find_index(registry, record->instance_id) != DUCK_DEVICE_MAX) {
        return DUCK_DEVICE_DUPLICATE_ID;
    }
    if (registry->count >= DUCK_DEVICE_MAX) return DUCK_DEVICE_CAPACITY;

    if (record->parent_id[0] != '\0') {
        parent_index = find_index(registry, record->parent_id);
        if (parent_index == DUCK_DEVICE_MAX) return DUCK_DEVICE_PARENT_MISSING;
        if (registry->devices[parent_index].state == DUCK_DEVICE_REMOVED) {
            return DUCK_DEVICE_PARENT_MISSING;
        }
    }

    copy = *record;
    copy.generation = registry->next_generation++;
    copy.revision = registry->revision + 1u;
    registry->devices[registry->count++] = copy;
    ++registry->revision;
    append_event(registry, copy.instance_id, copy.state, copy.state, DUCK_DEVICE_OK);
    return DUCK_DEVICE_OK;
}

static int valid_transition(duck_device_state previous, duck_device_state next)
{
    switch (previous) {
    case DUCK_DEVICE_DISCOVERED:
        return next == DUCK_DEVICE_ENUMERATED || next == DUCK_DEVICE_DISABLED;
    case DUCK_DEVICE_ENUMERATED:
        return next == DUCK_DEVICE_BOUND || next == DUCK_DEVICE_DEGRADED ||
               next == DUCK_DEVICE_DISABLED;
    case DUCK_DEVICE_BOUND:
        return next == DUCK_DEVICE_DEGRADED || next == DUCK_DEVICE_DISABLED;
    case DUCK_DEVICE_DEGRADED:
        return next == DUCK_DEVICE_BOUND || next == DUCK_DEVICE_DISABLED;
    case DUCK_DEVICE_DISABLED:
        return next == DUCK_DEVICE_ENUMERATED || next == DUCK_DEVICE_BOUND;
    case DUCK_DEVICE_REMOVED:
        return 0;
    }
    return 0;
}

duck_device_result duck_device_registry_transition(
    duck_device_registry *registry,
    const char *instance_id,
    duck_device_state next_state,
    uint64_t expected_revision
)
{
    size_t index;
    duck_device_state previous;
    if (registry == NULL || instance_id == NULL || instance_id[0] == '\0') {
        return DUCK_DEVICE_INVALID_ARGUMENT;
    }
    if (expected_revision != registry->revision) return DUCK_DEVICE_STALE_REVISION;
    if (next_state < DUCK_DEVICE_DISCOVERED ||
        next_state > DUCK_DEVICE_REMOVED || next_state == DUCK_DEVICE_REMOVED) {
        return DUCK_DEVICE_INVALID_TRANSITION;
    }
    index = find_index(registry, instance_id);
    if (index == DUCK_DEVICE_MAX) return DUCK_DEVICE_NOT_FOUND;
    previous = registry->devices[index].state;
    if (!valid_transition(previous, next_state)) return DUCK_DEVICE_INVALID_TRANSITION;
    registry->devices[index].state = next_state;
    registry->devices[index].revision = registry->revision + 1u;
    ++registry->revision;
    append_event(registry, instance_id, previous, next_state, DUCK_DEVICE_OK);
    return DUCK_DEVICE_OK;
}

duck_device_result duck_device_registry_remove(
    duck_device_registry *registry,
    const char *instance_id,
    uint64_t expected_revision
)
{
    size_t index;
    size_t child;
    duck_device_state previous;
    duck_device_record *record;
    if (registry == NULL || instance_id == NULL || instance_id[0] == '\0') {
        return DUCK_DEVICE_INVALID_ARGUMENT;
    }
    if (expected_revision != registry->revision) return DUCK_DEVICE_STALE_REVISION;
    index = find_index(registry, instance_id);
    if (index == DUCK_DEVICE_MAX) return DUCK_DEVICE_NOT_FOUND;
    record = &registry->devices[index];
    if (record->state == DUCK_DEVICE_REMOVED) return DUCK_DEVICE_INVALID_TRANSITION;
    if (record->critical != 0u || record->removable == 0u) {
        return DUCK_DEVICE_INVALID_RECORD;
    }
    for (child = 0u; child < registry->count; ++child) {
        const duck_device_record *candidate = &registry->devices[child];
        if (candidate->state != DUCK_DEVICE_REMOVED &&
            strcmp(candidate->parent_id, record->instance_id) == 0) {
            return DUCK_DEVICE_PARENT_CYCLE;
        }
    }
    previous = record->state;
    record->state = DUCK_DEVICE_REMOVED;
    record->revision = registry->revision + 1u;
    ++registry->revision;
    append_event(registry, instance_id, previous, DUCK_DEVICE_REMOVED, DUCK_DEVICE_OK);
    return DUCK_DEVICE_OK;
}

const duck_device_record *duck_device_registry_find(
    const duck_device_registry *registry,
    const char *instance_id
)
{
    const size_t index = find_index(registry, instance_id);
    return index == DUCK_DEVICE_MAX ? NULL : &registry->devices[index];
}

size_t duck_device_registry_events(
    const duck_device_registry *registry,
    duck_device_event *output,
    size_t capacity
)
{
    size_t amount;
    size_t start;
    size_t index;
    if (registry == NULL || output == NULL || capacity == 0u) return 0u;
    amount = registry->event_count < capacity ? registry->event_count : capacity;
    start = (registry->event_head + DUCK_DEVICE_EVENT_MAX - registry->event_count) %
            DUCK_DEVICE_EVENT_MAX;
    if (registry->event_count > amount) {
        start = (start + registry->event_count - amount) % DUCK_DEVICE_EVENT_MAX;
    }
    for (index = 0u; index < amount; ++index) {
        output[index] = registry->events[(start + index) % DUCK_DEVICE_EVENT_MAX];
    }
    return amount;
}

const char *duck_device_result_name(duck_device_result result)
{
    switch (result) {
    case DUCK_DEVICE_OK: return "ok";
    case DUCK_DEVICE_INVALID_ARGUMENT: return "invalid_argument";
    case DUCK_DEVICE_INVALID_RECORD: return "invalid_record";
    case DUCK_DEVICE_DUPLICATE_ID: return "duplicate_id";
    case DUCK_DEVICE_NOT_FOUND: return "not_found";
    case DUCK_DEVICE_CAPACITY: return "capacity";
    case DUCK_DEVICE_INVALID_TRANSITION: return "invalid_transition";
    case DUCK_DEVICE_STALE_REVISION: return "stale_revision";
    case DUCK_DEVICE_PARENT_MISSING: return "parent_missing";
    case DUCK_DEVICE_PARENT_CYCLE: return "parent_cycle_or_has_children";
    }
    return "unknown";
}
