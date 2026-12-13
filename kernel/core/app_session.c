#include "app_session.h"

#include <limits.h>
#include <string.h>

static int principal_valid(dak_app_session_principal principal) {
    return principal.id != 0u && principal.generation != 0u;
}

static int principal_equal(
    dak_app_session_principal left,
    dak_app_session_principal right
) {
    return left.id == right.id && left.generation == right.generation;
}

static uint64_t manager_lock(dak_app_session_manager *manager) {
    uint64_t irq_state = 0u;
    if (manager->platform.irq_save != NULL) {
        irq_state = manager->platform.irq_save(manager->platform.context);
    }
    while (atomic_flag_test_and_set_explicit(&manager->lock, memory_order_acquire)) {
        /* NMI and interrupt re-entry are forbidden unless irq callbacks mask them. */
    }
    return irq_state;
}

static void manager_unlock(dak_app_session_manager *manager, uint64_t irq_state) {
    atomic_flag_clear_explicit(&manager->lock, memory_order_release);
    if (manager->platform.irq_restore != NULL) {
        manager->platform.irq_restore(manager->platform.context, irq_state);
    }
}

static int actor_allowed(
    const dak_app_session_manager *manager,
    const dak_app_session_record *session,
    dak_app_session_principal actor
) {
    return principal_equal(actor, session->owner) ||
        principal_equal(actor, manager->kernel_authority);
}

static int state_terminal(uint32_t state) {
    return state == (uint32_t)DAK_APP_INSTANCE_EXITED ||
        state == (uint32_t)DAK_APP_INSTANCE_CRASHED ||
        state == (uint32_t)DAK_APP_INSTANCE_FAILED;
}

static int app_live(const dak_app_instance_record *app) {
    return app->used != 0u && !state_terminal(app->state);
}

static dak_app_session_status event_room(
    const dak_app_session_manager *manager,
    uint32_t required
) {
    if (required > DAK_APP_SESSION_EVENT_CAPACITY - manager->event_count) {
        return DAK_APP_SESSION_EVENT_QUEUE_FULL;
    }
    if (required != 0u &&
        (manager->next_event_sequence == 0u ||
         (uint64_t)required > UINT64_MAX - manager->next_event_sequence)) {
        return DAK_APP_SESSION_SEQUENCE_EXHAUSTED;
    }
    return DAK_APP_SESSION_OK;
}

static void event_push(
    dak_app_session_manager *manager,
    const dak_app_session_record *session,
    const dak_app_instance_record *app,
    dak_app_session_event_type type,
    uint64_t now,
    int64_t exit_code
) {
    const uint32_t tail =
        (manager->event_head + manager->event_count) % DAK_APP_SESSION_EVENT_CAPACITY;
    dak_app_session_event *event = &manager->events[tail];
    memset(event, 0, sizeof(*event));
    event->sequence = manager->next_event_sequence++;
    event->monotonic_ticks = now;
    event->session_id = session->id;
    event->session_generation = session->generation;
    if (app != NULL) {
        event->app_id = app->app_id;
        event->app_generation = app->app_generation;
        event->process_id = app->process.id;
        event->process_generation = app->process.generation;
        event->state = app->state;
    } else {
        event->state = session->state;
    }
    event->exit_code = exit_code;
    event->type = (uint32_t)type;
    ++manager->event_count;
    manager->last_event_ticks = now;
}

static dak_app_session_record *session_from_handle(
    dak_app_session_manager *manager,
    dak_app_session_handle handle
) {
    dak_app_session_record *session;
    if (handle.reserved != 0u || handle.slot >= DAK_APP_SESSION_MAX_SESSIONS ||
        handle.epoch != manager->epoch || handle.generation == 0u) {
        return NULL;
    }
    session = &manager->sessions[handle.slot];
    if (session->id == 0u || session->generation != handle.generation) return NULL;
    return session;
}

static dak_app_instance_record *app_from_handle(
    dak_app_session_manager *manager,
    dak_app_instance_handle handle
) {
    dak_app_instance_record *app;
    if (handle.reserved != 0u || handle.slot >= DAK_APP_SESSION_MAX_APPS ||
        handle.epoch != manager->epoch || handle.generation == 0u) {
        return NULL;
    }
    app = &manager->apps[handle.slot];
    if (app->used == 0u || app->record_generation != handle.generation) return NULL;
    return app;
}

static dak_app_session_handle make_session_handle(
    const dak_app_session_manager *manager,
    uint32_t slot
) {
    dak_app_session_handle handle;
    handle.slot = slot;
    handle.reserved = 0u;
    handle.generation = manager->sessions[slot].generation;
    handle.epoch = manager->epoch;
    return handle;
}

static dak_app_instance_handle make_app_handle(
    const dak_app_session_manager *manager,
    uint32_t slot
) {
    dak_app_instance_handle handle;
    handle.slot = slot;
    handle.reserved = 0u;
    handle.generation = manager->apps[slot].record_generation;
    handle.epoch = manager->epoch;
    return handle;
}

static dak_app_session_record *session_for_app(
    dak_app_session_manager *manager,
    const dak_app_instance_record *app
) {
    dak_app_session_record *session;
    if (app->session_slot >= DAK_APP_SESSION_MAX_SESSIONS) return NULL;
    session = &manager->sessions[app->session_slot];
    if (session->id != app->session_id ||
        session->generation != app->session_generation) return NULL;
    return session;
}

static int app_is_foreground(
    const dak_app_session_record *session,
    const dak_app_instance_record *app,
    uint32_t app_slot
) {
    return session->foreground_slot == app_slot &&
        session->foreground_generation == app->record_generation;
}

static void clear_foreground(
    dak_app_session_record *session,
    uint32_t app_slot
) {
    if (session->foreground_slot == app_slot) {
        session->foreground_slot = DAK_APP_SESSION_INVALID_SLOT;
        session->foreground_generation = 0u;
    }
}

static int process_in_use(
    const dak_app_session_manager *manager,
    dak_app_session_principal process
) {
    uint32_t index;
    for (index = 0u; index < DAK_APP_SESSION_MAX_APPS; ++index) {
        const dak_app_instance_record *candidate = &manager->apps[index];
        if (candidate->used != 0u && principal_equal(candidate->process, process)) return 1;
    }
    return 0;
}

static int app_slot_reusable(
    const dak_app_session_manager *manager,
    const dak_app_instance_record *app
) {
    const dak_app_session_record *parent;
    if (app->used == 0u) return 1;
    if (!state_terminal(app->state) ||
        app->session_slot >= DAK_APP_SESSION_MAX_SESSIONS) return 0;
    parent = &manager->sessions[app->session_slot];
    return parent->id != app->session_id ||
        parent->generation != app->session_generation ||
        parent->state == (uint32_t)DAK_APP_SESSION_CLOSED;
}

static void fill_session_view(
    const dak_app_session_record *session,
    const dak_app_session_manager *manager,
    dak_app_session_view *view
) {
    memset(view, 0, sizeof(*view));
    view->id = session->id;
    view->generation = session->generation;
    view->owner = session->owner;
    view->started_at = session->started_at;
    view->closed_at = session->closed_at;
    view->active_apps = session->active_apps;
    view->state = session->state;
    if (session->foreground_slot < DAK_APP_SESSION_MAX_APPS) {
        const dak_app_instance_record *app =
            &manager->apps[session->foreground_slot];
        if (app_live(app) && app->record_generation == session->foreground_generation) {
            view->foreground_app_id = app->app_id;
            view->foreground_app_generation = app->app_generation;
        }
    }
}

static void fill_app_view(
    const dak_app_instance_record *app,
    dak_app_instance_view *view
) {
    memset(view, 0, sizeof(*view));
    view->session_id = app->session_id;
    view->app_id = app->app_id;
    view->app_generation = app->app_generation;
    view->process = app->process;
    view->started_at = app->started_at;
    view->changed_at = app->changed_at;
    view->exit_code = app->exit_code;
    view->state = app->state;
    view->restart_count = app->restart_count;
    view->restart_limit = app->restart_limit;
}

static dak_app_session_status validate_app_actor(
    dak_app_session_manager *manager,
    dak_app_instance_record *app,
    dak_app_session_principal actor,
    dak_app_session_record **out_session
) {
    dak_app_session_record *session = session_for_app(manager, app);
    if (session == NULL) return DAK_APP_SESSION_STALE_HANDLE;
    if (!actor_allowed(manager, session, actor)) return DAK_APP_SESSION_ACCESS_DENIED;
    *out_session = session;
    return DAK_APP_SESSION_OK;
}

static dak_app_session_status finish_locked(
    dak_app_session_manager *manager,
    dak_app_instance_record *app,
    dak_app_session_record *session,
    uint32_t app_slot,
    dak_app_instance_state outcome,
    int64_t exit_code,
    uint64_t now
) {
    dak_app_session_event_type event_type;
    uint32_t required = 1u;
    if (outcome != DAK_APP_INSTANCE_EXITED &&
        outcome != DAK_APP_INSTANCE_CRASHED &&
        outcome != DAK_APP_INSTANCE_FAILED) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (!app_live(app) || session->active_apps == 0u) return DAK_APP_SESSION_BAD_STATE;
    if (session->state == (uint32_t)DAK_APP_SESSION_CLOSING &&
        session->active_apps == 1u) ++required;
    if (now < app->changed_at || now < manager->last_event_ticks)
        return DAK_APP_SESSION_INVALID_ARGUMENT;
    {
        dak_app_session_status status = event_room(manager, required);
        if (status != DAK_APP_SESSION_OK) return status;
    }
    app->state = (uint32_t)outcome;
    app->exit_code = exit_code;
    app->changed_at = now;
    clear_foreground(session, app_slot);
    --session->active_apps;
    switch (outcome) {
        case DAK_APP_INSTANCE_EXITED: event_type = DAK_APP_EVENT_APP_EXITED; break;
        case DAK_APP_INSTANCE_CRASHED: event_type = DAK_APP_EVENT_APP_CRASHED; break;
        default: event_type = DAK_APP_EVENT_APP_FAILED; break;
    }
    event_push(manager, session, app, event_type, now, exit_code);
    if (session->state == (uint32_t)DAK_APP_SESSION_CLOSING &&
        session->active_apps == 0u) {
        session->state = (uint32_t)DAK_APP_SESSION_CLOSED;
        session->closed_at = now;
        event_push(manager, session, NULL, DAK_APP_EVENT_SESSION_CLOSED, now, 0);
    }
    return DAK_APP_SESSION_OK;
}

dak_app_session_status dak_app_session_manager_init(
    dak_app_session_manager *manager,
    uint64_t epoch,
    dak_app_session_principal kernel_authority,
    const dak_app_session_platform *platform
) {
    if (manager == NULL || epoch == 0u || !principal_valid(kernel_authority))
        return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (platform != NULL &&
        ((platform->irq_save == NULL) != (platform->irq_restore == NULL)))
        return DAK_APP_SESSION_INVALID_ARGUMENT;
    memset(manager, 0, sizeof(*manager));
    atomic_flag_clear_explicit(&manager->lock, memory_order_release);
    if (platform != NULL) manager->platform = *platform;
    manager->kernel_authority = kernel_authority;
    manager->epoch = epoch;
    manager->next_session_id = 1u;
    manager->next_event_sequence = 1u;
    manager->initialized = 1u;
    {
        uint32_t index;
        for (index = 0u; index < DAK_APP_SESSION_MAX_SESSIONS; ++index)
            manager->sessions[index].foreground_slot = DAK_APP_SESSION_INVALID_SLOT;
    }
    return DAK_APP_SESSION_OK;
}

dak_app_session_status dak_app_session_open(
    dak_app_session_manager *manager,
    dak_app_session_principal owner,
    uint64_t now,
    dak_app_session_handle *out_session
) {
    uint64_t irq_state;
    uint32_t index;
    dak_app_session_record *session = NULL;
    dak_app_session_status status;
    if (manager == NULL || out_session == NULL || !principal_valid(owner))
        return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    if (now < manager->last_event_ticks) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_INVALID_ARGUMENT;
    }
    if (manager->next_session_id == UINT64_MAX) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_GENERATION_EXHAUSTED;
    }
    status = event_room(manager, 1u);
    if (status != DAK_APP_SESSION_OK) {
        manager_unlock(manager, irq_state);
        return status;
    }
    for (index = 0u; index < DAK_APP_SESSION_MAX_SESSIONS; ++index) {
        dak_app_session_record *candidate = &manager->sessions[index];
        if (candidate->state == (uint32_t)DAK_APP_SESSION_UNUSED ||
            candidate->state == (uint32_t)DAK_APP_SESSION_CLOSED) {
            if (candidate->generation != UINT64_MAX) {
                session = candidate;
                break;
            }
        }
    }
    if (session == NULL) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_TABLE_FULL;
    }
    if (session->generation != 0u) {
        for (index = 0u; index < DAK_APP_SESSION_MAX_APPS; ++index) {
            if (manager->apps[index].used != 0u &&
                manager->apps[index].session_slot == (uint32_t)(session - manager->sessions)) {
                manager->apps[index].used = 0u;
            }
        }
        ++session->generation;
    } else {
        session->generation = 1u;
    }
    session->id = manager->next_session_id++;
    session->owner = owner;
    session->started_at = now;
    session->closed_at = 0u;
    session->foreground_generation = 0u;
    session->foreground_slot = DAK_APP_SESSION_INVALID_SLOT;
    session->active_apps = 0u;
    session->state = (uint32_t)DAK_APP_SESSION_ACTIVE;
    session->reserved = 0u;
    *out_session = make_session_handle(
        manager, (uint32_t)(session - manager->sessions));
    event_push(manager, session, NULL, DAK_APP_EVENT_SESSION_OPENED, now, 0);
    manager_unlock(manager, irq_state);
    return DAK_APP_SESSION_OK;
}

dak_app_session_status dak_app_session_close(
    dak_app_session_manager *manager,
    dak_app_session_handle handle,
    dak_app_session_principal actor,
    uint64_t now
) {
    uint64_t irq_state;
    uint32_t index;
    uint32_t required = 1u;
    dak_app_session_record *session;
    dak_app_session_status status;
    if (manager == NULL || !principal_valid(actor)) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    session = session_from_handle(manager, handle);
    if (session == NULL) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_STALE_HANDLE;
    }
    if (!actor_allowed(manager, session, actor)) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_ACCESS_DENIED;
    }
    if (session->state == (uint32_t)DAK_APP_SESSION_CLOSED ||
        session->state == (uint32_t)DAK_APP_SESSION_CLOSING) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_OK;
    }
    if (session->state != (uint32_t)DAK_APP_SESSION_ACTIVE || now < manager->last_event_ticks) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_BAD_STATE;
    }
    for (index = 0u; index < DAK_APP_SESSION_MAX_APPS; ++index) {
        dak_app_instance_record *app = &manager->apps[index];
        if (app_live(app) && app->state != (uint32_t)DAK_APP_INSTANCE_STOPPING &&
            app->session_slot == handle.slot &&
            app->session_generation == session->generation) ++required;
    }
    if (session->active_apps == 0u) ++required;
    status = event_room(manager, required);
    if (status != DAK_APP_SESSION_OK) {
        manager_unlock(manager, irq_state);
        return status;
    }
    session->state = (uint32_t)DAK_APP_SESSION_CLOSING;
    event_push(manager, session, NULL, DAK_APP_EVENT_SESSION_CLOSING, now, 0);
    for (index = 0u; index < DAK_APP_SESSION_MAX_APPS; ++index) {
        dak_app_instance_record *app = &manager->apps[index];
        if (!app_live(app) || app->session_slot != handle.slot ||
            app->session_generation != session->generation) continue;
        if (app->state != (uint32_t)DAK_APP_INSTANCE_STOPPING) {
            app->state = (uint32_t)DAK_APP_INSTANCE_STOPPING;
            app->changed_at = now;
            clear_foreground(session, index);
            event_push(manager, session, app, DAK_APP_EVENT_APP_STOPPING, now, 0);
        }
    }
    if (session->active_apps == 0u) {
        session->state = (uint32_t)DAK_APP_SESSION_CLOSED;
        session->closed_at = now;
        event_push(manager, session, NULL, DAK_APP_EVENT_SESSION_CLOSED, now, 0);
    }
    manager_unlock(manager, irq_state);
    return DAK_APP_SESSION_OK;
}

dak_app_session_status dak_app_session_get(
    dak_app_session_manager *manager,
    dak_app_session_handle handle,
    dak_app_session_principal actor,
    dak_app_session_view *out_view
) {
    uint64_t irq_state;
    dak_app_session_record *session;
    if (manager == NULL || out_view == NULL || !principal_valid(actor))
        return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    session = session_from_handle(manager, handle);
    if (session == NULL) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_STALE_HANDLE;
    }
    if (!actor_allowed(manager, session, actor)) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_ACCESS_DENIED;
    }
    fill_session_view(session, manager, out_view);
    manager_unlock(manager, irq_state);
    return DAK_APP_SESSION_OK;
}

dak_app_session_status dak_app_instance_attach(
    dak_app_session_manager *manager,
    dak_app_session_handle session_handle,
    dak_app_session_principal supervisor,
    uint64_t app_id,
    uint64_t app_generation,
    dak_app_session_principal process,
    uint32_t restart_limit,
    uint64_t now,
    dak_app_instance_handle *out_app
) {
    uint64_t irq_state;
    uint32_t index;
    uint32_t slot = DAK_APP_SESSION_INVALID_SLOT;
    dak_app_session_record *session;
    dak_app_instance_record *app;
    dak_app_session_status status;
    if (manager == NULL || out_app == NULL || !principal_valid(supervisor) ||
        app_id == 0u || app_generation == 0u || !principal_valid(process) ||
        restart_limit > DAK_APP_SESSION_MAX_RESTARTS)
        return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    session = session_from_handle(manager, session_handle);
    if (session == NULL) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_STALE_HANDLE;
    }
    if (!principal_equal(supervisor, manager->kernel_authority)) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_ACCESS_DENIED;
    }
    if (session->state != (uint32_t)DAK_APP_SESSION_ACTIVE ||
        now < manager->last_event_ticks || session->active_apps == UINT32_MAX) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_BAD_STATE;
    }
    if (process_in_use(manager, process)) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_DUPLICATE_PROCESS;
    }
    for (index = 0u; index < DAK_APP_SESSION_MAX_APPS; ++index) {
        dak_app_instance_record *candidate = &manager->apps[index];
        if (candidate->used != 0u && candidate->session_id == session->id &&
            candidate->session_generation == session->generation &&
            candidate->app_id == app_id && candidate->app_generation == app_generation) {
            manager_unlock(manager, irq_state);
            return DAK_APP_SESSION_BAD_STATE;
        }
        if (slot == DAK_APP_SESSION_INVALID_SLOT && app_slot_reusable(manager, candidate)) {
            if (candidate->record_generation != UINT64_MAX) slot = index;
        }
    }
    if (slot == DAK_APP_SESSION_INVALID_SLOT) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_TABLE_FULL;
    }
    status = event_room(manager, 1u);
    if (status != DAK_APP_SESSION_OK) {
        manager_unlock(manager, irq_state);
        return status;
    }
    app = &manager->apps[slot];
    if (app->record_generation == 0u) app->record_generation = 1u;
    else ++app->record_generation;
    app->session_id = session->id;
    app->session_generation = session->generation;
    app->app_id = app_id;
    app->app_generation = app_generation;
    app->process = process;
    app->started_at = now;
    app->changed_at = now;
    app->exit_code = 0;
    app->session_slot = session_handle.slot;
    app->restart_count = 0u;
    app->restart_limit = restart_limit;
    app->state = (uint32_t)DAK_APP_INSTANCE_STARTING;
    app->used = 1u;
    app->reserved = 0u;
    ++session->active_apps;
    *out_app = make_app_handle(manager, slot);
    event_push(manager, session, app, DAK_APP_EVENT_APP_ATTACHED, now, 0);
    manager_unlock(manager, irq_state);
    return DAK_APP_SESSION_OK;
}

dak_app_session_status dak_app_instance_mark_running(
    dak_app_session_manager *manager,
    dak_app_instance_handle handle,
    dak_app_session_principal actor,
    uint64_t now
) {
    uint64_t irq_state;
    dak_app_instance_record *app;
    dak_app_session_record *session;
    dak_app_session_status status;
    if (manager == NULL || !principal_valid(actor)) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    app = app_from_handle(manager, handle);
    if (app == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    status = validate_app_actor(manager, app, actor, &session);
    if (status != DAK_APP_SESSION_OK) { manager_unlock(manager, irq_state); return status; }
    if (!principal_equal(actor, manager->kernel_authority)) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_ACCESS_DENIED;
    }
    if (session->state != (uint32_t)DAK_APP_SESSION_ACTIVE ||
        app->state != (uint32_t)DAK_APP_INSTANCE_STARTING ||
        now < manager->last_event_ticks || now < app->changed_at) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_BAD_STATE;
    }
    status = event_room(manager, 1u);
    if (status == DAK_APP_SESSION_OK) {
        app->state = (uint32_t)DAK_APP_INSTANCE_BACKGROUND;
        app->changed_at = now;
        event_push(manager, session, app, DAK_APP_EVENT_APP_RUNNING, now, 0);
    }
    manager_unlock(manager, irq_state);
    return status;
}

dak_app_session_status dak_app_instance_focus(
    dak_app_session_manager *manager,
    dak_app_instance_handle handle,
    dak_app_session_principal actor,
    uint64_t now
) {
    uint64_t irq_state;
    dak_app_instance_record *target;
    dak_app_session_record *session;
    dak_app_instance_record *previous = NULL;
    uint32_t previous_slot = DAK_APP_SESSION_INVALID_SLOT;
    uint32_t required = 1u;
    dak_app_session_status status;
    if (manager == NULL || !principal_valid(actor)) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    target = app_from_handle(manager, handle);
    if (target == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    status = validate_app_actor(manager, target, actor, &session);
    if (status != DAK_APP_SESSION_OK) { manager_unlock(manager, irq_state); return status; }
    if (session->state != (uint32_t)DAK_APP_SESSION_ACTIVE ||
        (target->state != (uint32_t)DAK_APP_INSTANCE_RUNNING &&
         target->state != (uint32_t)DAK_APP_INSTANCE_BACKGROUND) ||
        now < manager->last_event_ticks || now < target->changed_at) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_BAD_STATE;
    }
    if (app_is_foreground(session, target, handle.slot) &&
        target->state == (uint32_t)DAK_APP_INSTANCE_RUNNING) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_OK;
    }
    if (session->foreground_slot < DAK_APP_SESSION_MAX_APPS) {
        previous_slot = session->foreground_slot;
        previous = &manager->apps[previous_slot];
        if (!app_live(previous) || previous->record_generation != session->foreground_generation)
            previous = NULL;
        else if (previous->state == (uint32_t)DAK_APP_INSTANCE_RUNNING) ++required;
    }
    status = event_room(manager, required);
    if (status != DAK_APP_SESSION_OK) { manager_unlock(manager, irq_state); return status; }
    if (previous != NULL && previous != target &&
        previous->state == (uint32_t)DAK_APP_INSTANCE_RUNNING) {
        previous->state = (uint32_t)DAK_APP_INSTANCE_BACKGROUND;
        previous->changed_at = now;
        event_push(manager, session, previous, DAK_APP_EVENT_APP_BACKGROUNDED, now, 0);
    }
    target->state = (uint32_t)DAK_APP_INSTANCE_RUNNING;
    target->changed_at = now;
    session->foreground_slot = handle.slot;
    session->foreground_generation = target->record_generation;
    event_push(manager, session, target, DAK_APP_EVENT_APP_FOCUSED, now, 0);
    manager_unlock(manager, irq_state);
    return DAK_APP_SESSION_OK;
}

dak_app_session_status dak_app_instance_background(
    dak_app_session_manager *manager,
    dak_app_instance_handle handle,
    dak_app_session_principal actor,
    uint64_t now
) {
    uint64_t irq_state;
    dak_app_instance_record *app;
    dak_app_session_record *session;
    dak_app_session_status status;
    if (manager == NULL || !principal_valid(actor)) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    app = app_from_handle(manager, handle);
    if (app == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    status = validate_app_actor(manager, app, actor, &session);
    if (status != DAK_APP_SESSION_OK) { manager_unlock(manager, irq_state); return status; }
    if (!app_is_foreground(session, app, handle.slot) ||
        app->state != (uint32_t)DAK_APP_INSTANCE_RUNNING ||
        now < manager->last_event_ticks || now < app->changed_at) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_BAD_STATE;
    }
    status = event_room(manager, 1u);
    if (status == DAK_APP_SESSION_OK) {
        app->state = (uint32_t)DAK_APP_INSTANCE_BACKGROUND;
        app->changed_at = now;
        clear_foreground(session, handle.slot);
        event_push(manager, session, app, DAK_APP_EVENT_APP_BACKGROUNDED, now, 0);
    }
    manager_unlock(manager, irq_state);
    return status;
}

dak_app_session_status dak_app_instance_suspend(
    dak_app_session_manager *manager,
    dak_app_instance_handle handle,
    dak_app_session_principal actor,
    uint64_t now
) {
    uint64_t irq_state;
    dak_app_instance_record *app;
    dak_app_session_record *session;
    dak_app_session_status status;
    if (manager == NULL || !principal_valid(actor)) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    app = app_from_handle(manager, handle);
    if (app == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    status = validate_app_actor(manager, app, actor, &session);
    if (status != DAK_APP_SESSION_OK) { manager_unlock(manager, irq_state); return status; }
    if ((app->state != (uint32_t)DAK_APP_INSTANCE_RUNNING &&
         app->state != (uint32_t)DAK_APP_INSTANCE_BACKGROUND) ||
        now < manager->last_event_ticks || now < app->changed_at) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_BAD_STATE;
    }
    status = event_room(manager, 1u);
    if (status == DAK_APP_SESSION_OK) {
        app->state = (uint32_t)DAK_APP_INSTANCE_SUSPENDED;
        app->changed_at = now;
        clear_foreground(session, handle.slot);
        event_push(manager, session, app, DAK_APP_EVENT_APP_SUSPENDED, now, 0);
    }
    manager_unlock(manager, irq_state);
    return status;
}

dak_app_session_status dak_app_instance_resume(
    dak_app_session_manager *manager,
    dak_app_instance_handle handle,
    dak_app_session_principal actor,
    uint64_t now
) {
    uint64_t irq_state;
    dak_app_instance_record *app;
    dak_app_session_record *session;
    dak_app_session_status status;
    if (manager == NULL || !principal_valid(actor)) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    app = app_from_handle(manager, handle);
    if (app == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    status = validate_app_actor(manager, app, actor, &session);
    if (status != DAK_APP_SESSION_OK) { manager_unlock(manager, irq_state); return status; }
    if (session->state != (uint32_t)DAK_APP_SESSION_ACTIVE ||
        app->state != (uint32_t)DAK_APP_INSTANCE_SUSPENDED ||
        now < manager->last_event_ticks || now < app->changed_at) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_BAD_STATE;
    }
    status = event_room(manager, 1u);
    if (status == DAK_APP_SESSION_OK) {
        app->state = (uint32_t)DAK_APP_INSTANCE_BACKGROUND;
        app->changed_at = now;
        event_push(manager, session, app, DAK_APP_EVENT_APP_RESUMED, now, 0);
    }
    manager_unlock(manager, irq_state);
    return status;
}

dak_app_session_status dak_app_instance_request_stop(
    dak_app_session_manager *manager,
    dak_app_instance_handle handle,
    dak_app_session_principal actor,
    uint64_t now
) {
    uint64_t irq_state;
    dak_app_instance_record *app;
    dak_app_session_record *session;
    dak_app_session_status status;
    if (manager == NULL || !principal_valid(actor)) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    app = app_from_handle(manager, handle);
    if (app == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    status = validate_app_actor(manager, app, actor, &session);
    if (status != DAK_APP_SESSION_OK) { manager_unlock(manager, irq_state); return status; }
    if (!app_live(app)) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_BAD_STATE; }
    if (app->state == (uint32_t)DAK_APP_INSTANCE_STOPPING) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_OK;
    }
    if (now < manager->last_event_ticks || now < app->changed_at) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_INVALID_ARGUMENT;
    }
    status = event_room(manager, 1u);
    if (status == DAK_APP_SESSION_OK) {
        app->state = (uint32_t)DAK_APP_INSTANCE_STOPPING;
        app->changed_at = now;
        clear_foreground(session, handle.slot);
        event_push(manager, session, app, DAK_APP_EVENT_APP_STOPPING, now, 0);
    }
    manager_unlock(manager, irq_state);
    return status;
}

dak_app_session_status dak_app_instance_finish(
    dak_app_session_manager *manager,
    dak_app_instance_handle handle,
    dak_app_session_principal supervisor,
    dak_app_instance_state outcome,
    int64_t exit_code,
    uint64_t now
) {
    uint64_t irq_state;
    dak_app_instance_record *app;
    dak_app_session_record *session;
    dak_app_session_status status;
    if (manager == NULL || !principal_valid(supervisor)) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    if (!principal_equal(supervisor, manager->kernel_authority)) return DAK_APP_SESSION_ACCESS_DENIED;
    irq_state = manager_lock(manager);
    app = app_from_handle(manager, handle);
    if (app == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    session = session_for_app(manager, app);
    if (session == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    status = finish_locked(manager, app, session, handle.slot, outcome, exit_code, now);
    manager_unlock(manager, irq_state);
    return status;
}

dak_app_session_status dak_app_instance_restart(
    dak_app_session_manager *manager,
    dak_app_instance_handle old_handle,
    dak_app_session_principal supervisor,
    dak_app_session_principal new_process,
    uint64_t now,
    dak_app_instance_handle *out_new_app
) {
    uint64_t irq_state;
    dak_app_instance_record *app;
    dak_app_session_record *session;
    dak_app_session_status status;
    if (manager == NULL || out_new_app == NULL || !principal_valid(supervisor) ||
        !principal_valid(new_process)) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    if (!principal_equal(supervisor, manager->kernel_authority)) return DAK_APP_SESSION_ACCESS_DENIED;
    irq_state = manager_lock(manager);
    app = app_from_handle(manager, old_handle);
    if (app == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    session = session_for_app(manager, app);
    if (session == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    if (!state_terminal(app->state) || session->state != (uint32_t)DAK_APP_SESSION_ACTIVE ||
        app->restart_count >= app->restart_limit) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_RESTART_LIMIT;
    }
    if (app->app_generation == UINT64_MAX || app->record_generation == UINT64_MAX ||
        session->active_apps == UINT32_MAX) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_GENERATION_EXHAUSTED;
    }
    if (process_in_use(manager, new_process)) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_DUPLICATE_PROCESS;
    }
    if (now < manager->last_event_ticks) {
        manager_unlock(manager, irq_state); return DAK_APP_SESSION_INVALID_ARGUMENT;
    }
    status = event_room(manager, 1u);
    if (status == DAK_APP_SESSION_OK) {
        ++app->record_generation;
        ++app->app_generation;
        ++app->restart_count;
        app->process = new_process;
        app->state = (uint32_t)DAK_APP_INSTANCE_STARTING;
        app->started_at = now;
        app->changed_at = now;
        app->exit_code = 0;
        ++session->active_apps;
        *out_new_app = make_app_handle(manager, old_handle.slot);
        event_push(manager, session, app, DAK_APP_EVENT_APP_RESTARTED, now, 0);
    }
    manager_unlock(manager, irq_state);
    return status;
}

dak_app_session_status dak_app_instance_get(
    dak_app_session_manager *manager,
    dak_app_instance_handle handle,
    dak_app_session_principal actor,
    dak_app_instance_view *out_view
) {
    uint64_t irq_state;
    dak_app_instance_record *app;
    dak_app_session_record *session;
    dak_app_session_status status;
    if (manager == NULL || out_view == NULL || !principal_valid(actor))
        return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    app = app_from_handle(manager, handle);
    if (app == NULL) { manager_unlock(manager, irq_state); return DAK_APP_SESSION_STALE_HANDLE; }
    status = validate_app_actor(manager, app, actor, &session);
    (void)session;
    if (status == DAK_APP_SESSION_OK) fill_app_view(app, out_view);
    manager_unlock(manager, irq_state);
    return status;
}

dak_app_session_status dak_app_session_event_peek(
    dak_app_session_manager *manager,
    dak_app_session_event *out_event
) {
    uint64_t irq_state;
    if (manager == NULL || out_event == NULL) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    if (manager->event_count == 0u) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_NOT_FOUND;
    }
    *out_event = manager->events[manager->event_head];
    manager_unlock(manager, irq_state);
    return DAK_APP_SESSION_OK;
}

dak_app_session_status dak_app_session_event_ack(
    dak_app_session_manager *manager,
    uint64_t expected_sequence
) {
    uint64_t irq_state;
    if (manager == NULL || expected_sequence == 0u) return DAK_APP_SESSION_INVALID_ARGUMENT;
    if (manager->initialized == 0u) return DAK_APP_SESSION_NOT_INITIALIZED;
    irq_state = manager_lock(manager);
    if (manager->event_count == 0u) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_NOT_FOUND;
    }
    if (manager->events[manager->event_head].sequence != expected_sequence) {
        manager_unlock(manager, irq_state);
        return DAK_APP_SESSION_BAD_STATE;
    }
    memset(&manager->events[manager->event_head], 0,
        sizeof(manager->events[manager->event_head]));
    manager->event_head = (manager->event_head + 1u) % DAK_APP_SESSION_EVENT_CAPACITY;
    --manager->event_count;
    manager_unlock(manager, irq_state);
    return DAK_APP_SESSION_OK;
}

const char *dak_app_session_status_name(dak_app_session_status status) {
    switch (status) {
        case DAK_APP_SESSION_OK: return "ok";
        case DAK_APP_SESSION_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_APP_SESSION_NOT_INITIALIZED: return "not-initialized";
        case DAK_APP_SESSION_ACCESS_DENIED: return "access-denied";
        case DAK_APP_SESSION_STALE_HANDLE: return "stale-handle";
        case DAK_APP_SESSION_TABLE_FULL: return "table-full";
        case DAK_APP_SESSION_BAD_STATE: return "bad-state";
        case DAK_APP_SESSION_EVENT_QUEUE_FULL: return "event-queue-full";
        case DAK_APP_SESSION_SEQUENCE_EXHAUSTED: return "sequence-exhausted";
        case DAK_APP_SESSION_GENERATION_EXHAUSTED: return "generation-exhausted";
        case DAK_APP_SESSION_RESTART_LIMIT: return "restart-limit";
        case DAK_APP_SESSION_DUPLICATE_PROCESS: return "duplicate-process";
        case DAK_APP_SESSION_NOT_FOUND: return "not-found";
        default: return "unknown-status";
    }
}

const char *dak_app_instance_state_name(dak_app_instance_state state) {
    switch (state) {
        case DAK_APP_INSTANCE_UNUSED: return "unused";
        case DAK_APP_INSTANCE_STARTING: return "starting";
        case DAK_APP_INSTANCE_RUNNING: return "running";
        case DAK_APP_INSTANCE_BACKGROUND: return "background";
        case DAK_APP_INSTANCE_SUSPENDED: return "suspended";
        case DAK_APP_INSTANCE_STOPPING: return "stopping";
        case DAK_APP_INSTANCE_EXITED: return "exited";
        case DAK_APP_INSTANCE_CRASHED: return "crashed";
        case DAK_APP_INSTANCE_FAILED: return "failed";
        default: return "unknown";
    }
}
