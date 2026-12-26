#ifndef DAK_INPUT_HID_H
#define DAK_INPUT_HID_H

#include <stddef.h>
#include <stdint.h>
#include "desktop_input.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_HID_BOOT_KEY_COUNT 6U
#define DAK_HID_GAMEPAD_MAX_BUTTONS 32U
#define DAK_HID_GAMEPAD_MAX_AXES 16U

typedef enum dak_hid_status {
    DAK_HID_OK = 0,
    DAK_HID_INVALID_ARGUMENT = 1,
    DAK_HID_INVALID_REPORT = 2,
    DAK_HID_ROLLOVER = 3,
    DAK_HID_UNSUPPORTED_LAYOUT = 4,
    DAK_HID_QUEUE_FULL = 5,
    DAK_HID_SEQUENCE_EXHAUSTED = 6
} dak_hid_status;

typedef struct dak_hid_keyboard_state {
    uint8_t modifiers;
    uint8_t keys[DAK_HID_BOOT_KEY_COUNT];
    uint8_t initialized;
} dak_hid_keyboard_state;

typedef struct dak_hid_mouse_state {
    uint8_t buttons;
    uint8_t initialized;
} dak_hid_mouse_state;

typedef struct dak_hid_button_field {
    uint16_t usage;
    uint16_t bit_offset;
} dak_hid_button_field;

typedef struct dak_hid_axis_field {
    uint16_t usage;
    uint16_t bit_offset;
    uint8_t bit_size;
    uint8_t is_signed;
    int32_t logical_minimum;
    int32_t logical_maximum;
} dak_hid_axis_field;

typedef struct dak_hid_gamepad_layout {
    const dak_hid_button_field *buttons;
    size_t button_count;
    const dak_hid_axis_field *axes;
    size_t axis_count;
    size_t report_length;
    uint8_t report_id;
} dak_hid_gamepad_layout;

typedef struct dak_hid_gamepad_state {
    uint8_t buttons[DAK_HID_GAMEPAD_MAX_BUTTONS];
    int16_t axes[DAK_HID_GAMEPAD_MAX_AXES];
    uint8_t initialized;
} dak_hid_gamepad_state;

/* USB HID boot-protocol reports; keyboard report is exactly 8 bytes. */
dak_hid_status dak_hid_boot_keyboard_decode(
    dak_input_queue *queue, uint32_t device_id, uint64_t timestamp_ns,
    const uint8_t report[8], dak_hid_keyboard_state *state);

/* Boot mouse report is 3 bytes (buttons, X, Y) or 4 bytes with wheel. */
dak_hid_status dak_hid_boot_mouse_decode(
    dak_input_queue *queue, uint32_t device_id, uint64_t timestamp_ns,
    const uint8_t *report, size_t report_length, dak_hid_mouse_state *state);

/* Parse one Generic Desktop joystick/gamepad application collection. */
dak_hid_status dak_hid_parse_gamepad_descriptor(
    const uint8_t *descriptor, size_t descriptor_length,
    dak_hid_gamepad_layout *layout,
    dak_hid_button_field *button_storage, size_t button_capacity,
    dak_hid_axis_field *axis_storage, size_t axis_capacity);

/* Reports passed here exclude the Report ID prefix; transport demultiplexes it. */
dak_hid_status dak_hid_gamepad_decode(
    dak_input_queue *queue, uint32_t device_id, uint64_t timestamp_ns,
    const dak_hid_gamepad_layout *layout, const uint8_t *report,
    size_t report_length, dak_hid_gamepad_state *state);

#ifdef __cplusplus
}
#endif
#endif
