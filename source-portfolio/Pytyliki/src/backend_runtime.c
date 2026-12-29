#include "backend_runtime.h"

#include <string.h>

#define PL_BRT_PRIORITY_SCHEDULE_LENGTH 7u

static const pl_brt_priority priority_schedule[PL_BRT_PRIORITY_SCHEDULE_LENGTH] = {
    PL_BRT_PRIORITY_HIGH, PL_BRT_PRIORITY_HIGH,
    PL_BRT_PRIORITY_HIGH, PL_BRT_PRIORITY_HIGH,
    PL_BRT_PRIORITY_NORMAL, PL_BRT_PRIORITY_NORMAL,
    PL_BRT_PRIORITY_LOW
};

static int runtime_valid(const pl_backend_runtime *runtime) {
    return runtime != NULL && runtime->slots != NULL &&
        runtime->capacity > 0u && runtime->capacity <= PL_BRT_MAX_CAPACITY &&
        runtime->retained <= runtime->capacity;
}

static int priority_valid(pl_brt_priority priority) {
    return priority == PL_BRT_PRIORITY_HIGH ||
        priority == PL_BRT_PRIORITY_NORMAL || priority == PL_BRT_PRIORITY_LOW;
}

static int lifecycle_valid(pl_brt_lifecycle lifecycle) {
    return lifecycle == PL_BRT_RUNTIME_RUNNING ||
        lifecycle == PL_BRT_RUNTIME_CLOSING || lifecycle == PL_BRT_RUNTIME_CLOSED;
}

static int terminal_state(pl_brt_task_state state) {
    return state == PL_BRT_TASK_COMPLETED || state == PL_BRT_TASK_FAILED ||
        state == PL_BRT_TASK_CANCELLED || state == PL_BRT_TASK_EXPIRED;
}

static void increment_saturated(uint64_t *value) {
    if (value != NULL && *value != UINT64_MAX) ++(*value);
}

static pl_brt_task_slot *find_free_slot(pl_backend_runtime *runtime) {
    size_t i;
    for (i = 0u; i < runtime->capacity; ++i) {
        if (runtime->slots[i].state == PL_BRT_TASK_FREE) return &runtime->slots[i];
    }
    return NULL;
}

static pl_brt_task_slot *find_slot(pl_backend_runtime *runtime, uint64_t id) {
    size_t i;
    for (i = 0u; i < runtime->capacity; ++i) {
        if (runtime->slots[i].state != PL_BRT_TASK_FREE &&
            runtime->slots[i].id == id) return &runtime->slots[i];
    }
    return NULL;
}

static const pl_brt_task_slot *find_const_slot(const pl_backend_runtime *runtime,
                                                uint64_t id) {
    size_t i;
    for (i = 0u; i < runtime->capacity; ++i) {
        if (runtime->slots[i].state != PL_BRT_TASK_FREE &&
            runtime->slots[i].id == id) return &runtime->slots[i];
    }
    return NULL;
}

static size_t count_queued(const pl_backend_runtime *runtime) {
    size_t i;
    size_t count = 0u;
    for (i = 0u; i < runtime->capacity; ++i) {
        if (runtime->slots[i].state == PL_BRT_TASK_QUEUED) ++count;
    }
    return count;
}

static void finish_task(pl_backend_runtime *runtime, pl_brt_task_slot *slot,
                        pl_brt_task_state state, uint64_t now_tick,
                        int32_t failure_code) {
    slot->state = state;
    slot->completed_tick = now_tick;
    slot->failure_code = failure_code;
    slot->sequence = 0u;
    slot->step = NULL;
    slot->context = NULL;

    switch (state) {
        case PL_BRT_TASK_COMPLETED: increment_saturated(&runtime->completed); break;
        case PL_BRT_TASK_FAILED: increment_saturated(&runtime->failed); break;
        case PL_BRT_TASK_CANCELLED: increment_saturated(&runtime->cancelled); break;
        case PL_BRT_TASK_EXPIRED: increment_saturated(&runtime->expired); break;
        default: break;
    }
}

static pl_brt_task_slot *oldest_expired_task(pl_backend_runtime *runtime,
                                              uint64_t now_tick) {
    pl_brt_task_slot *selected = NULL;
    size_t i;
    for (i = 0u; i < runtime->capacity; ++i) {
        pl_brt_task_slot *slot = &runtime->slots[i];
        if (slot->state != PL_BRT_TASK_QUEUED ||
            slot->deadline_tick == PL_BRT_NO_DEADLINE ||
            now_tick < slot->deadline_tick) continue;
        if (selected == NULL || slot->sequence < selected->sequence) selected = slot;
    }
    return selected;
}

static pl_brt_task_slot *select_next_task(pl_backend_runtime *runtime) {
    size_t offset;
    for (offset = 0u; offset < PL_BRT_PRIORITY_SCHEDULE_LENGTH; ++offset) {
        const uint32_t index = (runtime->priority_cursor + (uint32_t)offset) %
            PL_BRT_PRIORITY_SCHEDULE_LENGTH;
        const pl_brt_priority desired = priority_schedule[index];
        pl_brt_task_slot *selected = NULL;
        size_t i;
        for (i = 0u; i < runtime->capacity; ++i) {
            pl_brt_task_slot *slot = &runtime->slots[i];
            if (slot->state != PL_BRT_TASK_QUEUED || slot->priority != desired) continue;
            if (selected == NULL || slot->sequence < selected->sequence) selected = slot;
        }
        if (selected != NULL) {
            runtime->priority_cursor = (index + 1u) % PL_BRT_PRIORITY_SCHEDULE_LENGTH;
            return selected;
        }
    }
    return NULL;
}

static void advance_to_closed_if_drained(pl_backend_runtime *runtime) {
    if (runtime->lifecycle == PL_BRT_RUNTIME_CLOSING && count_queued(runtime) == 0u) {
        runtime->lifecycle = PL_BRT_RUNTIME_CLOSED;
    }
}

pl_brt_status pl_brt_init(pl_backend_runtime *runtime,
                          pl_brt_task_slot *storage, size_t capacity) {
    if (runtime == NULL || storage == NULL) return PL_BRT_INVALID;
    if (capacity == 0u || capacity > PL_BRT_MAX_CAPACITY) return PL_BRT_LIMIT;
    memset(runtime, 0, sizeof(*runtime));
    memset(storage, 0, capacity * sizeof(*storage));
    runtime->slots = storage;
    runtime->capacity = capacity;
    runtime->next_sequence = 1u;
    runtime->lifecycle = PL_BRT_RUNTIME_RUNNING;
    runtime->shutdown_mode = PL_BRT_SHUTDOWN_DRAIN;
    return PL_BRT_OK;
}

pl_brt_status pl_brt_destroy(pl_backend_runtime *runtime) {
    if (!runtime_valid(runtime)) return PL_BRT_INVALID;
    if (runtime->callback_active || count_queued(runtime) != 0u) return PL_BRT_BUSY;
    memset(runtime->slots, 0, runtime->capacity * sizeof(*runtime->slots));
    memset(runtime, 0, sizeof(*runtime));
    return PL_BRT_OK;
}

pl_brt_status pl_brt_submit(pl_backend_runtime *runtime,
                            const pl_brt_task_spec *spec, uint64_t now_tick) {
    pl_brt_task_slot *slot;
    if (!runtime_valid(runtime) || spec == NULL || spec->step == NULL ||
        spec->id == 0u || !priority_valid(spec->priority)) return PL_BRT_INVALID;
    if (runtime->callback_active) return PL_BRT_BUSY;
    if (runtime->lifecycle != PL_BRT_RUNTIME_RUNNING) return PL_BRT_STATE;
    if (spec->deadline_tick != PL_BRT_NO_DEADLINE && now_tick >= spec->deadline_tick) {
        return PL_BRT_DEADLINE;
    }
    if (find_slot(runtime, spec->id) != NULL) return PL_BRT_CONFLICT;
    if (runtime->next_sequence == 0u) return PL_BRT_LIMIT;
    slot = find_free_slot(runtime);
    if (slot == NULL) {
        increment_saturated(&runtime->rejected_full);
        return PL_BRT_FULL;
    }

    memset(slot, 0, sizeof(*slot));
    slot->id = spec->id;
    slot->sequence = runtime->next_sequence;
    slot->submitted_tick = now_tick;
    slot->deadline_tick = spec->deadline_tick;
    slot->priority = spec->priority;
    slot->state = PL_BRT_TASK_QUEUED;
    slot->step = spec->step;
    slot->context = spec->context;
    if (runtime->next_sequence == UINT64_MAX) runtime->next_sequence = 0u;
    else ++runtime->next_sequence;
    ++runtime->retained;
    if (runtime->retained > runtime->retained_high_water) {
        runtime->retained_high_water = runtime->retained;
    }
    increment_saturated(&runtime->accepted);
    return PL_BRT_OK;
}

pl_brt_status pl_brt_run_one(pl_backend_runtime *runtime,
                             uint64_t now_tick, uint64_t *task_id) {
    pl_brt_task_slot *slot;
    pl_brt_step_fn step;
    void *context;
    int32_t failure_code = 0;
    pl_brt_step_result result;

    if (task_id != NULL) *task_id = 0u;
    if (!runtime_valid(runtime)) return PL_BRT_INVALID;
    if (runtime->callback_active) return PL_BRT_BUSY;
    if (runtime->lifecycle == PL_BRT_RUNTIME_CLOSED) return PL_BRT_EMPTY;
    if (!lifecycle_valid(runtime->lifecycle)) return PL_BRT_STATE;
    if (runtime->paused) return PL_BRT_PAUSED;

    slot = oldest_expired_task(runtime, now_tick);
    if (slot != NULL) {
        if (task_id != NULL) *task_id = slot->id;
        finish_task(runtime, slot, PL_BRT_TASK_EXPIRED, now_tick, 0);
        advance_to_closed_if_drained(runtime);
        return PL_BRT_OK;
    }
    slot = select_next_task(runtime);
    if (slot == NULL) {
        advance_to_closed_if_drained(runtime);
        return PL_BRT_EMPTY;
    }
    if (task_id != NULL) *task_id = slot->id;
    if (slot->step_count == UINT32_MAX) {
        finish_task(runtime, slot, PL_BRT_TASK_FAILED, now_tick,
                    PL_BRT_FAILURE_STEP_LIMIT);
        advance_to_closed_if_drained(runtime);
        return PL_BRT_OK;
    }

    ++slot->step_count;
    slot->state = PL_BRT_TASK_RUNNING;
    step = slot->step;
    context = slot->context;
    runtime->callback_active = 1;
    result = step(slot->id, context, now_tick, slot->deadline_tick, &failure_code);
    runtime->callback_active = 0;

    switch (result) {
        case PL_BRT_STEP_COMPLETE:
            finish_task(runtime, slot, PL_BRT_TASK_COMPLETED, now_tick, 0);
            break;
        case PL_BRT_STEP_YIELD:
            if (runtime->next_sequence == 0u) {
                finish_task(runtime, slot, PL_BRT_TASK_FAILED, now_tick,
                            PL_BRT_FAILURE_SEQUENCE_EXHAUSTED);
            } else {
                slot->sequence = runtime->next_sequence;
                if (runtime->next_sequence == UINT64_MAX) runtime->next_sequence = 0u;
                else ++runtime->next_sequence;
                slot->state = PL_BRT_TASK_QUEUED;
                increment_saturated(&runtime->yielded);
            }
            break;
        case PL_BRT_STEP_FAIL:
            if (failure_code == 0) failure_code = PL_BRT_FAILURE_CALLBACK;
            finish_task(runtime, slot, PL_BRT_TASK_FAILED, now_tick, failure_code);
            break;
        case PL_BRT_STEP_CANCELLED:
            finish_task(runtime, slot, PL_BRT_TASK_CANCELLED, now_tick, 0);
            break;
        default:
            finish_task(runtime, slot, PL_BRT_TASK_FAILED, now_tick,
                        PL_BRT_FAILURE_INVALID_STEP);
            break;
    }
    advance_to_closed_if_drained(runtime);
    return PL_BRT_OK;
}

pl_brt_status pl_brt_drain(pl_backend_runtime *runtime, uint64_t now_tick,
                           size_t max_items, size_t *items_processed) {
    size_t processed = 0u;
    size_t i;
    if (items_processed != NULL) *items_processed = 0u;
    if (!runtime_valid(runtime) || items_processed == NULL || max_items == 0u) {
        return PL_BRT_INVALID;
    }
    if (runtime->callback_active) return PL_BRT_BUSY;
    for (i = 0u; i < max_items; ++i) {
        const pl_brt_status status = pl_brt_run_one(runtime, now_tick, NULL);
        if (status == PL_BRT_EMPTY) {
            *items_processed = processed;
            return PL_BRT_OK;
        }
        if (status != PL_BRT_OK) {
            *items_processed = processed;
            return status;
        }
        ++processed;
    }
    *items_processed = processed;
    return PL_BRT_OK;
}

pl_brt_status pl_brt_cancel(pl_backend_runtime *runtime, uint64_t task_id,
                            uint64_t now_tick) {
    pl_brt_task_slot *slot;
    if (!runtime_valid(runtime) || task_id == 0u) return PL_BRT_INVALID;
    if (runtime->callback_active) return PL_BRT_BUSY;
    slot = find_slot(runtime, task_id);
    if (slot == NULL) return PL_BRT_NOT_FOUND;
    if (slot->state != PL_BRT_TASK_QUEUED) return PL_BRT_STATE;
    finish_task(runtime, slot, PL_BRT_TASK_CANCELLED, now_tick, 0);
    advance_to_closed_if_drained(runtime);
    return PL_BRT_OK;
}

pl_brt_status pl_brt_forget(pl_backend_runtime *runtime, uint64_t task_id) {
    pl_brt_task_slot *slot;
    if (!runtime_valid(runtime) || task_id == 0u) return PL_BRT_INVALID;
    if (runtime->callback_active) return PL_BRT_BUSY;
    slot = find_slot(runtime, task_id);
    if (slot == NULL) return PL_BRT_NOT_FOUND;
    if (!terminal_state(slot->state)) return PL_BRT_BUSY;
    memset(slot, 0, sizeof(*slot));
    --runtime->retained;
    return PL_BRT_OK;
}

pl_brt_status pl_brt_pause(pl_backend_runtime *runtime) {
    if (!runtime_valid(runtime)) return PL_BRT_INVALID;
    if (runtime->callback_active) return PL_BRT_BUSY;
    if (runtime->lifecycle == PL_BRT_RUNTIME_CLOSED) return PL_BRT_STATE;
    runtime->paused = 1;
    return PL_BRT_OK;
}

pl_brt_status pl_brt_resume(pl_backend_runtime *runtime) {
    if (!runtime_valid(runtime)) return PL_BRT_INVALID;
    if (runtime->callback_active) return PL_BRT_BUSY;
    if (runtime->lifecycle == PL_BRT_RUNTIME_CLOSED) return PL_BRT_STATE;
    runtime->paused = 0;
    return PL_BRT_OK;
}

pl_brt_status pl_brt_shutdown(pl_backend_runtime *runtime,
                               pl_brt_shutdown_mode mode, uint64_t now_tick) {
    size_t i;
    if (!runtime_valid(runtime)) return PL_BRT_INVALID;
    if (runtime->callback_active) return PL_BRT_BUSY;
    if (mode != PL_BRT_SHUTDOWN_DRAIN && mode != PL_BRT_SHUTDOWN_CANCEL) {
        return PL_BRT_INVALID;
    }
    if (runtime->lifecycle == PL_BRT_RUNTIME_CLOSED) return PL_BRT_OK;
    if (runtime->lifecycle == PL_BRT_RUNTIME_CLOSING &&
        runtime->shutdown_mode == PL_BRT_SHUTDOWN_CANCEL &&
        mode == PL_BRT_SHUTDOWN_DRAIN) return PL_BRT_CONFLICT;

    runtime->lifecycle = PL_BRT_RUNTIME_CLOSING;
    runtime->shutdown_mode = mode;
    if (mode == PL_BRT_SHUTDOWN_CANCEL) {
        for (i = 0u; i < runtime->capacity; ++i) {
            pl_brt_task_slot *slot = &runtime->slots[i];
            if (slot->state == PL_BRT_TASK_QUEUED) {
                finish_task(runtime, slot, PL_BRT_TASK_CANCELLED, now_tick, 0);
            }
        }
        runtime->lifecycle = PL_BRT_RUNTIME_CLOSED;
    } else {
        advance_to_closed_if_drained(runtime);
    }
    return PL_BRT_OK;
}

pl_brt_status pl_brt_get(const pl_backend_runtime *runtime, uint64_t task_id,
                         pl_brt_task_info *info) {
    const pl_brt_task_slot *slot;
    if (!runtime_valid(runtime) || task_id == 0u || info == NULL) return PL_BRT_INVALID;
    slot = find_const_slot(runtime, task_id);
    if (slot == NULL) return PL_BRT_NOT_FOUND;
    info->id = slot->id;
    info->submitted_tick = slot->submitted_tick;
    info->completed_tick = slot->completed_tick;
    info->deadline_tick = slot->deadline_tick;
    info->step_count = slot->step_count;
    info->failure_code = slot->failure_code;
    info->priority = slot->priority;
    info->state = slot->state;
    return PL_BRT_OK;
}

pl_brt_status pl_brt_get_stats(const pl_backend_runtime *runtime,
                               pl_brt_stats *stats) {
    if (!runtime_valid(runtime) || stats == NULL ||
        !lifecycle_valid(runtime->lifecycle)) return PL_BRT_INVALID;
    stats->accepted = runtime->accepted;
    stats->rejected_full = runtime->rejected_full;
    stats->completed = runtime->completed;
    stats->failed = runtime->failed;
    stats->cancelled = runtime->cancelled;
    stats->expired = runtime->expired;
    stats->yielded = runtime->yielded;
    stats->queued = count_queued(runtime);
    stats->retained = runtime->retained;
    stats->capacity = runtime->capacity;
    stats->retained_high_water = runtime->retained_high_water;
    stats->lifecycle = runtime->lifecycle;
    stats->paused = runtime->paused;
    return PL_BRT_OK;
}

size_t pl_brt_queue_depth(const pl_backend_runtime *runtime) {
    return runtime_valid(runtime) ? count_queued(runtime) : 0u;
}

int pl_brt_can_accept(const pl_backend_runtime *runtime) {
    size_t i;
    if (!runtime_valid(runtime) || runtime->callback_active ||
        runtime->lifecycle != PL_BRT_RUNTIME_RUNNING) return 0;
    for (i = 0u; i < runtime->capacity; ++i) {
        if (runtime->slots[i].state == PL_BRT_TASK_FREE) return 1;
    }
    return 0;
}

const char *pl_brt_status_name(pl_brt_status status) {
    switch (status) {
        case PL_BRT_OK: return "ok";
        case PL_BRT_INVALID: return "invalid";
        case PL_BRT_LIMIT: return "limit";
        case PL_BRT_FULL: return "full";
        case PL_BRT_NOT_FOUND: return "not_found";
        case PL_BRT_STATE: return "state";
        case PL_BRT_CONFLICT: return "conflict";
        case PL_BRT_BUSY: return "busy";
        case PL_BRT_EMPTY: return "empty";
        case PL_BRT_PAUSED: return "paused";
        case PL_BRT_DEADLINE: return "deadline";
        default: return "unknown";
    }
}

const char *pl_brt_lifecycle_name(pl_brt_lifecycle lifecycle) {
    switch (lifecycle) {
        case PL_BRT_RUNTIME_RUNNING: return "running";
        case PL_BRT_RUNTIME_CLOSING: return "closing";
        case PL_BRT_RUNTIME_CLOSED: return "closed";
        default: return "unknown";
    }
}

const char *pl_brt_task_state_name(pl_brt_task_state state) {
    switch (state) {
        case PL_BRT_TASK_FREE: return "free";
        case PL_BRT_TASK_QUEUED: return "queued";
        case PL_BRT_TASK_RUNNING: return "running";
        case PL_BRT_TASK_COMPLETED: return "completed";
        case PL_BRT_TASK_FAILED: return "failed";
        case PL_BRT_TASK_CANCELLED: return "cancelled";
        case PL_BRT_TASK_EXPIRED: return "expired";
        default: return "unknown";
    }
}

const char *pl_brt_priority_name(pl_brt_priority priority) {
    switch (priority) {
        case PL_BRT_PRIORITY_HIGH: return "high";
        case PL_BRT_PRIORITY_NORMAL: return "normal";
        case PL_BRT_PRIORITY_LOW: return "low";
        default: return "unknown";
    }
}
