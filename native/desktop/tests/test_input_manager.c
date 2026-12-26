#include "dak/desktop/input_manager.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static dak_input_event make_event(uint32_t device_id, uint16_t type,
                                  uint16_t code, int32_t value)
{
    dak_input_event event;
    memset(&event, 0, sizeof(event));
    event.device_id = device_id;
    event.timestamp_ns = 100u;
    event.type = type;
    event.code = code;
    event.value = value;
    return event;
}

static int test_registration_and_device_owner_checks(void)
{
    dak_input_manager manager;
    CHECK(dak_input_manager_init(&manager) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_register_device(
        &manager, 42u, 10u, 20u, DAK_INPUT_DEVICE_KEYBOARD
    ) == DAK_INPUT_MANAGER_PERMISSION_DENIED);
    CHECK(dak_input_manager_register_device(
        &manager, 1u, 10u, 20u, DAK_INPUT_DEVICE_KEYBOARD
    ) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_register_device(
        &manager, 1u, 10u, 21u, DAK_INPUT_DEVICE_POINTER
    ) == DAK_INPUT_MANAGER_DEVICE_EXISTS);
    CHECK(dak_input_manager_register_device(
        &manager, 1u, 11u, 21u, DAK_INPUT_DEVICE_POINTER
    ) == DAK_INPUT_MANAGER_OK);
    CHECK(manager.device_count == 2u);
    CHECK(dak_input_manager_unregister_device(
        &manager, 99u, 10u
    ) == DAK_INPUT_MANAGER_PERMISSION_DENIED);
    CHECK(dak_input_manager_unregister_device(
        &manager, 20u, 10u
    ) == DAK_INPUT_MANAGER_OK);
    CHECK(manager.device_count == 1u);
    CHECK(dak_input_manager_unregister_device(
        &manager, 1u, 10u
    ) == DAK_INPUT_MANAGER_DEVICE_NOT_FOUND);
    return 1;
}

static int test_focused_process_only_receives_input(void)
{
    dak_input_manager manager;
    dak_input_event event;
    dak_input_event received;
    CHECK(dak_input_manager_init(&manager) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_register_device(
        &manager, 1u, 1u, 10u, DAK_INPUT_DEVICE_KEYBOARD
    ) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_set_focus(&manager, 1u, 100u) == DAK_INPUT_MANAGER_OK);
    event = make_event(1u, DAK_INPUT_KEY, 30u, 1);
    CHECK(dak_input_manager_publish(&manager, 11u, &event) ==
          DAK_INPUT_MANAGER_PERMISSION_DENIED);
    CHECK(dak_input_manager_publish(&manager, 10u, &event) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_read(&manager, 200u, &received) ==
          DAK_INPUT_MANAGER_PERMISSION_DENIED);
    CHECK(dak_input_manager_read(&manager, 100u, &received) == DAK_INPUT_MANAGER_OK);
    CHECK(received.device_id == 1u);
    CHECK(received.type == DAK_INPUT_KEY && received.code == 30u);
    CHECK(received.sequence == 1u);
    CHECK(dak_input_manager_read(&manager, 100u, &received) ==
          DAK_INPUT_MANAGER_QUEUE_EMPTY);
    CHECK(dak_input_manager_set_focus(&manager, 42u, 200u) ==
          DAK_INPUT_MANAGER_PERMISSION_DENIED);
    return 1;
}

static int test_device_event_types_are_restricted_and_stale_events_are_dropped(void)
{
    dak_input_manager manager;
    dak_input_event event;
    dak_input_event received;
    CHECK(dak_input_manager_init(&manager) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_register_device(
        &manager, 1u, 2u, 20u, DAK_INPUT_DEVICE_POINTER
    ) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_set_focus(&manager, 1u, 100u) == DAK_INPUT_MANAGER_OK);

    event = make_event(2u, DAK_INPUT_KEY, 30u, 1);
    CHECK(dak_input_manager_publish(&manager, 20u, &event) ==
          DAK_INPUT_MANAGER_INVALID_EVENT);

    event = make_event(2u, DAK_INPUT_POINTER_MOTION, 0u, 0);
    event.x = 5;
    event.y = -2;
    CHECK(dak_input_manager_publish(&manager, 20u, &event) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_unregister_device(&manager, 1u, 2u) ==
          DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_read(&manager, 100u, &received) ==
          DAK_INPUT_MANAGER_QUEUE_EMPTY);

    CHECK(dak_input_manager_publish(&manager, 20u, &event) ==
          DAK_INPUT_MANAGER_STALE_DEVICE);
    return 1;
}

static int test_input_kinds_cover_touch_and_gamepad(void)
{
    dak_input_manager manager;
    dak_input_event event;
    CHECK(dak_input_manager_init(&manager) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_register_device(
        &manager, 1u, 3u, 30u, DAK_INPUT_DEVICE_TOUCHSCREEN
    ) == DAK_INPUT_MANAGER_OK);
    CHECK(dak_input_manager_register_device(
        &manager, 1u, 4u, 40u, DAK_INPUT_DEVICE_GAMEPAD
    ) == DAK_INPUT_MANAGER_OK);

    event = make_event(3u, DAK_INPUT_TOUCH, 0u, 1);
    CHECK(dak_input_manager_publish(&manager, 30u, &event) == DAK_INPUT_MANAGER_OK);
    event = make_event(4u, DAK_INPUT_GAMEPAD_AXIS, 1u, -32767);
    CHECK(dak_input_manager_publish(&manager, 40u, &event) == DAK_INPUT_MANAGER_OK);
    event = make_event(4u, DAK_INPUT_TOUCH, 0u, 1);
    CHECK(dak_input_manager_publish(&manager, 40u, &event) ==
          DAK_INPUT_MANAGER_INVALID_EVENT);
    return 1;
}

int main(void)
{
    if (!test_registration_and_device_owner_checks() ||
        !test_focused_process_only_receives_input() ||
        !test_device_event_types_are_restricted_and_stale_events_are_dropped() ||
        !test_input_kinds_cover_touch_and_gamepad()) {
        return 1;
    }
    (void)puts("Duck input manager tests passed");
    return 0;
}
