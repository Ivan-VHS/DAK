#include "dak/game/input_router.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <string.h>

static void test_controller_attach_mapping_and_hotplug(void) {
    DakGameInputRouter router;
    DakGameInputDeviceSlot devices[4];
    DakGameInputBinding bindings[8];
    DakGameActionEvent events[8];
    DakGameInputDeviceHandle device;
    DakGameInputDeviceHandle stale;
    DakGameActionEvent event;
    DakGameInputBinding button = {1u, 10u, 100u, DAK_GAME_INPUT_BUTTON, 0, 32767};
    DakGameInputBinding axis = {1u, 20u, 200u, DAK_GAME_INPUT_AXIS, 5000, 32767};

    assert(dak_game_input_router_init(&router, devices, 4u, bindings, 8u,
                                      events, 8u) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_device_connect(&router, 0xAAu, 1u, &device) ==
           DAK_GAME_INPUT_OK);
    stale = device;
    assert(dak_game_input_device_connect(&router, 0xAAu, 1u, &device) ==
           DAK_GAME_INPUT_DUPLICATE_DEVICE);
    assert(dak_game_input_bind(&router, &button) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_bind(&router, &axis) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_bind(&router, &axis) == DAK_GAME_INPUT_INVALID_ARGUMENT);

    assert(dak_game_input_route(&router, device, DAK_GAME_INPUT_BUTTON,
                                10u, 1, 100u) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_route(&router, device, DAK_GAME_INPUT_AXIS,
                                20u, 10000, 110u) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_pop(&router, &event) == DAK_GAME_INPUT_OK);
    assert(event.sequence == 1u && event.action_id == 100u);
    assert(event.value_q15 == 32767 && event.kind == DAK_GAME_INPUT_BUTTON);
    assert(event.device.index == device.index &&
           event.device.generation == device.generation);
    assert(dak_game_input_pop(&router, &event) == DAK_GAME_INPUT_OK);
    assert(event.sequence == 2u && event.action_id == 200u);
    assert(event.value_q15 > 0 && event.value_q15 < 10000);

    assert(dak_game_input_route(&router, device, DAK_GAME_INPUT_BUTTON,
                                999u, 1, 120u) == DAK_GAME_INPUT_UNMAPPED);
    assert(dak_game_input_route(&router, device, DAK_GAME_INPUT_AXIS,
                                20u, 32768, 130u) == DAK_GAME_INPUT_INVALID_ARGUMENT);
    assert(dak_game_input_route(&router, device, DAK_GAME_INPUT_AXIS,
                                20u, 0, 105u) == DAK_GAME_INPUT_TIMESTAMP_REGRESSION);

    assert(dak_game_input_device_disconnect(&router, device) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_route(&router, stale, DAK_GAME_INPUT_BUTTON,
                                10u, 1, 140u) == DAK_GAME_INPUT_STALE_DEVICE);
    assert(dak_game_input_device_connect(&router, 0xBBu, 1u, &device) ==
           DAK_GAME_INPUT_OK);
    assert(device.index == stale.index);
    assert(device.generation == stale.generation + 1u);
}

static void test_axis_deadzone_and_negative_scaling(void) {
    DakGameInputRouter router;
    DakGameInputDeviceSlot devices[1];
    DakGameInputBinding bindings[2];
    DakGameActionEvent events[2];
    DakGameInputDeviceHandle device;
    DakGameActionEvent event;
    DakGameInputBinding axis = {5u, 7u, 70u, DAK_GAME_INPUT_AXIS, 10000, 16384};

    assert(dak_game_input_router_init(&router, devices, 1u, bindings, 2u,
                                      events, 2u) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_device_connect(&router, 55u, 5u, &device) ==
           DAK_GAME_INPUT_OK);
    assert(dak_game_input_bind(&router, &axis) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_route(&router, device, DAK_GAME_INPUT_AXIS,
                                7u, 9000, 1u) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_pop(&router, &event) == DAK_GAME_INPUT_OK);
    assert(event.value_q15 == 0);
    assert(dak_game_input_route(&router, device, DAK_GAME_INPUT_AXIS,
                                7u, -32767, 2u) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_pop(&router, &event) == DAK_GAME_INPUT_OK);
    assert(event.value_q15 < 0);
    assert(event.value_q15 >= -16384);
}

static void test_fanout_backpressure_is_atomic(void) {
    DakGameInputRouter router;
    DakGameInputDeviceSlot devices[1];
    DakGameInputBinding bindings[4];
    DakGameActionEvent events[1];
    DakGameInputDeviceHandle device;
    DakGameActionEvent event;
    DakGameInputBinding first = {1u, 9u, 90u, DAK_GAME_INPUT_BUTTON, 0, 32767};
    DakGameInputBinding second = {1u, 9u, 91u, DAK_GAME_INPUT_BUTTON, 0, 32767};

    assert(dak_game_input_router_init(&router, devices, 1u, bindings, 4u,
                                      events, 1u) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_device_connect(&router, 99u, 1u, &device) ==
           DAK_GAME_INPUT_OK);
    assert(dak_game_input_bind(&router, &first) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_bind(&router, &second) == DAK_GAME_INPUT_OK);
    assert(dak_game_input_route(&router, device, DAK_GAME_INPUT_BUTTON,
                                9u, 1, 1u) == DAK_GAME_INPUT_BACKPRESSURE);
    assert(router.event_count == 0u && router.next_sequence == 0u);
    assert(dak_game_input_pop(&router, &event) == DAK_GAME_INPUT_QUEUE_EMPTY);
    assert(dak_game_input_route(&router, device, DAK_GAME_INPUT_BUTTON,
                                9u, 2, 2u) == DAK_GAME_INPUT_INVALID_ARGUMENT);
}

int main(void) {
    test_controller_attach_mapping_and_hotplug();
    test_axis_deadzone_and_negative_scaling();
    test_fanout_backpressure_is_atomic();
    return 0;
}
