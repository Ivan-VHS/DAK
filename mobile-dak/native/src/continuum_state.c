#include <dak/continuum_state.h>

#include <math.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <windows.h>
#else
#include <sched.h>
#endif

struct dak_global_state_store {
    atomic_uint active_slot;
    atomic_uint readers[2];
    atomic_bool writer_locked;
    dak_global_state_v1 slots[2];
};

typedef void (*dak_state_mutator)(dak_global_state_v1 *state, const void *context);

static void dak_yield_thread(void)
{
#if defined(_WIN32)
    (void)SwitchToThread();
#else
    (void)sched_yield();
#endif
}

static void dak_lock_writer(dak_global_state_store *store)
{
    bool expected = false;
    while (!atomic_compare_exchange_weak_explicit(
        &store->writer_locked, &expected, true,
        memory_order_acquire, memory_order_relaxed)) {
        expected = false;
        dak_yield_thread();
    }
}

static void dak_unlock_writer(dak_global_state_store *store)
{
    atomic_store_explicit(&store->writer_locked, false, memory_order_release);
}

static int dak_valid_provider_status(uint32_t status)
{
    return status <= (uint32_t)DAK_PROVIDER_FAILED;
}

static void dak_recompute_layout(dak_global_state_v1 *state)
{
    const dak_device_context_v1 *device = &state->device;
    dak_layout_policy_v1 layout = {0};

    if (device->status != (uint32_t)DAK_PROVIDER_AVAILABLE ||
        (device->valid_fields & (DAK_DEVICE_FIELD_DISPLAY | DAK_DEVICE_FIELD_DENSITY)) !=
            (DAK_DEVICE_FIELD_DISPLAY | DAK_DEVICE_FIELD_DENSITY) ||
        device->width_px == 0u || device->height_px == 0u || device->density_dpi == 0u) {
        layout.form_factor = (uint32_t)DAK_FORM_FACTOR_UNKNOWN;
        layout.max_expanded_k3_depth = 1u;
        layout.grid_columns = 2u;
        layout.touch_target_dp = 48u;
        state->layout = layout;
        return;
    }

    const uint64_t width_dp =
        ((uint64_t)device->width_px * UINT64_C(160)) / (uint64_t)device->density_dpi;

    if ((device->valid_fields & DAK_DEVICE_FIELD_KEYBOARD) != 0u &&
        device->hardware_keyboard != 0u && width_dp >= UINT64_C(600)) {
        layout.form_factor = (uint32_t)DAK_FORM_FACTOR_DESKTOP;
    } else if (width_dp >= UINT64_C(840)) {
        layout.form_factor = (uint32_t)DAK_FORM_FACTOR_DESKTOP;
    } else if (width_dp >= UINT64_C(600)) {
        layout.form_factor = (uint32_t)DAK_FORM_FACTOR_TABLET;
    } else {
        layout.form_factor = (uint32_t)DAK_FORM_FACTOR_PHONE;
    }

    switch ((dak_form_factor)layout.form_factor) {
    case DAK_FORM_FACTOR_PHONE:
        layout.max_expanded_k3_depth = 1u;
        layout.grid_columns = 2u;
        layout.touch_target_dp = 48u;
        break;
    case DAK_FORM_FACTOR_TABLET:
        layout.max_expanded_k3_depth = 2u;
        layout.grid_columns = 3u;
        layout.touch_target_dp = 44u;
        break;
    case DAK_FORM_FACTOR_DESKTOP:
        layout.max_expanded_k3_depth = 4u;
        layout.grid_columns = 4u;
        layout.touch_target_dp = 36u;
        break;
    default:
        layout.max_expanded_k3_depth = 1u;
        layout.grid_columns = 2u;
        layout.touch_target_dp = 48u;
        break;
    }

    if ((device->valid_fields & DAK_DEVICE_FIELD_REDUCED_MOTION) != 0u) {
        layout.reduce_motion = device->reduce_motion != 0u ? 1u : 0u;
    }

    state->layout = layout;
}

static void dak_recompute_render_budget(dak_global_state_v1 *state)
{
    uint32_t complexity = 1000u;
    uint32_t reasons = 0u;
    const dak_processor_snapshot_v1 *processor = &state->processor;
    const dak_device_context_v1 *device = &state->device;

    if (processor->status == (uint32_t)DAK_PROVIDER_AVAILABLE &&
        (processor->valid_fields & DAK_PROCESSOR_FIELD_CPU_LOAD) != 0u) {
        if (processor->cpu_load_permille >= 950u) {
            complexity = 500u;
            reasons |= DAK_RENDER_REASON_CPU_PRESSURE;
        } else if (processor->cpu_load_permille >= 900u) {
            complexity = 700u;
            reasons |= DAK_RENDER_REASON_CPU_PRESSURE;
        } else if (processor->cpu_load_permille >= 800u) {
            complexity = 850u;
            reasons |= DAK_RENDER_REASON_CPU_PRESSURE;
        }
    }

    if (device->status == (uint32_t)DAK_PROVIDER_AVAILABLE) {
        if ((device->valid_fields & DAK_DEVICE_FIELD_THERMAL) != 0u) {
            uint32_t thermal_budget = 1000u;
            switch ((dak_thermal_state)device->thermal_state) {
            case DAK_THERMAL_MODERATE:
                thermal_budget = 850u;
                break;
            case DAK_THERMAL_SERIOUS:
                thermal_budget = 650u;
                break;
            case DAK_THERMAL_CRITICAL:
                thermal_budget = 400u;
                break;
            case DAK_THERMAL_EMERGENCY:
                thermal_budget = 250u;
                break;
            case DAK_THERMAL_SHUTDOWN:
                thermal_budget = 100u;
                break;
            case DAK_THERMAL_UNKNOWN:
            case DAK_THERMAL_NORMAL:
            default:
                thermal_budget = 1000u;
                break;
            }
            if (thermal_budget < complexity) {
                complexity = thermal_budget;
                reasons |= DAK_RENDER_REASON_THERMAL;
            } else if (thermal_budget < 1000u) {
                reasons |= DAK_RENDER_REASON_THERMAL;
            }
        }

        if ((device->valid_fields & DAK_DEVICE_FIELD_BATTERY) != 0u &&
            device->charging == 0u && device->battery_percent <= 10u) {
            if (complexity > 700u) {
                complexity = 700u;
            }
            reasons |= DAK_RENDER_REASON_LOW_BATTERY;
        }
    }

    state->render_budget.complexity_permille = complexity;
    state->render_budget.reason_mask = reasons;
    if (complexity >= 850u) {
        state->render_budget.target_frame_rate_hz = 60u;
    } else if (complexity >= 650u) {
        state->render_budget.target_frame_rate_hz = 45u;
    } else if (complexity >= 350u) {
        state->render_budget.target_frame_rate_hz = 30u;
    } else {
        state->render_budget.target_frame_rate_hz = 15u;
    }
}

static void dak_recompute_derived(dak_global_state_v1 *state)
{
    dak_recompute_layout(state);
    dak_recompute_render_budget(state);
}

static dak_continuum_result dak_commit_mutation(
    dak_global_state_store *store,
    dak_state_mutator mutator,
    const void *context,
    uint64_t timestamp_ns)
{
    uint32_t active;
    uint32_t target;
    dak_global_state_v1 *next;

    if (store == NULL || mutator == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    dak_lock_writer(store);
    active = atomic_load_explicit(&store->active_slot, memory_order_acquire);
    target = active ^ 1u;

    while (atomic_load_explicit(&store->readers[target], memory_order_acquire) != 0u) {
        dak_yield_thread();
    }

    if (store->slots[active].generation == UINT64_MAX) {
        dak_unlock_writer(store);
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }

    next = &store->slots[target];
    memcpy(next, &store->slots[active], sizeof(*next));
    mutator(next, context);
    next->generation = store->slots[active].generation + 1u;
    if (timestamp_ns != 0u) {
        next->updated_at_ns = timestamp_ns;
    }
    next->abi_version = DAK_CONTINUUM_ABI_VERSION;
    next->struct_size = (uint32_t)sizeof(*next);
    dak_recompute_derived(next);
    atomic_store_explicit(&store->active_slot, target, memory_order_release);
    dak_unlock_writer(store);
    return DAK_CONTINUUM_OK;
}

static int dak_validate_processor(const dak_processor_snapshot_v1 *snapshot)
{
    const uint32_t allowed =
        DAK_PROCESSOR_FIELD_CPU_LOAD |
        DAK_PROCESSOR_FIELD_LOGICAL_CPUS |
        DAK_PROCESSOR_FIELD_MEMORY |
        DAK_PROCESSOR_FIELD_TEMPERATURE;

    if (snapshot == NULL || snapshot->struct_size != sizeof(*snapshot) ||
        !dak_valid_provider_status(snapshot->status) ||
        (snapshot->valid_fields & ~allowed) != 0u) {
        return 0;
    }
    if ((snapshot->valid_fields & DAK_PROCESSOR_FIELD_CPU_LOAD) != 0u &&
        snapshot->cpu_load_permille > 1000u) {
        return 0;
    }
    if ((snapshot->valid_fields & DAK_PROCESSOR_FIELD_LOGICAL_CPUS) != 0u &&
        (snapshot->logical_cpu_count == 0u || snapshot->logical_cpu_count > 4096u)) {
        return 0;
    }
    if ((snapshot->valid_fields & DAK_PROCESSOR_FIELD_MEMORY) != 0u &&
        (snapshot->memory_total_bytes == 0u ||
         snapshot->memory_available_bytes > snapshot->memory_total_bytes)) {
        return 0;
    }
    if ((snapshot->valid_fields & DAK_PROCESSOR_FIELD_TEMPERATURE) != 0u &&
        (snapshot->cpu_temperature_millic < -40000 ||
         snapshot->cpu_temperature_millic > 150000)) {
        return 0;
    }
    return 1;
}

static int dak_validate_audio(const dak_audio_snapshot_v1 *snapshot)
{
    const uint32_t allowed =
        DAK_AUDIO_FIELD_FORMAT |
        DAK_AUDIO_FIELD_POSITION |
        DAK_AUDIO_FIELD_LEVELS |
        DAK_AUDIO_FIELD_BUFFER_TOKEN;

    if (snapshot == NULL || snapshot->struct_size != sizeof(*snapshot) ||
        !dak_valid_provider_status(snapshot->status) ||
        (snapshot->valid_fields & ~allowed) != 0u) {
        return 0;
    }
    if ((snapshot->valid_fields & DAK_AUDIO_FIELD_FORMAT) != 0u &&
        (snapshot->sample_rate_hz < 8000u || snapshot->sample_rate_hz > 384000u ||
         snapshot->channels == 0u || snapshot->channels > 8u)) {
        return 0;
    }
    if ((snapshot->valid_fields & DAK_AUDIO_FIELD_LEVELS) != 0u &&
        (!isfinite(snapshot->peak) || !isfinite(snapshot->rms) ||
         snapshot->peak < 0.0 || snapshot->rms < 0.0)) {
        return 0;
    }
    if ((snapshot->valid_fields & DAK_AUDIO_FIELD_BUFFER_TOKEN) != 0u &&
        (snapshot->buffer_token == 0u || snapshot->buffer_generation == 0u)) {
        return 0;
    }
    return 1;
}

static int dak_validate_math(const dak_math_snapshot_v1 *snapshot)
{
    const uint32_t allowed = DAK_MATH_FIELD_VALUE_I64 | DAK_MATH_FIELD_STRUCTURE;

    if (snapshot == NULL || snapshot->struct_size != sizeof(*snapshot) ||
        !dak_valid_provider_status(snapshot->status) ||
        (snapshot->valid_fields & ~allowed) != 0u) {
        return 0;
    }
    if ((snapshot->valid_fields & DAK_MATH_FIELD_STRUCTURE) != 0u &&
        (snapshot->radix != DAK_CONTINUUM_K3_RADIX ||
         snapshot->depth == 0u || snapshot->depth > 64u ||
         snapshot->coefficient_count == 0u || snapshot->coefficient_count > 64u)) {
        return 0;
    }
    if ((snapshot->valid_fields & DAK_MATH_FIELD_VALUE_I64) != 0u &&
        snapshot->radix != DAK_CONTINUUM_K3_RADIX) {
        return 0;
    }
    return 1;
}

static int dak_validate_evidence(const dak_evidence_snapshot_v1 *snapshot)
{
    const uint32_t allowed = DAK_EVIDENCE_FIELD_COUNTS | DAK_EVIDENCE_FIELD_DIGEST;

    return snapshot != NULL &&
        snapshot->struct_size == sizeof(*snapshot) &&
        dak_valid_provider_status(snapshot->status) &&
        (snapshot->valid_fields & ~allowed) == 0u;
}

static int dak_validate_policy(const dak_policy_snapshot_v1 *snapshot)
{
    return snapshot != NULL &&
        snapshot->struct_size == sizeof(*snapshot) &&
        dak_valid_provider_status(snapshot->status) &&
        snapshot->decision <= (uint32_t)DAK_POLICY_DEFER;
}

static int dak_validate_device(const dak_device_context_v1 *context)
{
    const uint32_t allowed =
        DAK_DEVICE_FIELD_DISPLAY |
        DAK_DEVICE_FIELD_DENSITY |
        DAK_DEVICE_FIELD_KEYBOARD |
        DAK_DEVICE_FIELD_POINTER |
        DAK_DEVICE_FIELD_EXTERNAL_DISPLAY |
        DAK_DEVICE_FIELD_BATTERY |
        DAK_DEVICE_FIELD_THERMAL |
        DAK_DEVICE_FIELD_REDUCED_MOTION;

    if (context == NULL || context->struct_size != sizeof(*context) ||
        !dak_valid_provider_status(context->status) ||
        (context->valid_fields & ~allowed) != 0u) {
        return 0;
    }
    if ((context->valid_fields & DAK_DEVICE_FIELD_DISPLAY) != 0u &&
        (context->width_px == 0u || context->height_px == 0u ||
         context->width_px > 32768u || context->height_px > 32768u)) {
        return 0;
    }
    if ((context->valid_fields & DAK_DEVICE_FIELD_DENSITY) != 0u &&
        (context->density_dpi < 40u || context->density_dpi > 1000u)) {
        return 0;
    }
    if ((context->valid_fields & DAK_DEVICE_FIELD_BATTERY) != 0u &&
        (context->battery_percent > 100u || context->charging > 1u)) {
        return 0;
    }
    if ((context->valid_fields & DAK_DEVICE_FIELD_THERMAL) != 0u &&
        context->thermal_state > (uint32_t)DAK_THERMAL_SHUTDOWN) {
        return 0;
    }
    if (((context->valid_fields & DAK_DEVICE_FIELD_KEYBOARD) != 0u &&
         context->hardware_keyboard > 1u) ||
        ((context->valid_fields & DAK_DEVICE_FIELD_POINTER) != 0u &&
         context->pointing_device > 1u) ||
        ((context->valid_fields & DAK_DEVICE_FIELD_EXTERNAL_DISPLAY) != 0u &&
         context->external_display > 1u) ||
        ((context->valid_fields & DAK_DEVICE_FIELD_REDUCED_MOTION) != 0u &&
         context->reduce_motion > 1u)) {
        return 0;
    }
    return 1;
}

static void dak_mutate_processor(dak_global_state_v1 *state, const void *context)
{
    state->processor = *(const dak_processor_snapshot_v1 *)context;
}

static void dak_mutate_audio(dak_global_state_v1 *state, const void *context)
{
    state->audio = *(const dak_audio_snapshot_v1 *)context;
}

static void dak_mutate_math(dak_global_state_v1 *state, const void *context)
{
    state->math = *(const dak_math_snapshot_v1 *)context;
    if ((state->math.valid_fields & DAK_MATH_FIELD_VALUE_I64) != 0u) {
        state->math.depth = dak_k3_depth_i64(state->math.value_i64);
        state->math.valid_fields |= DAK_MATH_FIELD_STRUCTURE;
        state->math.coefficient_count = state->math.depth;
    }
}

static void dak_mutate_evidence(dak_global_state_v1 *state, const void *context)
{
    state->evidence = *(const dak_evidence_snapshot_v1 *)context;
}

static void dak_mutate_policy(dak_global_state_v1 *state, const void *context)
{
    state->policy = *(const dak_policy_snapshot_v1 *)context;
}

static void dak_mutate_device(dak_global_state_v1 *state, const void *context)
{
    state->device = *(const dak_device_context_v1 *)context;
}

dak_global_state_store *dak_global_state_create(uint64_t session_epoch)
{
    dak_global_state_store *store;

    if (session_epoch == 0u) {
        return NULL;
    }

    store = (dak_global_state_store *)calloc(1u, sizeof(*store));
    if (store == NULL) {
        return NULL;
    }

    atomic_init(&store->active_slot, 0u);
    atomic_init(&store->readers[0], 0u);
    atomic_init(&store->readers[1], 0u);
    atomic_init(&store->writer_locked, false);

    for (size_t index = 0u; index < 2u; ++index) {
        dak_global_state_v1 *initial = &store->slots[index];
        initial->abi_version = DAK_CONTINUUM_ABI_VERSION;
        initial->struct_size = (uint32_t)sizeof(*initial);
        initial->session_epoch = session_epoch;
        initial->processor.status = (uint32_t)DAK_PROVIDER_UNKNOWN;
        initial->audio.status = (uint32_t)DAK_PROVIDER_UNKNOWN;
        initial->math.status = (uint32_t)DAK_PROVIDER_UNKNOWN;
        initial->evidence.status = (uint32_t)DAK_PROVIDER_UNKNOWN;
        initial->policy.status = (uint32_t)DAK_PROVIDER_UNKNOWN;
        initial->device.status = (uint32_t)DAK_PROVIDER_UNKNOWN;
        initial->layout.form_factor = (uint32_t)DAK_FORM_FACTOR_UNKNOWN;
        initial->layout.max_expanded_k3_depth = 1u;
        initial->layout.grid_columns = 2u;
        initial->layout.touch_target_dp = 48u;
        initial->render_budget.complexity_permille = 1000u;
        initial->render_budget.target_frame_rate_hz = 60u;
    }

    return store;
}

void dak_global_state_destroy(dak_global_state_store *store)
{
    if (store == NULL) {
        return;
    }

    dak_lock_writer(store);
    while (atomic_load_explicit(&store->readers[0], memory_order_acquire) != 0u ||
           atomic_load_explicit(&store->readers[1], memory_order_acquire) != 0u) {
        dak_yield_thread();
    }
    dak_unlock_writer(store);
    memset(store, 0, sizeof(*store));
    free(store);
}

dak_continuum_result dak_global_state_acquire(
    dak_global_state_store *store,
    dak_global_state_view *out_view)
{
    if (store == NULL || out_view == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    memset(out_view, 0, sizeof(*out_view));

    for (;;) {
        const uint32_t slot = atomic_load_explicit(&store->active_slot, memory_order_acquire);
        uint32_t readers = atomic_load_explicit(&store->readers[slot], memory_order_relaxed);

        for (;;) {
            if (readers == UINT32_MAX) {
                return DAK_CONTINUUM_OUT_OF_RANGE;
            }
            if (atomic_compare_exchange_weak_explicit(
                &store->readers[slot], &readers, readers + 1u,
                memory_order_acq_rel, memory_order_relaxed)) {
                break;
            }
        }

        if (atomic_load_explicit(&store->active_slot, memory_order_acquire) == slot) {
            out_view->snapshot = &store->slots[slot];
            out_view->store = store;
            out_view->slot = slot;
            return DAK_CONTINUUM_OK;
        }

        (void)atomic_fetch_sub_explicit(&store->readers[slot], 1u, memory_order_release);
    }
}

dak_continuum_result dak_global_state_release(dak_global_state_view *view)
{
    dak_global_state_store *store;

    if (view == NULL || view->store == NULL || view->snapshot == NULL || view->slot > 1u) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    store = view->store;
    if (view->snapshot != &store->slots[view->slot]) {
        return DAK_CONTINUUM_STALE_VIEW;
    }
    if (atomic_load_explicit(&store->readers[view->slot], memory_order_relaxed) == 0u) {
        return DAK_CONTINUUM_STALE_VIEW;
    }

    (void)atomic_fetch_sub_explicit(&store->readers[view->slot], 1u, memory_order_release);
    memset(view, 0, sizeof(*view));
    return DAK_CONTINUUM_OK;
}

dak_continuum_result dak_global_state_release_snapshot(
    dak_global_state_store *store,
    const dak_global_state_v1 *snapshot)
{
    if (store == NULL || snapshot == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    for (uint32_t slot = 0u; slot < 2u; ++slot) {
        if (snapshot == &store->slots[slot]) {
            uint32_t readers = atomic_load_explicit(&store->readers[slot], memory_order_relaxed);
            if (readers == 0u) {
                return DAK_CONTINUUM_STALE_VIEW;
            }
            (void)atomic_fetch_sub_explicit(&store->readers[slot], 1u, memory_order_release);
            return DAK_CONTINUUM_OK;
        }
    }
    return DAK_CONTINUUM_STALE_VIEW;
}

dak_continuum_result dak_global_state_publish_processor(
    dak_global_state_store *store,
    const dak_processor_snapshot_v1 *snapshot)
{
    if (store == NULL || snapshot == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    if (snapshot->struct_size != sizeof(*snapshot)) {
        return DAK_CONTINUUM_ABI_MISMATCH;
    }
    if (!dak_validate_processor(snapshot)) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
    return dak_commit_mutation(store, dak_mutate_processor, snapshot, snapshot->source_timestamp_ns);
}

dak_continuum_result dak_global_state_publish_audio(
    dak_global_state_store *store,
    const dak_audio_snapshot_v1 *snapshot)
{
    if (store == NULL || snapshot == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    if (snapshot->struct_size != sizeof(*snapshot)) {
        return DAK_CONTINUUM_ABI_MISMATCH;
    }
    if (!dak_validate_audio(snapshot)) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
    return dak_commit_mutation(store, dak_mutate_audio, snapshot, snapshot->source_timestamp_ns);
}

dak_continuum_result dak_global_state_publish_math(
    dak_global_state_store *store,
    const dak_math_snapshot_v1 *snapshot)
{
    if (store == NULL || snapshot == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    if (snapshot->struct_size != sizeof(*snapshot)) {
        return DAK_CONTINUUM_ABI_MISMATCH;
    }
    if (!dak_validate_math(snapshot)) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
    return dak_commit_mutation(store, dak_mutate_math, snapshot, snapshot->source_timestamp_ns);
}

dak_continuum_result dak_global_state_publish_evidence(
    dak_global_state_store *store,
    const dak_evidence_snapshot_v1 *snapshot)
{
    if (store == NULL || snapshot == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    if (snapshot->struct_size != sizeof(*snapshot)) {
        return DAK_CONTINUUM_ABI_MISMATCH;
    }
    if (!dak_validate_evidence(snapshot)) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
    return dak_commit_mutation(store, dak_mutate_evidence, snapshot, snapshot->source_timestamp_ns);
}

dak_continuum_result dak_global_state_publish_policy(
    dak_global_state_store *store,
    const dak_policy_snapshot_v1 *snapshot)
{
    if (store == NULL || snapshot == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    if (snapshot->struct_size != sizeof(*snapshot)) {
        return DAK_CONTINUUM_ABI_MISMATCH;
    }
    if (!dak_validate_policy(snapshot)) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
    return dak_commit_mutation(store, dak_mutate_policy, snapshot, snapshot->source_timestamp_ns);
}

dak_continuum_result dak_global_state_publish_device(
    dak_global_state_store *store,
    const dak_device_context_v1 *context)
{
    if (store == NULL || context == NULL) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    if (context->struct_size != sizeof(*context)) {
        return DAK_CONTINUUM_ABI_MISMATCH;
    }
    if (!dak_validate_device(context)) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
    return dak_commit_mutation(store, dak_mutate_device, context, context->source_timestamp_ns);
}

static void dak_mutate_event(dak_global_state_v1 *state, const void *context)
{
    dak_continuum_event_v1 event = *(const dak_continuum_event_v1 *)context;
    const uint32_t index = state->next_event_index;

    event.sequence = state->last_event_sequence + 1u;
    state->events[index] = event;
    state->last_event_sequence = event.sequence;
    state->next_event_index = (index + 1u) % DAK_CONTINUUM_EVENT_CAPACITY;
    if (state->event_count < DAK_CONTINUUM_EVENT_CAPACITY) {
        state->event_count += 1u;
    }
}

dak_continuum_result dak_global_state_publish_event(
    dak_global_state_store *store,
    const dak_continuum_event_v1 *event)
{
    if (store == NULL || event == NULL ||
        event->source < (uint32_t)DAK_PROVIDER_DAK ||
        event->source > (uint32_t)DAK_PROVIDER_REAPER ||
        !dak_valid_provider_status(event->provider_status)) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }

    dak_lock_writer(store);
    const uint32_t active = atomic_load_explicit(&store->active_slot, memory_order_acquire);
    if (store->slots[active].last_event_sequence == UINT64_MAX ||
        store->slots[active].generation == UINT64_MAX) {
        dak_unlock_writer(store);
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }
    dak_unlock_writer(store);

    return dak_commit_mutation(store, dak_mutate_event, event, event->timestamp_ns);
}

dak_continuum_result dak_global_state_read_events(
    const dak_global_state_v1 *snapshot,
    uint64_t after_sequence,
    dak_continuum_event_v1 *out_events,
    size_t out_capacity,
    size_t *out_count,
    uint64_t *out_next_sequence,
    uint64_t *out_dropped_count)
{
    uint64_t first_sequence;
    uint64_t sequence;
    size_t written = 0u;
    uint64_t dropped = 0u;

    if (snapshot == NULL || out_count == NULL || out_next_sequence == NULL ||
        out_dropped_count == NULL || (out_capacity != 0u && out_events == NULL)) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    if (snapshot->abi_version != DAK_CONTINUUM_ABI_VERSION ||
        snapshot->struct_size != sizeof(*snapshot)) {
        return DAK_CONTINUUM_ABI_MISMATCH;
    }
    if (after_sequence > snapshot->last_event_sequence) {
        return DAK_CONTINUUM_OUT_OF_RANGE;
    }

    *out_count = 0u;
    *out_next_sequence = after_sequence;
    *out_dropped_count = 0u;
    if (snapshot->event_count == 0u || out_capacity == 0u ||
        after_sequence == snapshot->last_event_sequence) {
        return DAK_CONTINUUM_OK;
    }

    first_sequence = snapshot->last_event_sequence - (uint64_t)snapshot->event_count + 1u;
    sequence = after_sequence + 1u;
    if (sequence < first_sequence) {
        dropped = first_sequence - sequence;
        sequence = first_sequence;
    }

    while (sequence <= snapshot->last_event_sequence && written < out_capacity) {
        const uint32_t index = (uint32_t)((sequence - 1u) % DAK_CONTINUUM_EVENT_CAPACITY);
        const dak_continuum_event_v1 *candidate = &snapshot->events[index];
        if (candidate->sequence == sequence) {
            out_events[written++] = *candidate;
            *out_next_sequence = sequence;
        } else {
            dropped += 1u;
            *out_next_sequence = sequence;
        }
        if (sequence == UINT64_MAX) {
            break;
        }
        sequence += 1u;
    }

    *out_count = written;
    *out_dropped_count = dropped;
    return DAK_CONTINUUM_OK;
}

uint32_t dak_k3_depth_u64(uint64_t magnitude)
{
    uint32_t depth = 1u;
    while (magnitude >= (uint64_t)DAK_CONTINUUM_K3_RADIX) {
        magnitude /= (uint64_t)DAK_CONTINUUM_K3_RADIX;
        depth += 1u;
    }
    return depth;
}

uint32_t dak_k3_depth_i64(int64_t value)
{
    uint64_t magnitude;
    if (value < 0) {
        magnitude = (uint64_t)(-(value + 1)) + UINT64_C(1);
    } else {
        magnitude = (uint64_t)value;
    }
    return dak_k3_depth_u64(magnitude);
}

int dak_layout_expands_k3_depth(const dak_layout_policy_v1 *policy, uint32_t depth)
{
    return policy != NULL && depth != 0u &&
        depth <= policy->max_expanded_k3_depth &&
        policy->form_factor != (uint32_t)DAK_FORM_FACTOR_UNKNOWN;
}


uint32_t dak_layout_grid_columns_for_width(
    const dak_layout_policy_v1 *policy,
    uint32_t available_width_dp,
    uint32_t min_card_width_dp,
    uint32_t gap_dp)
{
    uint64_t stride;
    uint64_t extent;
    uint64_t columns;

    if (policy == NULL || available_width_dp == 0u ||
        min_card_width_dp == 0u || policy->grid_columns == 0u) {
        return 0u;
    }

    /*
     * QWidget dimensions are logical pixels in Qt's high-DPI model. The
     * caller supplies the matching logical width and a policy ceiling.
     */
    stride = (uint64_t)min_card_width_dp + (uint64_t)gap_dp;
    extent = (uint64_t)available_width_dp + (uint64_t)gap_dp;
    columns = extent / stride;
    if (columns == 0u) {
        columns = 1u;
    }
    if (columns > (uint64_t)policy->grid_columns) {
        columns = (uint64_t)policy->grid_columns;
    }

    return (uint32_t)columns;
}

size_t dak_global_state_size(void)
{
    return sizeof(dak_global_state_v1);
}

size_t dak_global_state_layout_offset_count(void)
{
    return (size_t)DAK_LAYOUT_OFFSET_COUNT;
}

dak_continuum_result dak_global_state_layout_offsets(
    uint32_t *out_offsets,
    size_t capacity)
{
    static const uint32_t offsets[DAK_LAYOUT_OFFSET_COUNT] = {
        (uint32_t)offsetof(dak_global_state_v1, struct_size),
        (uint32_t)offsetof(dak_global_state_v1, generation),
        (uint32_t)offsetof(dak_global_state_v1, session_epoch),
        (uint32_t)offsetof(dak_global_state_v1, updated_at_ns),
        (uint32_t)(offsetof(dak_global_state_v1, processor) + offsetof(dak_processor_snapshot_v1, status)),
        (uint32_t)(offsetof(dak_global_state_v1, processor) + offsetof(dak_processor_snapshot_v1, valid_fields)),
        (uint32_t)(offsetof(dak_global_state_v1, processor) + offsetof(dak_processor_snapshot_v1, cpu_load_permille)),
        (uint32_t)(offsetof(dak_global_state_v1, processor) + offsetof(dak_processor_snapshot_v1, logical_cpu_count)),
        (uint32_t)(offsetof(dak_global_state_v1, processor) + offsetof(dak_processor_snapshot_v1, memory_total_bytes)),
        (uint32_t)(offsetof(dak_global_state_v1, processor) + offsetof(dak_processor_snapshot_v1, memory_available_bytes)),
        (uint32_t)(offsetof(dak_global_state_v1, audio) + offsetof(dak_audio_snapshot_v1, status)),
        (uint32_t)(offsetof(dak_global_state_v1, audio) + offsetof(dak_audio_snapshot_v1, valid_fields)),
        (uint32_t)(offsetof(dak_global_state_v1, audio) + offsetof(dak_audio_snapshot_v1, sample_rate_hz)),
        (uint32_t)(offsetof(dak_global_state_v1, audio) + offsetof(dak_audio_snapshot_v1, channels)),
        (uint32_t)(offsetof(dak_global_state_v1, audio) + offsetof(dak_audio_snapshot_v1, frame_count)),
        (uint32_t)(offsetof(dak_global_state_v1, audio) + offsetof(dak_audio_snapshot_v1, peak)),
        (uint32_t)(offsetof(dak_global_state_v1, audio) + offsetof(dak_audio_snapshot_v1, rms)),
        (uint32_t)(offsetof(dak_global_state_v1, math) + offsetof(dak_math_snapshot_v1, status)),
        (uint32_t)(offsetof(dak_global_state_v1, math) + offsetof(dak_math_snapshot_v1, valid_fields)),
        (uint32_t)(offsetof(dak_global_state_v1, math) + offsetof(dak_math_snapshot_v1, depth)),
        (uint32_t)(offsetof(dak_global_state_v1, math) + offsetof(dak_math_snapshot_v1, coefficient_count)),
        (uint32_t)(offsetof(dak_global_state_v1, evidence) + offsetof(dak_evidence_snapshot_v1, status)),
        (uint32_t)(offsetof(dak_global_state_v1, evidence) + offsetof(dak_evidence_snapshot_v1, valid_fields)),
        (uint32_t)(offsetof(dak_global_state_v1, evidence) + offsetof(dak_evidence_snapshot_v1, item_count)),
        (uint32_t)(offsetof(dak_global_state_v1, evidence) + offsetof(dak_evidence_snapshot_v1, inspected_bytes)),
        (uint32_t)(offsetof(dak_global_state_v1, policy) + offsetof(dak_policy_snapshot_v1, status)),
        (uint32_t)(offsetof(dak_global_state_v1, policy) + offsetof(dak_policy_snapshot_v1, decision)),
        (uint32_t)(offsetof(dak_global_state_v1, device) + offsetof(dak_device_context_v1, status)),
        (uint32_t)(offsetof(dak_global_state_v1, device) + offsetof(dak_device_context_v1, valid_fields)),
        (uint32_t)(offsetof(dak_global_state_v1, device) + offsetof(dak_device_context_v1, width_px)),
        (uint32_t)(offsetof(dak_global_state_v1, device) + offsetof(dak_device_context_v1, height_px)),
        (uint32_t)(offsetof(dak_global_state_v1, device) + offsetof(dak_device_context_v1, density_dpi)),
        (uint32_t)(offsetof(dak_global_state_v1, layout) + offsetof(dak_layout_policy_v1, form_factor)),
        (uint32_t)(offsetof(dak_global_state_v1, layout) + offsetof(dak_layout_policy_v1, max_expanded_k3_depth)),
        (uint32_t)(offsetof(dak_global_state_v1, layout) + offsetof(dak_layout_policy_v1, grid_columns)),
        (uint32_t)(offsetof(dak_global_state_v1, render_budget) + offsetof(dak_render_budget_v1, complexity_permille)),
        (uint32_t)(offsetof(dak_global_state_v1, render_budget) + offsetof(dak_render_budget_v1, target_frame_rate_hz)),
        (uint32_t)offsetof(dak_global_state_v1, last_event_sequence)
    };

    if (out_offsets == NULL || capacity < (size_t)DAK_LAYOUT_OFFSET_COUNT) {
        return DAK_CONTINUUM_INVALID_ARGUMENT;
    }
    memcpy(out_offsets, offsets, sizeof(offsets));
    return DAK_CONTINUUM_OK;
}
