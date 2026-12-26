#include "dak/desktop/touchscreen_manager.h"

#include <string.h>

#define TOUCH_TAP_MAX_NS UINT64_C(350000000)
#define TOUCH_MOVE_THRESHOLD_SQUARED UINT64_C(144)
#define TOUCH_SWIPE_THRESHOLD 32u

static dak_touch_contact *find_contact(
    dak_touchscreen_manager *manager,
    uint32_t contact_id
)
{
    if (manager == NULL || contact_id == 0u) return NULL;
    for (size_t i = 0u; i < DAK_TOUCH_MAX_CONTACTS; ++i) {
        dak_touch_contact *contact = &manager->contacts[i];
        if (contact->active && contact->contact_id == contact_id) return contact;
    }
    return NULL;
}

static uint32_t active_contact_count(const dak_touchscreen_manager *manager)
{
    uint32_t count = 0u;
    for (size_t i = 0u; i < DAK_TOUCH_MAX_CONTACTS; ++i) {
        if (manager->contacts[i].active) ++count;
    }
    return count;
}

static uint64_t distance_squared(uint32_t x0, uint32_t y0,
                                 uint32_t x1, uint32_t y1)
{
    const int64_t dx = (int64_t)x1 - x0;
    const int64_t dy = (int64_t)y1 - y0;
    return (uint64_t)(dx * dx) + (uint64_t)(dy * dy);
}

static dak_touch_status enqueue_gesture(
    dak_touchscreen_manager *manager,
    const dak_touch_gesture_v1 *gesture
)
{
    uint32_t index;
    if (manager->queue_count >= DAK_TOUCH_GESTURE_QUEUE) {
        ++manager->dropped_gestures;
        return DAK_TOUCH_QUEUE_FULL;
    }
    index = (manager->queue_head + manager->queue_count) %
        DAK_TOUCH_GESTURE_QUEUE;
    manager->gestures[index] = *gesture;
    ++manager->queue_count;
    return DAK_TOUCH_OK;
}

static bool first_two_contacts(
    dak_touchscreen_manager *manager,
    dak_touch_contact **first,
    dak_touch_contact **second
)
{
    *first = NULL;
    *second = NULL;
    for (size_t i = 0u; i < DAK_TOUCH_MAX_CONTACTS; ++i) {
        dak_touch_contact *contact = &manager->contacts[i];
        if (!contact->active) continue;
        if (*first == NULL) *first = contact;
        else {
            *second = contact;
            return true;
        }
    }
    return false;
}

static void reset_pinch_if_single_contact(dak_touchscreen_manager *manager)
{
    if (active_contact_count(manager) < 2u) {
        manager->pinch_active = false;
        manager->pinch_emitted = false;
        manager->pinch_start_distance_squared = 0u;
    }
}

static dak_touch_status update_pinch(
    dak_touchscreen_manager *manager,
    uint64_t timestamp_ns
)
{
    dak_touch_contact *first;
    dak_touch_contact *second;
    uint64_t current_distance;
    dak_touch_gesture_v1 gesture;

    if (manager->pinch_emitted ||
        !first_two_contacts(manager, &first, &second)) return DAK_TOUCH_OK;
    current_distance = distance_squared(first->x, first->y, second->x, second->y);
    if (!manager->pinch_active) {
        manager->pinch_active = true;
        manager->pinch_start_distance_squared = current_distance;
        return DAK_TOUCH_OK;
    }
    if (manager->pinch_start_distance_squared == 0u) {
        manager->pinch_start_distance_squared = current_distance;
        return DAK_TOUCH_OK;
    }

    memset(&gesture, 0, sizeof(gesture));
    if (current_distance * 4u <
        manager->pinch_start_distance_squared * 3u) {
        gesture.type = DAK_GESTURE_PINCH_IN;
    } else if (current_distance * 4u >
               manager->pinch_start_distance_squared * 5u) {
        gesture.type = DAK_GESTURE_PINCH_OUT;
    } else {
        return DAK_TOUCH_OK;
    }
    gesture.primary_contact_id = first->contact_id;
    gesture.secondary_contact_id = second->contact_id;
    gesture.x = (first->x + second->x) / 2u;
    gesture.y = (first->y + second->y) / 2u;
    gesture.timestamp_ns = timestamp_ns;
    manager->pinch_emitted = true;
    return enqueue_gesture(manager, &gesture);
}

dak_touch_status dak_touchscreen_init(
    dak_touchscreen_manager *manager,
    uint32_t input_service_process,
    uint32_t surface_width,
    uint32_t surface_height
)
{
    if (manager == NULL || input_service_process == 0u ||
        surface_width == 0u || surface_height == 0u ||
        surface_width > DAK_TOUCH_MAX_DIMENSION ||
        surface_height > DAK_TOUCH_MAX_DIMENSION) {
        return DAK_TOUCH_INVALID_ARGUMENT;
    }
    memset(manager, 0, sizeof(*manager));
    manager->input_service_process = input_service_process;
    manager->surface_width = surface_width;
    manager->surface_height = surface_height;
    manager->initialized = true;
    return DAK_TOUCH_OK;
}

dak_touch_status dak_touchscreen_set_focus(
    dak_touchscreen_manager *manager,
    uint32_t compositor_process,
    uint32_t focused_process
)
{
    if (manager == NULL || !manager->initialized ||
        compositor_process == 0u || focused_process == 0u) {
        return DAK_TOUCH_INVALID_ARGUMENT;
    }
    if (compositor_process != DAK_TOUCH_SYSTEM_PROCESS) {
        return DAK_TOUCH_PERMISSION_DENIED;
    }
    manager->focused_process = focused_process;
    return DAK_TOUCH_OK;
}

dak_touch_status dak_touchscreen_feed(
    dak_touchscreen_manager *manager,
    uint32_t input_service_process,
    const dak_touch_event_v1 *event
)
{
    dak_touch_contact *contact;
    if (manager == NULL || !manager->initialized || event == NULL ||
        event->struct_size != (uint32_t)sizeof(*event) ||
        event->version != DAK_TOUCH_ABI || event->contact_id == 0u ||
        event->timestamp_ns == 0u ||
        event->phase < DAK_TOUCH_DOWN || event->phase > DAK_TOUCH_CANCEL) {
        return DAK_TOUCH_INVALID_ARGUMENT;
    }
    if (input_service_process != manager->input_service_process) {
        return DAK_TOUCH_PERMISSION_DENIED;
    }
    if (event->x >= manager->surface_width || event->y >= manager->surface_height) {
        return DAK_TOUCH_OUT_OF_BOUNDS;
    }

    contact = find_contact(manager, event->contact_id);
    if (event->phase == DAK_TOUCH_DOWN) {
        dak_touch_contact *slot = NULL;
        if (contact != NULL) return DAK_TOUCH_CONTACT_EXISTS;
        for (size_t i = 0u; i < DAK_TOUCH_MAX_CONTACTS; ++i) {
            if (!manager->contacts[i].active) {
                slot = &manager->contacts[i];
                break;
            }
        }
        if (slot == NULL) return DAK_TOUCH_CAPACITY;
        memset(slot, 0, sizeof(*slot));
        slot->contact_id = event->contact_id;
        slot->start_x = event->x;
        slot->start_y = event->y;
        slot->x = event->x;
        slot->y = event->y;
        slot->start_ns = event->timestamp_ns;
        slot->last_ns = event->timestamp_ns;
        slot->active = true;
        if (active_contact_count(manager) >= 2u && !manager->pinch_active) {
            dak_touch_contact *first;
            dak_touch_contact *second;
            if (first_two_contacts(manager, &first, &second)) {
                manager->pinch_active = true;
                manager->pinch_start_distance_squared = distance_squared(
                    first->x, first->y, second->x, second->y);
                manager->pinch_emitted = false;
            }
        }
        return DAK_TOUCH_OK;
    }

    if (contact == NULL) return DAK_TOUCH_CONTACT_NOT_FOUND;
    if (event->timestamp_ns < contact->last_ns) return DAK_TOUCH_TIME_NOT_MONOTONIC;

    contact->last_ns = event->timestamp_ns;
    contact->x = event->x;
    contact->y = event->y;
    if (distance_squared(contact->start_x, contact->start_y,
                         contact->x, contact->y) > TOUCH_MOVE_THRESHOLD_SQUARED) {
        contact->moved = true;
    }

    if (event->phase == DAK_TOUCH_MOVE) {
        return update_pinch(manager, event->timestamp_ns);
    }

    if (event->phase == DAK_TOUCH_CANCEL) {
        dak_touch_gesture_v1 gesture;
        memset(&gesture, 0, sizeof(gesture));
        gesture.type = DAK_GESTURE_CANCELLED;
        gesture.primary_contact_id = contact->contact_id;
        gesture.x = contact->x;
        gesture.y = contact->y;
        gesture.timestamp_ns = event->timestamp_ns;
        memset(contact, 0, sizeof(*contact));
        reset_pinch_if_single_contact(manager);
        return enqueue_gesture(manager, &gesture);
    }

    if (event->phase == DAK_TOUCH_UP) {
        dak_touch_gesture_v1 gesture;
        dak_touch_status status = DAK_TOUCH_OK;
        const uint32_t contacts_before_release = active_contact_count(manager);
        memset(&gesture, 0, sizeof(gesture));
        if (contacts_before_release == 1u && !manager->pinch_emitted) {
            const int32_t dx = (int32_t)contact->x - (int32_t)contact->start_x;
            const int32_t dy = (int32_t)contact->y - (int32_t)contact->start_y;
            const uint64_t duration = event->timestamp_ns - contact->start_ns;
            if (!contact->moved && duration <= TOUCH_TAP_MAX_NS) {
                gesture.type = DAK_GESTURE_TAP;
            } else if (contact->moved &&
                       ((dx >= (int32_t)TOUCH_SWIPE_THRESHOLD) ||
                        (dx <= -(int32_t)TOUCH_SWIPE_THRESHOLD) ||
                        (dy >= (int32_t)TOUCH_SWIPE_THRESHOLD) ||
                        (dy <= -(int32_t)TOUCH_SWIPE_THRESHOLD))) {
                if (dx < 0 && (uint32_t)(-dx) >= (uint32_t)(dy < 0 ? -dy : dy)) {
                    gesture.type = DAK_GESTURE_SWIPE_LEFT;
                } else if (dx > 0 && (uint32_t)dx >= (uint32_t)(dy < 0 ? -dy : dy)) {
                    gesture.type = DAK_GESTURE_SWIPE_RIGHT;
                } else if (dy < 0) {
                    gesture.type = DAK_GESTURE_SWIPE_UP;
                } else {
                    gesture.type = DAK_GESTURE_SWIPE_DOWN;
                }
            }
            if (gesture.type != 0u) {
                gesture.primary_contact_id = contact->contact_id;
                gesture.x = contact->x;
                gesture.y = contact->y;
                gesture.delta_x = dx;
                gesture.delta_y = dy;
                gesture.timestamp_ns = event->timestamp_ns;
                status = enqueue_gesture(manager, &gesture);
            }
        }
        memset(contact, 0, sizeof(*contact));
        reset_pinch_if_single_contact(manager);
        return status;
    }
    return DAK_TOUCH_INVALID_ARGUMENT;
}

dak_touch_status dak_touchscreen_read_gesture(
    dak_touchscreen_manager *manager,
    uint32_t focused_process,
    dak_touch_gesture_v1 *out_gesture
)
{
    if (manager == NULL || !manager->initialized ||
        focused_process == 0u || out_gesture == NULL) {
        return DAK_TOUCH_INVALID_ARGUMENT;
    }
    if (manager->focused_process != focused_process) {
        return DAK_TOUCH_PERMISSION_DENIED;
    }
    if (manager->queue_count == 0u) return DAK_TOUCH_QUEUE_EMPTY;
    *out_gesture = manager->gestures[manager->queue_head];
    memset(&manager->gestures[manager->queue_head], 0,
           sizeof(manager->gestures[manager->queue_head]));
    manager->queue_head = (manager->queue_head + 1u) % DAK_TOUCH_GESTURE_QUEUE;
    --manager->queue_count;
    return DAK_TOUCH_OK;
}

dak_touch_status dak_touchscreen_cancel_all(
    dak_touchscreen_manager *manager,
    uint32_t input_service_process,
    uint64_t timestamp_ns
)
{
    dak_touch_status overall = DAK_TOUCH_OK;
    if (manager == NULL || !manager->initialized ||
        input_service_process == 0u || timestamp_ns == 0u) {
        return DAK_TOUCH_INVALID_ARGUMENT;
    }
    if (input_service_process != manager->input_service_process) {
        return DAK_TOUCH_PERMISSION_DENIED;
    }
    for (size_t i = 0u; i < DAK_TOUCH_MAX_CONTACTS; ++i) {
        if (manager->contacts[i].active &&
            timestamp_ns < manager->contacts[i].last_ns) {
            return DAK_TOUCH_TIME_NOT_MONOTONIC;
        }
    }
    for (size_t i = 0u; i < DAK_TOUCH_MAX_CONTACTS; ++i) {
        dak_touch_contact *contact = &manager->contacts[i];
        if (contact->active) {
            dak_touch_gesture_v1 gesture;
            memset(&gesture, 0, sizeof(gesture));
            gesture.type = DAK_GESTURE_CANCELLED;
            gesture.primary_contact_id = contact->contact_id;
            gesture.x = contact->x;
            gesture.y = contact->y;
            gesture.timestamp_ns = timestamp_ns;
            if (enqueue_gesture(manager, &gesture) != DAK_TOUCH_OK) {
                overall = DAK_TOUCH_QUEUE_FULL;
            }
            memset(contact, 0, sizeof(*contact));
        }
    }
    reset_pinch_if_single_contact(manager);
    return overall;
}

const char *dak_touch_status_name(dak_touch_status status)
{
    switch (status) {
        case DAK_TOUCH_OK: return "ok";
        case DAK_TOUCH_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_TOUCH_PERMISSION_DENIED: return "permission-denied";
        case DAK_TOUCH_OUT_OF_BOUNDS: return "out-of-bounds";
        case DAK_TOUCH_CONTACT_NOT_FOUND: return "contact-not-found";
        case DAK_TOUCH_CONTACT_EXISTS: return "contact-exists";
        case DAK_TOUCH_CAPACITY: return "capacity";
        case DAK_TOUCH_QUEUE_FULL: return "queue-full";
        case DAK_TOUCH_QUEUE_EMPTY: return "queue-empty";
        case DAK_TOUCH_TIME_NOT_MONOTONIC: return "time-not-monotonic";
        case DAK_TOUCH_OVERFLOW: return "overflow";
        default: return "unknown";
    }
}
