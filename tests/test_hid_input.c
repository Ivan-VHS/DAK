#include "dak/input/hid.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

static void test_keyboard(void)
{
    dak_input_queue q; dak_input_event events[32], event;
    dak_hid_keyboard_state state = {0};
    uint8_t report[8] = {0x02U, 0U, 0x04U, 0U, 0U, 0U, 0U, 0U};
    assert(dak_input_queue_init(&q, events, 32U) == DAK_INPUT_OK);
    assert(dak_hid_boot_keyboard_decode(&q, 1U, 10U, report, &state) == DAK_HID_OK);
    assert(dak_input_queue_count(&q) == 2U);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK);
    assert(event.type == DAK_INPUT_KEY && event.code == 0xe1U && event.value == 1);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK);
    assert(event.code == 0x04U && event.value == 1);
    report[2] = 1U;
    assert(dak_hid_boot_keyboard_decode(&q, 1U, 11U, report, &state) == DAK_HID_ROLLOVER);
    assert(dak_input_queue_count(&q) == 0U);
    memset(report, 0, sizeof(report));
    assert(dak_hid_boot_keyboard_decode(&q, 1U, 12U, report, &state) == DAK_HID_OK);
    assert(dak_input_queue_count(&q) == 2U);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK && event.value == 0);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK && event.value == 0);
}

static void test_mouse(void)
{
    dak_input_queue q; dak_input_event events[16], event;
    dak_hid_mouse_state state = {0};
    const uint8_t report[4] = {0x03U, 5U, 0xfeU, 1U};
    assert(dak_input_queue_init(&q, events, 16U) == DAK_INPUT_OK);
    assert(dak_hid_boot_mouse_decode(&q, 3U, 30U, report, sizeof(report), &state) == DAK_HID_OK);
    assert(dak_input_queue_count(&q) == 4U);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK);
    assert(event.type == DAK_INPUT_POINTER_BUTTON && event.code == 1U);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK && event.code == 2U);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK);
    assert(event.type == DAK_INPUT_POINTER_MOTION && event.x == 5 && event.y == -2);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK);
    assert(event.type == DAK_INPUT_SCROLL && event.value == 1);
}

static void test_gamepad_descriptor_and_decode(void)
{
    static const uint8_t descriptor[] = {
        0x05U,0x01U,0x09U,0x05U,0xa1U,0x01U,
        0x05U,0x09U,0x19U,0x01U,0x29U,0x02U,
        0x15U,0x00U,0x25U,0x01U,0x75U,0x01U,0x95U,0x02U,0x81U,0x02U,
        0x75U,0x06U,0x95U,0x01U,0x81U,0x03U,
        0x05U,0x01U,0x09U,0x30U,0x09U,0x31U,
        0x15U,0x81U,0x25U,0x7fU,0x75U,0x08U,0x95U,0x02U,0x81U,0x02U,0xc0U
    };
    dak_hid_button_field buttons[4];
    dak_hid_axis_field axes[4];
    dak_hid_gamepad_layout layout = {0};
    dak_hid_gamepad_state state = {0};
    dak_input_queue q; dak_input_event events[8], event;
    const uint8_t report[3] = {0x01U, 0x7fU, 0x81U};

    assert(dak_hid_parse_gamepad_descriptor(descriptor, sizeof(descriptor),
        &layout, buttons, 4U, axes, 4U) == DAK_HID_OK);
    assert(layout.report_length == 3U && layout.report_id == 0U);
    assert(layout.button_count == 2U && layout.axis_count == 2U);
    assert(buttons[0].usage == 1U && buttons[0].bit_offset == 0U);
    assert(buttons[1].usage == 2U && buttons[1].bit_offset == 1U);
    assert(axes[0].usage == 0x30U && axes[0].bit_offset == 8U);
    assert(axes[1].usage == 0x31U && axes[1].bit_offset == 16U);
    assert(dak_input_queue_init(&q, events, 8U) == DAK_INPUT_OK);
    assert(dak_hid_gamepad_decode(&q, 5U, 50U, &layout, report, sizeof(report), &state) == DAK_HID_OK);
    assert(dak_input_queue_count(&q) == 4U);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK && event.value == 1);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK && event.value == 0);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK && event.value == 32767);
    assert(dak_input_queue_pop(&q, &event) == DAK_INPUT_OK && event.value == -32767);
    assert(dak_hid_parse_gamepad_descriptor(descriptor, sizeof(descriptor),
        &layout, buttons, 1U, axes, 4U) == DAK_HID_UNSUPPORTED_LAYOUT);
    assert(dak_hid_parse_gamepad_descriptor(descriptor, sizeof(descriptor)-1U,
        &layout, buttons, 4U, axes, 4U) != DAK_HID_OK);
}

int main(void)
{
    test_keyboard();
    test_mouse();
    test_gamepad_descriptor_and_decode();
    return 0;
}
