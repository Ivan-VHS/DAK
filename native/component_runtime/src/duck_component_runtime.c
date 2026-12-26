#include "duck_component_runtime.h"

#include <stddef.h>
#if defined(_MSC_VER)
#include <intrin.h>
#endif

static void lock_runtime(duck_component_runtime *runtime)
{
#if defined(_MSC_VER)
    while (_InterlockedExchange((volatile long *)&runtime->lock_word, 1L) != 0L) {
#else
    while (__atomic_exchange_n(&runtime->lock_word, 1u, __ATOMIC_ACQUIRE) != 0u) {
#endif
#if defined(_MSC_VER)
        _mm_pause();
#else
        __asm__ volatile ("pause");
#endif
    }
}

static void unlock_runtime(duck_component_runtime *runtime)
{
#if defined(_MSC_VER)
    (void)_InterlockedExchange((volatile long *)&runtime->lock_word, 0L);
#else
    __atomic_store_n(&runtime->lock_word, 0u, __ATOMIC_RELEASE);
#endif
}

static int text_field_valid(const char *text, size_t capacity)
{
    size_t index;
    if (text == NULL || text[0] == '\0') return 0;
    for (index = 0u; index < capacity; ++index) {
        const unsigned char ch = (unsigned char)text[index];
        if (ch == '\0') return 1;
        if (ch < 0x20u || ch > 0x7eu) return 0;
    }
    return 0;
}

static duck_component_slot *find_slot(duck_component_runtime *runtime, uint32_t id)
{
    uint32_t index;
    for (index = 0u; index < runtime->component_count; ++index) {
        duck_component_slot *slot = &runtime->components[index];
        if (slot->state != DUCK_COMPONENT_EMPTY &&
            slot->manifest.component_id == id) return slot;
    }
    return NULL;
}

static void copy_manifest(duck_component_manifest_v1 *destination,
                          const duck_component_manifest_v1 *source)
{
    uint8_t *out = (uint8_t *)destination;
    const uint8_t *in = (const uint8_t *)source;
    size_t index;
    for (index = 0u; index < sizeof(*destination); ++index) out[index] = in[index];
}

static int manifest_valid(const duck_component_manifest_v1 *manifest)
{
    size_t index;
    if (manifest == NULL ||
        manifest->abi_version != DUCK_COMPONENT_ABI_VERSION ||
        manifest->struct_size != (uint32_t)sizeof(*manifest) ||
        manifest->component_id == 0u ||
        !text_field_valid(manifest->name, sizeof(manifest->name)) ||
        !text_field_valid(manifest->version, sizeof(manifest->version)) ||
        manifest->signature_length == 0u ||
        manifest->signature_length > DUCK_COMPONENT_SIGNATURE_BYTES ||
        manifest->reserved != 0u || manifest->start == NULL || manifest->stop == NULL)
        return 0;
    for (index = 0u; index < DUCK_COMPONENT_HASH_BYTES; ++index)
        if (manifest->artifact_hash[index] != 0u) break;
    return index != DUCK_COMPONENT_HASH_BYTES;
}

duck_component_status duck_component_runtime_init(
    duck_component_runtime *runtime,
    duck_component_verify_fn verifier,
    void *verifier_context
)
{
    uint8_t *bytes;
    size_t index;
    if (runtime == NULL || verifier == NULL) return DUCK_COMPONENT_INVALID_ARGUMENT;
    bytes = (uint8_t *)runtime;
    for (index = 0u; index < sizeof(*runtime); ++index) bytes[index] = 0u;
    runtime->verifier = verifier;
    runtime->verifier_context = verifier_context;
    runtime->next_generation = 1u;
    runtime->initialized = 1u;
    return DUCK_COMPONENT_OK;
}

duck_component_status duck_component_register(
    duck_component_runtime *runtime,
    const duck_component_manifest_v1 *manifest,
    uint64_t granted_capabilities,
    uint64_t *generation
)
{
    duck_component_slot *slot;
    duck_component_manifest_v1 candidate;
    if (generation != NULL) *generation = 0u;
    if (runtime == NULL || runtime->initialized == 0u ||
        generation == NULL || manifest == NULL)
        return DUCK_COMPONENT_BAD_MANIFEST;

    /* Snapshot metadata before validation/signature verification to avoid TOCTOU. */
    copy_manifest(&candidate, manifest);
    if (!manifest_valid(&candidate)) return DUCK_COMPONENT_BAD_MANIFEST;
    if ((candidate.required_capabilities & granted_capabilities) !=
        candidate.required_capabilities) return DUCK_COMPONENT_CAPABILITY_DENIED;
    if (!runtime->verifier(runtime->verifier_context, candidate.artifact_hash,
                           candidate.signature, candidate.signature_length))
        return DUCK_COMPONENT_SIGNATURE_REJECTED;

    lock_runtime(runtime);
    if (find_slot(runtime, candidate.component_id) != NULL) {
        unlock_runtime(runtime);
        return DUCK_COMPONENT_DUPLICATE_ID;
    }
    slot = NULL;
    {
        uint32_t index;
        for (index = 0u; index < runtime->component_count; ++index) {
            if (runtime->components[index].state == DUCK_COMPONENT_EMPTY) {
                slot = &runtime->components[index];
                break;
            }
        }
        if (slot == NULL && runtime->component_count < DUCK_COMPONENT_MAX_COMPONENTS)
            slot = &runtime->components[runtime->component_count++];
    }
    if (slot == NULL || runtime->next_generation == UINT64_MAX) {
        unlock_runtime(runtime);
        return DUCK_COMPONENT_CAPACITY_EXHAUSTED;
    }
    copy_manifest(&slot->manifest, &candidate);
    slot->generation = runtime->next_generation++;
    slot->state = (uint8_t)DUCK_COMPONENT_VERIFIED;
    *generation = slot->generation;
    unlock_runtime(runtime);
    return DUCK_COMPONENT_OK;
}

duck_component_status duck_component_start(duck_component_runtime *runtime, uint32_t component_id)
{
    duck_component_slot *slot;
    duck_component_start_fn start;
    void *context;
    int result;
    if (runtime == NULL || runtime->initialized == 0u || component_id == 0u)
        return DUCK_COMPONENT_INVALID_ARGUMENT;
    lock_runtime(runtime);
    slot = find_slot(runtime, component_id);
    if (slot == NULL) { unlock_runtime(runtime); return DUCK_COMPONENT_NOT_FOUND; }
    if (slot->state != DUCK_COMPONENT_VERIFIED && slot->state != DUCK_COMPONENT_FAILED) {
        unlock_runtime(runtime); return DUCK_COMPONENT_INVALID_STATE;
    }
    slot->state = (uint8_t)DUCK_COMPONENT_STARTING;
    start = slot->manifest.start;
    context = slot->manifest.context;
    unlock_runtime(runtime);

    result = start(context);
    lock_runtime(runtime);
    slot = find_slot(runtime, component_id);
    if (slot == NULL || slot->state != DUCK_COMPONENT_STARTING) {
        unlock_runtime(runtime);
        return DUCK_COMPONENT_INVALID_STATE;
    }
    slot->state = result == 0 ? DUCK_COMPONENT_RUNNING : DUCK_COMPONENT_FAILED;
    unlock_runtime(runtime);
    return result == 0 ? DUCK_COMPONENT_OK : DUCK_COMPONENT_LIFECYCLE_FAILED;
}

duck_component_status duck_component_stop(duck_component_runtime *runtime, uint32_t component_id)
{
    duck_component_slot *slot;
    duck_component_stop_fn stop;
    void *context;
    int result;
    if (runtime == NULL || runtime->initialized == 0u || component_id == 0u)
        return DUCK_COMPONENT_INVALID_ARGUMENT;
    lock_runtime(runtime);
    slot = find_slot(runtime, component_id);
    if (slot == NULL) { unlock_runtime(runtime); return DUCK_COMPONENT_NOT_FOUND; }
    if (slot->state != DUCK_COMPONENT_RUNNING) {
        unlock_runtime(runtime); return DUCK_COMPONENT_INVALID_STATE;
    }
    slot->state = (uint8_t)DUCK_COMPONENT_STOPPING;
    stop = slot->manifest.stop;
    context = slot->manifest.context;
    unlock_runtime(runtime);

    result = stop(context);
    lock_runtime(runtime);
    slot = find_slot(runtime, component_id);
    if (slot == NULL || slot->state != DUCK_COMPONENT_STOPPING) {
        unlock_runtime(runtime);
        return DUCK_COMPONENT_INVALID_STATE;
    }
    slot->state = result == 0 ? DUCK_COMPONENT_VERIFIED : DUCK_COMPONENT_FAILED;
    unlock_runtime(runtime);
    return result == 0 ? DUCK_COMPONENT_OK : DUCK_COMPONENT_LIFECYCLE_FAILED;
}

duck_component_status duck_component_unregister(duck_component_runtime *runtime, uint32_t component_id)
{
    uint32_t index;
    if (runtime == NULL || runtime->initialized == 0u || component_id == 0u)
        return DUCK_COMPONENT_INVALID_ARGUMENT;
    lock_runtime(runtime);
    for (index = 0u; index < runtime->component_count; ++index) {
        duck_component_slot *slot = &runtime->components[index];
        if (slot->manifest.component_id != component_id ||
            slot->state == DUCK_COMPONENT_EMPTY) continue;
        if (slot->state == DUCK_COMPONENT_RUNNING ||
            slot->state == DUCK_COMPONENT_STARTING ||
            slot->state == DUCK_COMPONENT_STOPPING) {
            unlock_runtime(runtime);
            return DUCK_COMPONENT_INVALID_STATE;
        }
        slot->state = (uint8_t)DUCK_COMPONENT_EMPTY;
        unlock_runtime(runtime);
        return DUCK_COMPONENT_OK;
    }
    unlock_runtime(runtime);
    return DUCK_COMPONENT_NOT_FOUND;
}

duck_component_status duck_component_query(
    duck_component_runtime *runtime, uint32_t component_id,
    duck_component_state *state, uint64_t *generation
)
{
    uint32_t index;
    if (runtime == NULL || runtime->initialized == 0u || component_id == 0u ||
        state == NULL || generation == NULL) return DUCK_COMPONENT_INVALID_ARGUMENT;
    lock_runtime(runtime);
    for (index = 0u; index < runtime->component_count; ++index) {
        const duck_component_slot *slot = &runtime->components[index];
        if (slot->manifest.component_id == component_id &&
            slot->state != DUCK_COMPONENT_EMPTY) {
            *state = (duck_component_state)slot->state;
            *generation = slot->generation;
            unlock_runtime(runtime);
            return DUCK_COMPONENT_OK;
        }
    }
    unlock_runtime(runtime);
    return DUCK_COMPONENT_NOT_FOUND;
}

const char *duck_component_status_name(duck_component_status status)
{
    switch (status) {
    case DUCK_COMPONENT_OK: return "ok";
    case DUCK_COMPONENT_INVALID_ARGUMENT: return "invalid argument";
    case DUCK_COMPONENT_BAD_MANIFEST: return "invalid component manifest";
    case DUCK_COMPONENT_SIGNATURE_REJECTED: return "component signature rejected";
    case DUCK_COMPONENT_CAPABILITY_DENIED: return "component capability denied";
    case DUCK_COMPONENT_CAPACITY_EXHAUSTED: return "component registry full";
    case DUCK_COMPONENT_DUPLICATE_ID: return "duplicate component id";
    case DUCK_COMPONENT_NOT_FOUND: return "component not found";
    case DUCK_COMPONENT_INVALID_STATE: return "invalid component lifecycle state";
    case DUCK_COMPONENT_LIFECYCLE_FAILED: return "component lifecycle callback failed";
    default: return "unknown component status";
    }
}
