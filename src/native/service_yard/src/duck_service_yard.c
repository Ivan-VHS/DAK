#include "duck_service_yard.h"

#include <stddef.h>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

#define DUCK_SERVICE_ABI_VERSION 1u

static void lock_yard(duck_service_yard *yard)
{
#if defined(_MSC_VER)
    while (_InterlockedExchange((volatile long *)&yard->lock_word, 1L) != 0L)
        _mm_pause();
#else
    while (__atomic_exchange_n(&yard->lock_word, 1u, __ATOMIC_ACQUIRE) != 0u)
        __asm__ volatile ("pause");
#endif
}

static void unlock_yard(duck_service_yard *yard)
{
#if defined(_MSC_VER)
    (void)_InterlockedExchange((volatile long *)&yard->lock_word, 0L);
#else
    __atomic_store_n(&yard->lock_word, 0u, __ATOMIC_RELEASE);
#endif
}

static size_t bounded_length(const char *text, size_t capacity)
{
    size_t length = 0u;
    if (text == NULL) return capacity;
    while (length < capacity && text[length] != '\0') ++length;
    return length;
}

static void clear_bytes(void *pointer, size_t length)
{
    uint8_t *bytes = (uint8_t *)pointer;
    size_t index;
    for (index = 0u; index < length; ++index) bytes[index] = 0u;
}

static void copy_bytes(void *destination, const void *source, size_t length)
{
    uint8_t *out = (uint8_t *)destination;
    const uint8_t *in = (const uint8_t *)source;
    size_t index;
    for (index = 0u; index < length; ++index) out[index] = in[index];
}

static duck_service_slot *find_service(duck_service_yard *yard, uint32_t id)
{
    uint32_t index;
    for (index = 0u; index < yard->service_count; ++index) {
        duck_service_slot *slot = &yard->services[index];
        if (slot->state != DUCK_SERVICE_UNREGISTERED &&
            slot->descriptor.service_id == id) return slot;
    }
    return NULL;
}

static int descriptor_valid(const duck_service_descriptor_v1 *descriptor)
{
    size_t index, name_length;
    uint32_t dependency;
    if (descriptor == NULL ||
        descriptor->abi_version != DUCK_SERVICE_ABI_VERSION ||
        descriptor->struct_size != (uint32_t)sizeof(*descriptor) ||
        descriptor->service_id == 0u ||
        descriptor->dependency_count > DUCK_SERVICE_YARD_MAX_DEPENDENCIES ||
        descriptor->start == NULL || descriptor->stop == NULL)
        return 0;
    name_length = bounded_length(descriptor->name, sizeof(descriptor->name));
    if (name_length == 0u || name_length >= sizeof(descriptor->name)) return 0;
    for (index = 0u; index < name_length; ++index) {
        const unsigned char value = (unsigned char)descriptor->name[index];
        if (value < 0x20u || value > 0x7eu) return 0;
    }
    for (dependency = 0u; dependency < descriptor->dependency_count; ++dependency) {
        uint32_t prior;
        const uint32_t dependency_id = descriptor->dependencies[dependency];
        if (dependency_id == 0u || dependency_id == descriptor->service_id) return 0;
        for (prior = 0u; prior < dependency; ++prior)
            if (descriptor->dependencies[prior] == dependency_id) return 0;
    }
    for (dependency = descriptor->dependency_count;
         dependency < DUCK_SERVICE_YARD_MAX_DEPENDENCIES; ++dependency)
        if (descriptor->dependencies[dependency] != 0u) return 0;
    return 1;
}

static int dependencies_running(
    const duck_service_yard *yard,
    const duck_service_descriptor_v1 *descriptor
)
{
    uint32_t dependency;
    for (dependency = 0u; dependency < descriptor->dependency_count; ++dependency) {
        uint32_t index;
        int found = 0;
        for (index = 0u; index < yard->service_count; ++index) {
            const duck_service_slot *slot = &yard->services[index];
            if (slot->descriptor.service_id != descriptor->dependencies[dependency] ||
                slot->state == DUCK_SERVICE_UNREGISTERED) continue;
            found = 1;
            if (slot->state != DUCK_SERVICE_RUNNING) return 0;
            break;
        }
        if (found == 0) return 0;
    }
    return 1;
}

static int has_running_dependents(const duck_service_yard *yard, uint32_t service_id)
{
    uint32_t index;
    for (index = 0u; index < yard->service_count; ++index) {
        const duck_service_slot *slot = &yard->services[index];
        uint32_t dependency;
        if (slot->state != DUCK_SERVICE_RUNNING &&
            slot->state != DUCK_SERVICE_STARTING &&
            slot->state != DUCK_SERVICE_STOPPING) continue;
        for (dependency = 0u; dependency < slot->descriptor.dependency_count; ++dependency)
            if (slot->descriptor.dependencies[dependency] == service_id) return 1;
    }
    return 0;
}

void duck_service_yard_init(duck_service_yard *yard)
{
    if (yard == NULL) return;
    clear_bytes(yard, sizeof(*yard));
    yard->generation = 1u;
}

duck_service_status duck_service_register(
    duck_service_yard *yard,
    const duck_service_descriptor_v1 *descriptor,
    uint64_t granted_capabilities
)
{
    duck_service_slot *slot;
    uint32_t dependency;
    if (yard == NULL || !descriptor_valid(descriptor))
        return DUCK_SERVICE_INVALID_DESCRIPTOR;
    if ((descriptor->required_capabilities & granted_capabilities) !=
        descriptor->required_capabilities)
        return DUCK_SERVICE_CAPABILITY_DENIED;

    lock_yard(yard);
    if (find_service(yard, descriptor->service_id) != NULL) {
        unlock_yard(yard);
        return DUCK_SERVICE_DUPLICATE_ID;
    }
    for (dependency = 0u; dependency < descriptor->dependency_count; ++dependency) {
        if (find_service(yard, descriptor->dependencies[dependency]) == NULL) {
            unlock_yard(yard);
            return DUCK_SERVICE_DEPENDENCY_MISSING;
        }
    }
    if (yard->service_count >= DUCK_SERVICE_YARD_MAX_SERVICES ||
        yard->generation == UINT64_MAX) {
        unlock_yard(yard);
        return DUCK_SERVICE_CAPACITY;
    }
    slot = &yard->services[yard->service_count++];
    copy_bytes(&slot->descriptor, descriptor, sizeof(*descriptor));
    slot->restart_count = 0u;
    slot->state = (uint8_t)DUCK_SERVICE_STOPPED;
    ++yard->generation;
    unlock_yard(yard);
    return DUCK_SERVICE_OK;
}

duck_service_status duck_service_start(duck_service_yard *yard, uint32_t service_id)
{
    duck_service_slot *slot;
    duck_service_start_fn start;
    duck_service_stop_fn rollback;
    duck_service_health_fn health;
    void *context;
    int result;
    if (yard == NULL || service_id == 0u) return DUCK_SERVICE_INVALID_ARGUMENT;

    lock_yard(yard);
    slot = find_service(yard, service_id);
    if (slot == NULL) { unlock_yard(yard); return DUCK_SERVICE_NOT_FOUND; }
    if (slot->state != DUCK_SERVICE_STOPPED && slot->state != DUCK_SERVICE_FAILED) {
        unlock_yard(yard);
        return DUCK_SERVICE_INVALID_STATE;
    }
    if (!dependencies_running(yard, &slot->descriptor)) {
        unlock_yard(yard);
        return DUCK_SERVICE_DEPENDENCY_NOT_READY;
    }
    if (slot->state == DUCK_SERVICE_FAILED &&
        slot->restart_count >= slot->descriptor.restart_limit) {
        unlock_yard(yard);
        return DUCK_SERVICE_RESTART_LIMIT;
    }
    if (slot->state == DUCK_SERVICE_FAILED &&
        has_running_dependents(yard, service_id)) {
        unlock_yard(yard);
        return DUCK_SERVICE_DEPENDENTS_ACTIVE;
    }
    slot->state = (uint8_t)DUCK_SERVICE_STARTING;
    start = slot->descriptor.start;
    rollback = slot->descriptor.stop;
    health = slot->descriptor.health;
    context = slot->descriptor.context;
    unlock_yard(yard);

    result = start(context);
    if (result == 0 && health != NULL) result = health(context);
    if (result != 0) (void)rollback(context);

    lock_yard(yard);
    slot = find_service(yard, service_id);
    if (slot == NULL || slot->state != DUCK_SERVICE_STARTING) {
        unlock_yard(yard);
        return DUCK_SERVICE_INVALID_STATE;
    }
    if (result == 0) {
        slot->state = (uint8_t)DUCK_SERVICE_RUNNING;
    } else {
        slot->state = (uint8_t)DUCK_SERVICE_FAILED;
        if (slot->restart_count < UINT32_MAX) ++slot->restart_count;
    }
    unlock_yard(yard);
    return result == 0 ? DUCK_SERVICE_OK : DUCK_SERVICE_CALLBACK_FAILED;
}

duck_service_status duck_service_stop(duck_service_yard *yard, uint32_t service_id)
{
    duck_service_slot *slot;
    duck_service_stop_fn stop;
    void *context;
    int result;
    if (yard == NULL || service_id == 0u) return DUCK_SERVICE_INVALID_ARGUMENT;

    lock_yard(yard);
    slot = find_service(yard, service_id);
    if (slot == NULL) { unlock_yard(yard); return DUCK_SERVICE_NOT_FOUND; }
    if (slot->state != DUCK_SERVICE_RUNNING) {
        unlock_yard(yard);
        return DUCK_SERVICE_INVALID_STATE;
    }
    if (has_running_dependents(yard, service_id)) {
        unlock_yard(yard);
        return DUCK_SERVICE_DEPENDENTS_ACTIVE;
    }
    slot->state = (uint8_t)DUCK_SERVICE_STOPPING;
    stop = slot->descriptor.stop;
    context = slot->descriptor.context;
    unlock_yard(yard);

    result = stop(context);
    lock_yard(yard);
    slot = find_service(yard, service_id);
    if (slot == NULL || slot->state != DUCK_SERVICE_STOPPING) {
        unlock_yard(yard);
        return DUCK_SERVICE_INVALID_STATE;
    }
    slot->state = (uint8_t)(result == 0 ? DUCK_SERVICE_STOPPED : DUCK_SERVICE_FAILED);
    if (result != 0 && slot->restart_count < UINT32_MAX) ++slot->restart_count;
    unlock_yard(yard);
    return result == 0 ? DUCK_SERVICE_OK : DUCK_SERVICE_CALLBACK_FAILED;
}

duck_service_status duck_service_restart(duck_service_yard *yard, uint32_t service_id)
{
    duck_service_state state;
    uint32_t restart_count;
    duck_service_status status = duck_service_query(
        yard, service_id, &state, &restart_count
    );
    (void)restart_count;
    if (status != DUCK_SERVICE_OK) return status;
    if (state == DUCK_SERVICE_RUNNING) {
        status = duck_service_stop(yard, service_id);
        if (status != DUCK_SERVICE_OK) return status;
    }
    return duck_service_start(yard, service_id);
}

duck_service_status duck_service_health_check(duck_service_yard *yard, uint32_t service_id)
{
    duck_service_slot *slot;
    duck_service_health_fn health;
    duck_service_stop_fn stop;
    void *context;
    int result;
    if (yard == NULL || service_id == 0u) return DUCK_SERVICE_INVALID_ARGUMENT;

    lock_yard(yard);
    slot = find_service(yard, service_id);
    if (slot == NULL) { unlock_yard(yard); return DUCK_SERVICE_NOT_FOUND; }
    if (slot->state != DUCK_SERVICE_RUNNING) {
        unlock_yard(yard);
        return DUCK_SERVICE_INVALID_STATE;
    }
    health = slot->descriptor.health;
    if (health == NULL) { unlock_yard(yard); return DUCK_SERVICE_OK; }
    context = slot->descriptor.context;
    unlock_yard(yard);

    result = health(context);
    if (result == 0) return DUCK_SERVICE_OK;

    lock_yard(yard);
    slot = find_service(yard, service_id);
    if (slot == NULL || slot->state != DUCK_SERVICE_RUNNING) {
        unlock_yard(yard);
        return DUCK_SERVICE_INVALID_STATE;
    }
    if (has_running_dependents(yard, service_id)) {
        unlock_yard(yard);
        return DUCK_SERVICE_DEPENDENTS_ACTIVE;
    }
    slot->state = (uint8_t)DUCK_SERVICE_STOPPING;
    stop = slot->descriptor.stop;
    unlock_yard(yard);

    result = stop(context);
    lock_yard(yard);
    slot = find_service(yard, service_id);
    if (slot != NULL && slot->state == DUCK_SERVICE_STOPPING) {
        slot->state = (uint8_t)DUCK_SERVICE_FAILED;
        if (slot->restart_count < UINT32_MAX) ++slot->restart_count;
    }
    unlock_yard(yard);
    return result == 0 ? DUCK_SERVICE_HEALTH_FAILED : DUCK_SERVICE_CALLBACK_FAILED;
}

duck_service_status duck_service_shutdown_all(duck_service_yard *yard)
{
    uint32_t count, index;
    duck_service_status first_error = DUCK_SERVICE_OK;
    if (yard == NULL) return DUCK_SERVICE_INVALID_ARGUMENT;
    lock_yard(yard);
    count = yard->service_count;
    unlock_yard(yard);
    for (index = count; index > 0u; --index) {
        uint32_t service_id;
        duck_service_state state;
        uint32_t restart_count;
        duck_service_status status;
        lock_yard(yard);
        service_id = yard->services[index - 1u].descriptor.service_id;
        unlock_yard(yard);
        status = duck_service_query(yard, service_id, &state, &restart_count);
        (void)restart_count;
        if (status != DUCK_SERVICE_OK || state != DUCK_SERVICE_RUNNING) continue;
        status = duck_service_stop(yard, service_id);
        if (status != DUCK_SERVICE_OK && first_error == DUCK_SERVICE_OK)
            first_error = status;
    }
    return first_error;
}

duck_service_status duck_service_query(
    duck_service_yard *yard, uint32_t service_id,
    duck_service_state *state, uint32_t *restart_count
)
{
    duck_service_slot *slot;
    if (yard == NULL || service_id == 0u || state == NULL || restart_count == NULL)
        return DUCK_SERVICE_INVALID_ARGUMENT;
    lock_yard(yard);
    slot = find_service(yard, service_id);
    if (slot == NULL) {
        unlock_yard(yard);
        return DUCK_SERVICE_NOT_FOUND;
    }
    *state = (duck_service_state)slot->state;
    *restart_count = slot->restart_count;
    unlock_yard(yard);
    return DUCK_SERVICE_OK;
}

int duck_service_yard_invariants_valid(duck_service_yard *yard)
{
    uint32_t index;
    int valid = 1;
    if (yard == NULL) return 0;
    lock_yard(yard);
    if (yard->service_count > DUCK_SERVICE_YARD_MAX_SERVICES) valid = 0;
    for (index = 0u; valid != 0 && index < yard->service_count; ++index) {
        const duck_service_slot *slot = &yard->services[index];
        uint32_t dependency;
        if (slot->descriptor.service_id == 0u ||
            slot->state < DUCK_SERVICE_STOPPED || slot->state > DUCK_SERVICE_FAILED ||
            slot->descriptor.dependency_count > DUCK_SERVICE_YARD_MAX_DEPENDENCIES)
            valid = 0;
        for (dependency = 0u; valid != 0 &&
             dependency < slot->descriptor.dependency_count; ++dependency) {
            uint32_t check;
            int found = 0;
            for (check = 0u; check < yard->service_count; ++check) {
                if (yard->services[check].descriptor.service_id ==
                    slot->descriptor.dependencies[dependency]) {
                    found = 1;
                    break;
                }
            }
            if (found == 0) valid = 0;
        }
    }
    unlock_yard(yard);
    return valid;
}

const char *duck_service_status_name(duck_service_status status)
{
    switch (status) {
    case DUCK_SERVICE_OK: return "ok";
    case DUCK_SERVICE_INVALID_ARGUMENT: return "invalid argument";
    case DUCK_SERVICE_INVALID_DESCRIPTOR: return "invalid service descriptor";
    case DUCK_SERVICE_DUPLICATE_ID: return "duplicate service id";
    case DUCK_SERVICE_NOT_FOUND: return "service not found";
    case DUCK_SERVICE_CAPACITY: return "service registry capacity exhausted";
    case DUCK_SERVICE_DEPENDENCY_MISSING: return "service dependency is not registered";
    case DUCK_SERVICE_DEPENDENCY_NOT_READY: return "service dependency is not running";
    case DUCK_SERVICE_DEPENDENTS_ACTIVE: return "active dependent services prevent stop";
    case DUCK_SERVICE_CAPABILITY_DENIED: return "service capability denied";
    case DUCK_SERVICE_INVALID_STATE: return "invalid service state";
    case DUCK_SERVICE_CALLBACK_FAILED: return "service lifecycle callback failed";
    case DUCK_SERVICE_RESTART_LIMIT: return "service restart limit reached";
    case DUCK_SERVICE_HEALTH_FAILED: return "service health check failed";
    default: return "unknown service status";
    }
}
