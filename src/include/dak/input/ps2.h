#ifndef DAK_INPUT_PS2_H
#define DAK_INPUT_PS2_H

#include <stddef.h>
#include <stdint.h>
#include "desktop_input.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_ps2_status {
    DAK_PS2_OK = 0,
    DAK_PS2_INVALID_ARGUMENT = 1,
    DAK_PS2_TIMEOUT = 2,
    DAK_PS2_CONTROLLER_FAILED = 3,
    DAK_PS2_KEYBOARD_UNAVAILABLE = 4,
    DAK_PS2_MOUSE_UNAVAILABLE = 5,
    DAK_PS2_IRQ_FAILURE = 6,
    DAK_PS2_INPUT_BACKPRESSURE = 7
} dak_ps2_status;

typedef void (*dak_ps2_irq_handler_fn)(void *handler_context);
typedef struct dak_ps2_ops {
    void *context;
    uint8_t (*read_status)(void *context);
    uint8_t (*read_data)(void *context);
    void (*write_command)(void *context, uint8_t command);
    void (*write_data)(void *context, uint8_t value);
    uint64_t (*clock_ns)(void *context);
    void (*relax)(void *context);
    int (*irq_register)(void *context, uint8_t irq,
                        dak_ps2_irq_handler_fn handler, void *handler_context);
    int (*irq_enable)(void *context, uint8_t irq);
    void (*irq_disable)(void *context, uint8_t irq);
    void (*irq_unregister)(void *context, uint8_t irq);
} dak_ps2_ops;

typedef struct dak_ps2_state {
    dak_ps2_ops ops;
    dak_input_queue *queue;
    uint32_t keyboard_device_id;
    uint32_t mouse_device_id;
    uint32_t timeout_iterations;
    uint8_t keyboard_available;
    uint8_t mouse_available;
    uint8_t irq_registered;
    uint8_t keyboard_break;
    uint8_t keyboard_extended;
    uint8_t keyboard_modifiers;
    uint8_t mouse_packet[4];
    uint8_t mouse_packet_count;
    uint8_t mouse_packet_length;
    uint8_t mouse_buttons;
    uint8_t initialized;
} dak_ps2_state;

dak_ps2_status dak_ps2_init(
    dak_ps2_state *state, const dak_ps2_ops *ops, dak_input_queue *queue,
    uint32_t keyboard_device_id, uint32_t mouse_device_id,
    uint32_t timeout_iterations);
dak_ps2_status dak_ps2_start(dak_ps2_state *state);
void dak_ps2_stop(dak_ps2_state *state);
void dak_ps2_irq1(void *handler_context);
void dak_ps2_irq12(void *handler_context);
dak_ps2_status dak_ps2_feed_scancode(dak_ps2_state *state, uint8_t byte);
dak_ps2_status dak_ps2_feed_mouse_byte(dak_ps2_state *state, uint8_t byte);
const char *dak_ps2_status_name(dak_ps2_status status);

#ifdef __cplusplus
}
#endif
#endif
