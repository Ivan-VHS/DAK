#include "desktop_core.h"

#include <limits.h>

static void clear_bytes(void *memory, size_t bytes) {
    volatile uint8_t *cursor = (volatile uint8_t *)memory;
    size_t index;
    for (index = 0U; index < bytes; ++index) cursor[index] = 0U;
}

static void core_lock(DakDesktopCore *core) {
    while (atomic_exchange_explicit(&core->lock, 1U, memory_order_acquire) != 0U) {
        /* All protected sections are bounded and contain no callbacks or I/O. */
    }
}

static void core_unlock(DakDesktopCore *core) {
    atomic_store_explicit(&core->lock, 0U, memory_order_release);
}

static int principal_valid(const DakDesktopPrincipal *principal) {
    return principal != NULL && principal->id != 0U &&
           principal->generation != 0U && principal->rights != 0U &&
           (principal->rights & ~DAK_DESKTOP_RIGHT_KNOWN_MASK) == 0U;
}

static int has_right(
    const DakDesktopPrincipal *principal,
    uint64_t right
) {
    return principal_valid(principal) &&
           (principal->rights & right) == right;
}

static int same_owner(
    const DakDesktopPrincipal *left,
    const DakDesktopPrincipal *right
) {
    return left->id == right->id && left->generation == right->generation;
}

static int text_copy(
    char *destination,
    size_t capacity,
    const char *source,
    int allow_empty
) {
    size_t index;
    if (destination == NULL || source == NULL || capacity == 0U) return 0;
    if (!allow_empty && source[0] == '\0') return 0;

    for (index = 0U; index < capacity; ++index) {
        destination[index] = source[index];
        if (source[index] == '\0') return 1;
    }
    destination[capacity - 1U] = '\0';
    return 0;
}

static int bounds_valid(const DakDesktopBounds *bounds) {
    if (bounds == NULL || bounds->x < 0 || bounds->y < 0) return 0;
    if (bounds->width < 320U || bounds->width > 16384U ||
        bounds->height < 200U || bounds->height > 16384U) return 0;
    if ((uint64_t)(uint32_t)bounds->x + bounds->width > INT32_MAX ||
        (uint64_t)(uint32_t)bounds->y + bounds->height > INT32_MAX) return 0;
    return 1;
}

static int geometry_valid(
    const DakDesktopBounds *bounds,
    int32_t x,
    int32_t y,
    uint32_t width,
    uint32_t height
) {
    int64_t right;
    int64_t bottom;
    int64_t bounds_right;
    int64_t bounds_bottom;

    if (bounds == NULL || x < bounds->x || y < bounds->y ||
        width < 160U || width > 16384U ||
        height < 120U || height > 16384U) return 0;

    right = (int64_t)x + (int64_t)width;
    bottom = (int64_t)y + (int64_t)height;
    bounds_right = (int64_t)bounds->x + (int64_t)bounds->width;
    bounds_bottom = (int64_t)bounds->y + (int64_t)bounds->height;

    return right <= bounds_right && bottom <= bounds_bottom;
}

static DakDesktopStatus core_ready(const DakDesktopCore *core) {
    if (core == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    if (core->initialized == 0U) return DAK_DESKTOP_NOT_INITIALIZED;
    return DAK_DESKTOP_OK;
}

static DakDesktopStatus emit_event(
    DakDesktopCore *core,
    const DakDesktopPrincipal *actor,
    DakDesktopEventType type,
    uint64_t object_id,
    uint64_t value
) {
    DakDesktopEvent *event;

    if (core->event_count >= DAK_DESKTOP_MAX_EVENTS) {
        return DAK_DESKTOP_QUEUE_FULL;
    }
    if (core->next_event_sequence == 0U ||
        core->next_event_sequence == UINT64_MAX) {
        return DAK_DESKTOP_OVERFLOW;
    }

    event = &core->events[core->event_tail];
    event->sequence = core->next_event_sequence;
    event->actor_id = actor->id;
    event->actor_generation = actor->generation;
    event->object_id = object_id;
    event->value = value;
    event->type = (uint32_t)type;
    event->reserved = 0U;

    core->next_event_sequence += 1U;
    core->event_tail =
        (core->event_tail + 1U) % DAK_DESKTOP_MAX_EVENTS;
    core->event_count += 1U;
    return DAK_DESKTOP_OK;
}

static DakDesktopWindow *find_window(
    DakDesktopCore *core,
    uint64_t window_id
) {
    size_t index;
    for (index = 0U; index < DAK_DESKTOP_MAX_WINDOWS; ++index) {
        DakDesktopWindow *window = &core->windows[index];
        if (window->active != 0U && window->id == window_id) return window;
    }
    return NULL;
}

static DakDesktopNotification *find_notification(
    DakDesktopCore *core,
    uint64_t notification_id
) {
    size_t index;
    for (index = 0U; index < DAK_DESKTOP_MAX_NOTIFICATIONS; ++index) {
        DakDesktopNotification *notification = &core->notifications[index];
        if (notification->active != 0U &&
            notification->id == notification_id) return notification;
    }
    return NULL;
}

static int window_control_allowed(
    const DakDesktopPrincipal *caller,
    const DakDesktopWindow *window
) {
    if (has_right(caller, DAK_DESKTOP_RIGHT_WINDOW_CONTROL_ANY)) return 1;
    return has_right(caller, DAK_DESKTOP_RIGHT_WINDOW_CONTROL_OWN) &&
           same_owner(caller, &window->owner);
}

DakDesktopStatus dak_desktop_core_init(
    DakDesktopCore *core,
    uint64_t session_id,
    uint64_t session_generation,
    uint16_t workspace_count,
    const DakDesktopBounds *bounds
) {
    if (core == NULL || session_id == 0U || session_generation == 0U ||
        workspace_count == 0U ||
        workspace_count > DAK_DESKTOP_MAX_WORKSPACES ||
        !bounds_valid(bounds)) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }

    clear_bytes(core, sizeof(*core));
    atomic_init(&core->lock, 0U);
    core->bounds = *bounds;
    core->session_id = session_id;
    core->session_generation = session_generation;
    core->workspace_count = workspace_count;
    core->active_workspace = 0U;
    core->next_window_id = 1U;
    core->next_notification_id = 1U;
    core->next_z_order = 1U;
    core->next_event_sequence = 1U;
    core->initialized = 1U;
    return DAK_DESKTOP_OK;
}

DakDesktopStatus dak_desktop_window_create(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    const DakDesktopWindowSpec *spec,
    uint64_t *window_id
) {
    size_t index;
    DakDesktopWindow *slot = NULL;
    DakDesktopStatus status;

    status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!has_right(caller, DAK_DESKTOP_RIGHT_WINDOW_CREATE) ||
        spec == NULL || window_id == NULL ||
        spec->workspace >= core->workspace_count ||
        spec->visible > 1U || spec->focusable > 1U ||
        spec->mode < DAK_DESKTOP_WINDOW_FLOATING ||
        spec->mode > DAK_DESKTOP_WINDOW_DIALOG ||
        (spec->mode == DAK_DESKTOP_WINDOW_DIALOG && spec->visible == 0U) ||
        !geometry_valid(&core->bounds, spec->x, spec->y,
                        spec->width, spec->height)) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }

    {
        char title[DAK_DESKTOP_TITLE_BYTES];
        if (!text_copy(title, sizeof(title), spec->title, 0)) {
            return DAK_DESKTOP_INVALID_ARGUMENT;
        }
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_LOCKED;
    }
    if (core->active_modal_window_id != 0U &&
        spec->mode == DAK_DESKTOP_WINDOW_DIALOG) {
        core_unlock(core);
        return DAK_DESKTOP_INVALID_STATE;
    }
    if (core->next_window_id == UINT64_MAX ||
        core->next_z_order == UINT64_MAX) {
        core_unlock(core);
        return DAK_DESKTOP_OVERFLOW;
    }
    for (index = 0U; index < DAK_DESKTOP_MAX_WINDOWS; ++index) {
        if (core->windows[index].active == 0U) {
            slot = &core->windows[index];
            break;
        }
    }
    if (slot == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_CAPACITY;
    }

    status = emit_event(core, caller, DAK_DESKTOP_EVENT_WINDOW_CREATED,
                        core->next_window_id, spec->workspace);
    if (status != DAK_DESKTOP_OK) {
        core_unlock(core);
        return status;
    }

    clear_bytes(slot, sizeof(*slot));
    slot->id = core->next_window_id;
    slot->owner = *caller;
    slot->z_order = core->next_z_order;
    slot->workspace = spec->workspace;
    slot->mode = spec->mode;
    slot->visible = spec->visible;
    slot->focusable = spec->focusable;
    slot->active = 1U;
    slot->x = spec->x;
    slot->y = spec->y;
    slot->width = spec->width;
    slot->height = spec->height;
    (void)text_copy(slot->title, sizeof(slot->title), spec->title, 0);

    *window_id = slot->id;
    core->next_window_id += 1U;
    core->next_z_order += 1U;
    if (slot->mode == DAK_DESKTOP_WINDOW_DIALOG) {
        core->active_modal_window_id = slot->id;
    }
    core_unlock(core);
    return DAK_DESKTOP_OK;
}

DakDesktopStatus dak_desktop_window_configure(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id,
    int32_t x,
    int32_t y,
    uint32_t width,
    uint32_t height
) {
    DakDesktopWindow *window;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!principal_valid(caller) || window_id == 0U) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }
    if (!geometry_valid(&core->bounds, x, y, width, height)) {
        return DAK_DESKTOP_OUT_OF_BOUNDS;
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_LOCKED;
    }
    window = find_window(core, window_id);
    if (window == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_NOT_FOUND;
    }
    if (!window_control_allowed(caller, window)) {
        core_unlock(core);
        return DAK_DESKTOP_ACCESS_DENIED;
    }
    status = emit_event(core, caller, DAK_DESKTOP_EVENT_WINDOW_CONFIGURED,
                        window_id, ((uint64_t)width << 32U) | height);
    if (status == DAK_DESKTOP_OK) {
        window->x = x;
        window->y = y;
        window->width = width;
        window->height = height;
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_window_set_mode(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id,
    DakDesktopWindowMode mode
) {
    DakDesktopWindow *window;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!principal_valid(caller) || window_id == 0U ||
        mode < DAK_DESKTOP_WINDOW_FLOATING ||
        mode > DAK_DESKTOP_WINDOW_DIALOG) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_LOCKED;
    }
    window = find_window(core, window_id);
    if (window == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_NOT_FOUND;
    }
    if (!window_control_allowed(caller, window)) {
        core_unlock(core);
        return DAK_DESKTOP_ACCESS_DENIED;
    }
    if (mode == DAK_DESKTOP_WINDOW_DIALOG &&
        core->active_modal_window_id != 0U &&
        core->active_modal_window_id != window_id) {
        core_unlock(core);
        return DAK_DESKTOP_INVALID_STATE;
    }

    status = emit_event(core, caller, DAK_DESKTOP_EVENT_WINDOW_MODE_CHANGED,
                        window_id, (uint64_t)mode);
    if (status == DAK_DESKTOP_OK) {
        window->mode = (uint8_t)mode;
        if (mode == DAK_DESKTOP_WINDOW_MAXIMIZED ||
            mode == DAK_DESKTOP_WINDOW_FULLSCREEN) {
            window->x = core->bounds.x;
            window->y = core->bounds.y;
            window->width = core->bounds.width;
            window->height = core->bounds.height;
        }
        if (mode == DAK_DESKTOP_WINDOW_DIALOG) {
            core->active_modal_window_id = window_id;
        } else if (core->active_modal_window_id == window_id) {
            core->active_modal_window_id = 0U;
        }
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_window_minimize(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id
) {
    DakDesktopWindow *window;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!principal_valid(caller) || window_id == 0U) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_LOCKED;
    }
    window = find_window(core, window_id);
    if (window == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_NOT_FOUND;
    }
    if (!window_control_allowed(caller, window)) {
        core_unlock(core);
        return DAK_DESKTOP_ACCESS_DENIED;
    }
    if (core->active_modal_window_id == window_id) {
        core_unlock(core);
        return DAK_DESKTOP_INVALID_STATE;
    }
    if (window->minimized != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_OK;
    }

    status = emit_event(core, caller, DAK_DESKTOP_EVENT_WINDOW_MINIMIZED,
                        window_id, window->workspace);
    if (status == DAK_DESKTOP_OK) {
        window->minimized = 1U;
        window->visible = 0U;
        if (core->focused_window_id == window_id) {
            core->focused_window_id = 0U;
        }
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_window_restore(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id
) {
    DakDesktopWindow *window;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!principal_valid(caller) || window_id == 0U) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_LOCKED;
    }
    window = find_window(core, window_id);
    if (window == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_NOT_FOUND;
    }
    if (!window_control_allowed(caller, window)) {
        core_unlock(core);
        return DAK_DESKTOP_ACCESS_DENIED;
    }
    if (window->minimized == 0U) {
        core_unlock(core);
        return DAK_DESKTOP_OK;
    }

    status = emit_event(core, caller, DAK_DESKTOP_EVENT_WINDOW_RESTORED,
                        window_id, window->workspace);
    if (status == DAK_DESKTOP_OK) {
        window->minimized = 0U;
        window->visible = 1U;
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_window_at(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint32_t active_index,
    DakDesktopWindow *window
) {
    uint32_t found = 0U;
    size_t index;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!has_right(caller, DAK_DESKTOP_RIGHT_OBSERVE) || window == NULL) {
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    core_lock(core);
    for (index = 0U; index < DAK_DESKTOP_MAX_WINDOWS; ++index) {
        const DakDesktopWindow *candidate = &core->windows[index];
        if (candidate->active == 0U) continue;
        if (found == active_index) {
            *window = *candidate;
            /* Rights are authority, never enumeration metadata. */
            window->owner.rights = 0U;
            core_unlock(core);
            return DAK_DESKTOP_OK;
        }
        found += 1U;
    }
    core_unlock(core);
    return DAK_DESKTOP_NOT_FOUND;
}

DakDesktopStatus dak_desktop_window_set_visible(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id,
    int visible
) {
    DakDesktopWindow *window;
    DakDesktopEventType event_type;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!principal_valid(caller) || window_id == 0U ||
        (visible != 0 && visible != 1)) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_LOCKED;
    }
    window = find_window(core, window_id);
    if (window == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_NOT_FOUND;
    }
    if (!window_control_allowed(caller, window)) {
        core_unlock(core);
        return DAK_DESKTOP_ACCESS_DENIED;
    }
    if (window->visible == (uint8_t)visible) {
        core_unlock(core);
        return DAK_DESKTOP_OK;
    }

    event_type = visible != 0
        ? (window->minimized != 0U
            ? DAK_DESKTOP_EVENT_WINDOW_RESTORED
            : DAK_DESKTOP_EVENT_WINDOW_SHOWN)
        : DAK_DESKTOP_EVENT_WINDOW_HIDDEN;
    status = emit_event(core, caller, event_type, window_id, (uint64_t)visible);
    if (status == DAK_DESKTOP_OK) {
        window->visible = (uint8_t)visible;
        if (visible != 0) window->minimized = 0U;
        if (visible == 0 && core->focused_window_id == window_id) {
            core->focused_window_id = 0U;
        }
        if (visible == 0 && core->active_modal_window_id == window_id) {
            core->active_modal_window_id = 0U;
        }
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_window_focus(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id
) {
    DakDesktopWindow *window;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!principal_valid(caller) || window_id == 0U ||
        (!has_right(caller, DAK_DESKTOP_RIGHT_WINDOW_FOCUS) &&
         !has_right(caller, DAK_DESKTOP_RIGHT_WINDOW_CONTROL_ANY) &&
         !has_right(caller, DAK_DESKTOP_RIGHT_WINDOW_CONTROL_OWN))) {
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_LOCKED;
    }
    window = find_window(core, window_id);
    if (window == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_NOT_FOUND;
    }
    if (window->visible == 0U || window->focusable == 0U ||
        window->workspace != core->active_workspace ||
        (core->active_modal_window_id != 0U &&
         core->active_modal_window_id != window_id)) {
        core_unlock(core);
        return DAK_DESKTOP_INVALID_STATE;
    }
    if (!has_right(caller, DAK_DESKTOP_RIGHT_WINDOW_FOCUS) &&
        !window_control_allowed(caller, window)) {
        core_unlock(core);
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    status = emit_event(core, caller, DAK_DESKTOP_EVENT_WINDOW_FOCUSED,
                        window_id, window->workspace);
    if (status == DAK_DESKTOP_OK) {
        core->focused_window_id = window_id;
        if (core->next_z_order != UINT64_MAX) {
            window->z_order = core->next_z_order;
            core->next_z_order += 1U;
        }
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_window_close(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id
) {
    DakDesktopWindow *window;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!principal_valid(caller) || window_id == 0U) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_LOCKED;
    }
    window = find_window(core, window_id);
    if (window == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_NOT_FOUND;
    }
    if (!window_control_allowed(caller, window)) {
        core_unlock(core);
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    status = emit_event(core, caller, DAK_DESKTOP_EVENT_WINDOW_CLOSED,
                        window_id, window->workspace);
    if (status == DAK_DESKTOP_OK) {
        if (core->focused_window_id == window_id) {
            core->focused_window_id = 0U;
        }
        if (core->active_modal_window_id == window_id) {
            core->active_modal_window_id = 0U;
        }
        clear_bytes(window, sizeof(*window));
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_workspace_switch(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint16_t workspace
) {
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!has_right(caller, DAK_DESKTOP_RIGHT_WORKSPACE_CONTROL) ||
        workspace >= core->workspace_count) {
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_LOCKED;
    }
    if (workspace == core->active_workspace) {
        core_unlock(core);
        return DAK_DESKTOP_OK;
    }
    if (core->active_modal_window_id != 0U) {
        DakDesktopWindow *modal =
            find_window(core, core->active_modal_window_id);
        if (modal != NULL && modal->workspace != workspace) {
            core_unlock(core);
            return DAK_DESKTOP_INVALID_STATE;
        }
    }

    status = emit_event(core, caller, DAK_DESKTOP_EVENT_WORKSPACE_CHANGED,
                        core->session_id, workspace);
    if (status == DAK_DESKTOP_OK) {
        core->active_workspace = workspace;
        core->focused_window_id = 0U;
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_session_lock(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller
) {
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!has_right(caller, DAK_DESKTOP_RIGHT_SESSION_LOCK)) {
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    core_lock(core);
    if (core->session_locked != 0U) {
        core_unlock(core);
        return DAK_DESKTOP_INVALID_STATE;
    }
    status = emit_event(core, caller, DAK_DESKTOP_EVENT_SESSION_LOCKED,
                        core->session_id, core->session_generation);
    if (status == DAK_DESKTOP_OK) {
        core->session_locked = 1U;
        core->focused_window_id = 0U;
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_session_unlock(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    DakDesktopCredentialVerifier verifier,
    void *verifier_context
) {
    uint64_t generation;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!has_right(caller, DAK_DESKTOP_RIGHT_SESSION_UNLOCK) ||
        verifier == NULL) {
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    core_lock(core);
    if (core->session_locked == 0U) {
        core_unlock(core);
        return DAK_DESKTOP_INVALID_STATE;
    }
    generation = core->session_generation;
    core_unlock(core);

    if (verifier(verifier_context, caller->id, caller->generation) == 0) {
        return DAK_DESKTOP_VERIFICATION_FAILED;
    }

    core_lock(core);
    if (core->session_locked == 0U ||
        core->session_generation != generation) {
        core_unlock(core);
        return DAK_DESKTOP_INVALID_STATE;
    }
    status = emit_event(core, caller, DAK_DESKTOP_EVENT_SESSION_UNLOCKED,
                        core->session_id, core->session_generation);
    if (status == DAK_DESKTOP_OK) core->session_locked = 0U;
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_notification_post(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    const char *title,
    const char *body,
    uint64_t created_at_ns,
    uint64_t expires_at_ns,
    uint64_t *notification_id
) {
    size_t index;
    DakDesktopNotification *slot = NULL;
    char checked_title[DAK_DESKTOP_NOTIFICATION_TITLE_BYTES];
    char checked_body[DAK_DESKTOP_NOTIFICATION_BODY_BYTES];
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!has_right(caller, DAK_DESKTOP_RIGHT_NOTIFICATION_POST) ||
        notification_id == NULL || created_at_ns == 0U ||
        (expires_at_ns != 0U && expires_at_ns <= created_at_ns) ||
        !text_copy(checked_title, sizeof(checked_title), title, 0) ||
        !text_copy(checked_body, sizeof(checked_body), body, 0)) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }

    core_lock(core);
    if (core->next_notification_id == UINT64_MAX) {
        core_unlock(core);
        return DAK_DESKTOP_OVERFLOW;
    }
    for (index = 0U; index < DAK_DESKTOP_MAX_NOTIFICATIONS; ++index) {
        if (core->notifications[index].active == 0U) {
            slot = &core->notifications[index];
            break;
        }
    }
    if (slot == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_CAPACITY;
    }

    status = emit_event(core, caller, DAK_DESKTOP_EVENT_NOTIFICATION_POSTED,
                        core->next_notification_id, expires_at_ns);
    if (status == DAK_DESKTOP_OK) {
        clear_bytes(slot, sizeof(*slot));
        slot->id = core->next_notification_id;
        slot->owner = *caller;
        slot->created_at_ns = created_at_ns;
        slot->expires_at_ns = expires_at_ns;
        slot->unread = 1U;
        slot->active = 1U;
        (void)text_copy(slot->title, sizeof(slot->title), checked_title, 0);
        (void)text_copy(slot->body, sizeof(slot->body), checked_body, 0);
        *notification_id = slot->id;
        core->next_notification_id += 1U;
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_notification_at(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint32_t active_index,
    DakDesktopNotification *notification
) {
    uint32_t found = 0U;
    size_t index;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!has_right(caller, DAK_DESKTOP_RIGHT_OBSERVE) ||
        (!has_right(caller, DAK_DESKTOP_RIGHT_NOTIFICATION_POST) &&
         !has_right(caller, DAK_DESKTOP_RIGHT_NOTIFICATION_ANY)) ||
        notification == NULL) {
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    core_lock(core);
    for (index = 0U; index < DAK_DESKTOP_MAX_NOTIFICATIONS; ++index) {
        const DakDesktopNotification *candidate = &core->notifications[index];
        if (candidate->active == 0U) continue;
        if (!has_right(caller, DAK_DESKTOP_RIGHT_NOTIFICATION_ANY) &&
            !same_owner(caller, &candidate->owner)) continue;
        if (found == active_index) {
            *notification = *candidate;
            /* Capability masks are not disclosed to notification readers. */
            notification->owner.rights = 0U;
            core_unlock(core);
            return DAK_DESKTOP_OK;
        }
        found += 1U;
    }
    core_unlock(core);
    return DAK_DESKTOP_NOT_FOUND;
}

DakDesktopStatus dak_desktop_notification_dismiss(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t notification_id
) {
    DakDesktopNotification *notification;
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!principal_valid(caller) || notification_id == 0U) {
        return DAK_DESKTOP_INVALID_ARGUMENT;
    }

    core_lock(core);
    notification = find_notification(core, notification_id);
    if (notification == NULL) {
        core_unlock(core);
        return DAK_DESKTOP_NOT_FOUND;
    }
    if (!has_right(caller, DAK_DESKTOP_RIGHT_NOTIFICATION_ANY) &&
        (!has_right(caller, DAK_DESKTOP_RIGHT_NOTIFICATION_POST) ||
         !same_owner(caller, &notification->owner))) {
        core_unlock(core);
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    status = emit_event(core, caller, DAK_DESKTOP_EVENT_NOTIFICATION_DISMISSED,
                        notification_id, 0U);
    if (status == DAK_DESKTOP_OK) {
        clear_bytes(notification, sizeof(*notification));
    }
    core_unlock(core);
    return status;
}

DakDesktopStatus dak_desktop_event_pop(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    DakDesktopEvent *event
) {
    DakDesktopStatus status = core_ready(core);
    if (status != DAK_DESKTOP_OK) return status;
    if (!has_right(caller, DAK_DESKTOP_RIGHT_OBSERVE) || event == NULL) {
        return DAK_DESKTOP_ACCESS_DENIED;
    }

    core_lock(core);
    if (core->event_count == 0U) {
        core_unlock(core);
        return DAK_DESKTOP_QUEUE_EMPTY;
    }
    *event = core->events[core->event_head];
    clear_bytes(&core->events[core->event_head],
                sizeof(core->events[core->event_head]));
    core->event_head =
        (core->event_head + 1U) % DAK_DESKTOP_MAX_EVENTS;
    core->event_count -= 1U;
    core_unlock(core);
    return DAK_DESKTOP_OK;
}

const char *dak_desktop_status_name(DakDesktopStatus status) {
    switch (status) {
    case DAK_DESKTOP_OK: return "ok";
    case DAK_DESKTOP_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_DESKTOP_NOT_INITIALIZED: return "not-initialized";
    case DAK_DESKTOP_ACCESS_DENIED: return "access-denied";
    case DAK_DESKTOP_NOT_FOUND: return "not-found";
    case DAK_DESKTOP_CAPACITY: return "capacity";
    case DAK_DESKTOP_QUEUE_FULL: return "queue-full";
    case DAK_DESKTOP_QUEUE_EMPTY: return "queue-empty";
    case DAK_DESKTOP_LOCKED: return "locked";
    case DAK_DESKTOP_INVALID_STATE: return "invalid-state";
    case DAK_DESKTOP_OUT_OF_BOUNDS: return "out-of-bounds";
    case DAK_DESKTOP_OVERFLOW: return "overflow";
    case DAK_DESKTOP_VERIFICATION_FAILED: return "verification-failed";
    }
    return "unknown";
}
