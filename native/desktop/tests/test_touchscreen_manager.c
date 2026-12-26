#include "dak/desktop/touchscreen_manager.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static dak_touch_event_v1 make_event(uint32_t id, uint32_t phase,
                                     uint32_t x, uint32_t y, uint64_t time)
{
    dak_touch_event_v1 event;
    memset(&event, 0, sizeof(event));
    event.struct_size = (uint32_t)sizeof(event);
    event.version = DAK_TOUCH_ABI;
    event.contact_id = id;
    event.phase = phase;
    event.x = x;
    event.y = y;
    event.timestamp_ns = time;
    return event;
}

static int test_tap_swipe_and_focus_routing(void)
{
    dak_touchscreen_manager manager;
    dak_touch_gesture_v1 gesture;
    dak_touch_event_v1 event;

    CHECK(dak_touchscreen_init(&manager, 20u, 800u, 600u) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_set_focus(&manager, 1u, 100u) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_set_focus(&manager, 42u, 200u) ==
          DAK_TOUCH_PERMISSION_DENIED);

    event = make_event(1u, DAK_TOUCH_DOWN, 20u, 30u, 100u);
    CHECK(dak_touchscreen_feed(&manager, 99u, &event) ==
          DAK_TOUCH_PERMISSION_DENIED);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    event = make_event(1u, DAK_TOUCH_UP, 20u, 30u, 200u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_read_gesture(&manager, 200u, &gesture) ==
          DAK_TOUCH_PERMISSION_DENIED);
    CHECK(dak_touchscreen_read_gesture(&manager, 100u, &gesture) == DAK_TOUCH_OK);
    CHECK(gesture.type == DAK_GESTURE_TAP);
    CHECK(gesture.primary_contact_id == 1u);
    CHECK(gesture.x == 20u && gesture.y == 30u);

    event = make_event(2u, DAK_TOUCH_DOWN, 100u, 100u, 300u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    event = make_event(2u, DAK_TOUCH_MOVE, 180u, 104u, 400u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    event = make_event(2u, DAK_TOUCH_UP, 180u, 104u, 500u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_read_gesture(&manager, 100u, &gesture) == DAK_TOUCH_OK);
    CHECK(gesture.type == DAK_GESTURE_SWIPE_RIGHT);
    CHECK(gesture.delta_x == 80 && gesture.delta_y == 4);
    return 1;
}

static int test_pinch_and_contact_lifecycle(void)
{
    dak_touchscreen_manager manager;
    dak_touch_gesture_v1 gesture;
    dak_touch_event_v1 event;

    CHECK(dak_touchscreen_init(&manager, 20u, 1000u, 1000u) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_set_focus(&manager, 1u, 200u) == DAK_TOUCH_OK);

    event = make_event(10u, DAK_TOUCH_DOWN, 100u, 100u, 100u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    event = make_event(11u, DAK_TOUCH_DOWN, 200u, 100u, 110u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    event = make_event(11u, DAK_TOUCH_MOVE, 260u, 100u, 200u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_read_gesture(&manager, 200u, &gesture) == DAK_TOUCH_OK);
    CHECK(gesture.type == DAK_GESTURE_PINCH_OUT);
    CHECK(gesture.primary_contact_id == 10u);
    CHECK(gesture.secondary_contact_id == 11u);

    event = make_event(10u, DAK_TOUCH_UP, 100u, 100u, 300u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    event = make_event(11u, DAK_TOUCH_UP, 260u, 100u, 310u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    CHECK(manager.pinch_active == false);
    for (size_t i = 0u; i < DAK_TOUCH_MAX_CONTACTS; ++i) {
        CHECK(!manager.contacts[i].active);
    }
    return 1;
}

static int test_bounds_timestamps_and_cancel(void)
{
    dak_touchscreen_manager manager;
    dak_touch_gesture_v1 gesture;
    dak_touch_event_v1 event;

    CHECK(dak_touchscreen_init(&manager, 20u, 320u, 240u) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_set_focus(&manager, 1u, 300u) == DAK_TOUCH_OK);

    event = make_event(1u, DAK_TOUCH_DOWN, 320u, 20u, 100u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OUT_OF_BOUNDS);

    event = make_event(1u, DAK_TOUCH_DOWN, 30u, 40u, 200u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_CONTACT_EXISTS);
    event = make_event(1u, DAK_TOUCH_MOVE, 35u, 45u, 190u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_TIME_NOT_MONOTONIC);
    event = make_event(1u, DAK_TOUCH_CANCEL, 35u, 45u, 210u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_read_gesture(&manager, 300u, &gesture) == DAK_TOUCH_OK);
    CHECK(gesture.type == DAK_GESTURE_CANCELLED);
    CHECK(gesture.primary_contact_id == 1u);
    event = make_event(99u, DAK_TOUCH_UP, 1u, 1u, 220u);
    CHECK(dak_touchscreen_feed(&manager, 20u, &event) ==
          DAK_TOUCH_CONTACT_NOT_FOUND);
    return 1;
}

static int test_cancel_all_and_bounded_gesture_queue(void)
{
    dak_touchscreen_manager manager;
    dak_touch_gesture_v1 gesture;
    dak_touch_event_v1 event;
    uint32_t queue_full_count = 0u;

    CHECK(dak_touchscreen_init(&manager, 20u, 640u, 480u) == DAK_TOUCH_OK);
    CHECK(dak_touchscreen_set_focus(&manager, 1u, 400u) == DAK_TOUCH_OK);

    for (uint32_t i = 0u; i < DAK_TOUCH_GESTURE_QUEUE + 2u; ++i) {
        const uint32_t id = i + 1u;
        event = make_event(id, DAK_TOUCH_DOWN, 10u, 10u, (uint64_t)i * 10u + 1u);
        CHECK(dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_OK);
        event = make_event(id, DAK_TOUCH_UP, 10u, 10u, (uint64_t)i * 10u + 2u);
        if (dak_touchscreen_feed(&manager, 20u, &event) == DAK_TOUCH_QUEUE_FULL) {
            ++queue_full_count;
        }
    }
    CHECK(manager.queue_count == DAK_TOUCH_GESTURE_QUEUE);
    CHECK(queue_full_count >= 1u);
    CHECK(manager.dropped_gestures >= 1u);

    CHECK(dak_touchscreen_read_gesture(&manager, 400u, &gesture) == DAK_TOUCH_OK);
    CHECK(gesture.type == DAK_GESTURE_TAP);
    CHECK(dak_touchscreen_cancel_all(&manager, 99u, 1000u) ==
          DAK_TOUCH_PERMISSION_DENIED);
    return 1;
}

int main(void)
{
    if (!test_tap_swipe_and_focus_routing() ||
        !test_pinch_and_contact_lifecycle() ||
        !test_bounds_timestamps_and_cancel() ||
        !test_cancel_all_and_bounded_gesture_queue()) {
        return 1;
    }
    (void)puts("Duck touchscreen manager tests passed");
    return 0;
}
