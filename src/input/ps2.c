#include "dak/input/ps2.h"

#include <string.h>

#define PS2_STATUS_OBF 0x01U
#define PS2_STATUS_IBF 0x02U
#define PS2_STATUS_AUX 0x20U
#define PS2_CMD_READ_CONFIG 0x20U
#define PS2_CMD_WRITE_CONFIG 0x60U
#define PS2_CMD_DISABLE_KEYBOARD 0xadU
#define PS2_CMD_ENABLE_KEYBOARD 0xaeU
#define PS2_CMD_DISABLE_MOUSE 0xa7U
#define PS2_CMD_ENABLE_MOUSE 0xa8U
#define PS2_CMD_WRITE_MOUSE 0xd4U
#define PS2_CMD_SELF_TEST 0xaaU
#define PS2_CMD_TEST_KEYBOARD 0xabU
#define PS2_CMD_TEST_MOUSE 0xa9U
#define PS2_DEVICE_ACK 0xfaU
#define PS2_DEVICE_RESEND 0xfeU

static void relax_state(dak_ps2_state *state)
{
    if (state->ops.relax != NULL) state->ops.relax(state->ops.context);
}

static int wait_input_clear(dak_ps2_state *state)
{
    for (uint32_t i = 0U; i < state->timeout_iterations; ++i) {
        if ((state->ops.read_status(state->ops.context) & PS2_STATUS_IBF) == 0U)
            return 1;
        relax_state(state);
    }
    return 0;
}

static int wait_output_full(dak_ps2_state *state)
{
    for (uint32_t i = 0U; i < state->timeout_iterations; ++i) {
        if ((state->ops.read_status(state->ops.context) & PS2_STATUS_OBF) != 0U)
            return 1;
        relax_state(state);
    }
    return 0;
}

static int controller_command(dak_ps2_state *state, uint8_t command)
{
    if (!wait_input_clear(state)) return 0;
    state->ops.write_command(state->ops.context, command);
    return 1;
}

static int controller_data(dak_ps2_state *state, uint8_t value)
{
    if (!wait_input_clear(state)) return 0;
    state->ops.write_data(state->ops.context, value);
    return 1;
}

static int controller_read(dak_ps2_state *state, uint8_t *value)
{
    if (value == NULL || !wait_output_full(state)) return 0;
    *value = state->ops.read_data(state->ops.context);
    return 1;
}

static int device_command(dak_ps2_state *state, int mouse, uint8_t command)
{
    for (unsigned attempt = 0U; attempt < 3U; ++attempt) {
        uint8_t response;
        if (mouse && !controller_command(state, PS2_CMD_WRITE_MOUSE)) return 0;
        if (!controller_data(state, command) || !controller_read(state, &response))
            return 0;
        if (response == PS2_DEVICE_ACK) return 1;
        if (response != PS2_DEVICE_RESEND) return 0;
    }
    return 0;
}

static int write_config(dak_ps2_state *state, uint8_t config)
{
    return controller_command(state, PS2_CMD_WRITE_CONFIG) &&
           controller_data(state, config);
}

static int read_config(dak_ps2_state *state, uint8_t *config)
{
    return controller_command(state, PS2_CMD_READ_CONFIG) &&
           controller_read(state, config);
}

static uint64_t timestamp(dak_ps2_state *state)
{
    uint64_t value = state->ops.clock_ns != NULL
        ? state->ops.clock_ns(state->ops.context) : 1U;
    return value == 0U ? 1U : value;
}

static dak_ps2_status push_key(dak_ps2_state *state, uint16_t usage, int down)
{
    dak_input_event event;
    memset(&event, 0, sizeof(event));
    event.device_id = state->keyboard_device_id;
    event.timestamp_ns = timestamp(state);
    event.type = DAK_INPUT_KEY;
    event.code = usage;
    event.value = down != 0 ? 1 : 0;
    event.modifiers = state->keyboard_modifiers;
    return dak_input_queue_push(state->queue, &event) == DAK_INPUT_OK
        ? DAK_PS2_OK : DAK_PS2_INPUT_BACKPRESSURE;
}

static uint16_t key_usage(uint8_t code, int extended)
{
    if (extended != 0) {
        switch (code) {
        case 0x14U: return 0xe4U; /* right control */
        case 0x11U: return 0xe6U; /* right alt */
        case 0x75U: return 0x52U; /* up */
        case 0x72U: return 0x51U; /* down */
        case 0x6bU: return 0x50U; /* left */
        case 0x74U: return 0x4fU; /* right */
        case 0x70U: return 0x4cU; /* delete */
        case 0x71U: return 0x4dU; /* end */
        case 0x6cU: return 0x4aU; /* home */
        case 0x7dU: return 0x4bU; /* page up */
        case 0x7aU: return 0x4eU; /* page down */
        case 0x5aU: return 0x58U; /* keypad enter */
        case 0x4aU: return 0x54U; /* keypad divide */
        default: return 0U;
        }
    }
    switch (code) {
    case 0x1cU: return 0x04U; case 0x32U: return 0x05U;
    case 0x21U: return 0x06U; case 0x23U: return 0x07U;
    case 0x24U: return 0x08U; case 0x2bU: return 0x09U;
    case 0x34U: return 0x0aU; case 0x33U: return 0x0bU;
    case 0x43U: return 0x0cU; case 0x3bU: return 0x0dU;
    case 0x42U: return 0x0eU; case 0x4bU: return 0x0fU;
    case 0x3aU: return 0x10U; case 0x31U: return 0x11U;
    case 0x44U: return 0x12U; case 0x4dU: return 0x13U;
    case 0x15U: return 0x14U; case 0x2dU: return 0x15U;
    case 0x1bU: return 0x16U; case 0x2cU: return 0x17U;
    case 0x3cU: return 0x18U; case 0x2aU: return 0x19U;
    case 0x1dU: return 0x1aU; case 0x22U: return 0x1bU;
    case 0x35U: return 0x1cU; case 0x1aU: return 0x1dU;
    case 0x16U: return 0x1eU; case 0x1eU: return 0x1fU;
    case 0x26U: return 0x20U; case 0x25U: return 0x21U;
    case 0x2eU: return 0x22U; case 0x36U: return 0x23U;
    case 0x3dU: return 0x24U; case 0x3eU: return 0x25U;
    case 0x46U: return 0x26U; case 0x45U: return 0x27U;
    case 0x5aU: return 0x28U; case 0x76U: return 0x29U;
    case 0x66U: return 0x2aU; case 0x0dU: return 0x2bU;
    case 0x29U: return 0x2cU; case 0x4eU: return 0x2dU;
    case 0x55U: return 0x2eU; case 0x54U: return 0x2fU;
    case 0x5bU: return 0x30U; case 0x5dU: return 0x31U;
    case 0x4cU: return 0x33U; case 0x52U: return 0x34U;
    case 0x0eU: return 0x35U; case 0x41U: return 0x36U;
    case 0x49U: return 0x37U; case 0x4aU: return 0x38U;
    case 0x58U: return 0x39U; case 0x12U: return 0xe1U;
    case 0x59U: return 0xe5U; case 0x14U: return 0xe0U;
    case 0x11U: return 0xe2U; case 0x05U: return 0x3aU;
    case 0x06U: return 0x3bU; case 0x04U: return 0x3cU;
    case 0x0cU: return 0x3dU; case 0x03U: return 0x3eU;
    case 0x0bU: return 0x3fU; case 0x83U: return 0x40U;
    case 0x0aU: return 0x41U; case 0x01U: return 0x42U;
    case 0x09U: return 0x43U; case 0x77U: return 0x53U;
    default: return 0U;
    }
}

dak_ps2_status dak_ps2_feed_scancode(dak_ps2_state *state, uint8_t byte)
{
    uint16_t usage;
    int down;
    dak_ps2_status status;
    uint8_t modifier_bit = 0U;

    if (state == NULL || state->initialized != 1U)
        return DAK_PS2_INVALID_ARGUMENT;
    if (byte == 0xe1U) {
        state->keyboard_extended = 0U;
        state->keyboard_break = 0U;
        return DAK_PS2_OK; /* Ignore the multi-byte Pause sequence safely. */
    }
    if (byte == 0xe0U) {
        state->keyboard_extended = 1U;
        return DAK_PS2_OK;
    }
    if (byte == 0xf0U) {
        state->keyboard_break = 1U;
        return DAK_PS2_OK;
    }
    down = state->keyboard_break == 0U;
    usage = key_usage(byte, state->keyboard_extended);
    if (state->keyboard_extended != 0U && byte == 0x14U) modifier_bit = 0x01U;
    else if (state->keyboard_extended != 0U && byte == 0x11U) modifier_bit = 0x02U;
    else if (state->keyboard_extended == 0U && byte == 0x14U) modifier_bit = 0x04U;
    else if (state->keyboard_extended == 0U && byte == 0x11U) modifier_bit = 0x08U;
    else if (state->keyboard_extended == 0U && byte == 0x12U) modifier_bit = 0x10U;
    else if (state->keyboard_extended == 0U && byte == 0x59U) modifier_bit = 0x20U;

    state->keyboard_extended = 0U;
    state->keyboard_break = 0U;
    if (usage == 0U) return DAK_PS2_OK;
    if (modifier_bit != 0U) {
        if (down != 0) state->keyboard_modifiers |= modifier_bit;
        else state->keyboard_modifiers &= (uint8_t)~modifier_bit;
    }
    status = push_key(state, usage, down);
    return status;
}

dak_ps2_status dak_ps2_feed_mouse_byte(dak_ps2_state *state, uint8_t byte)
{
    if (state == NULL || state->initialized != 1U)
        return DAK_PS2_INVALID_ARGUMENT;
    if (state->mouse_packet_count == 0U && (byte & 0x08U) == 0U)
        return DAK_PS2_OK;
    state->mouse_packet[state->mouse_packet_count++] = byte;
    if (state->mouse_packet_count < state->mouse_packet_length) return DAK_PS2_OK;
    {
        uint8_t flags = state->mouse_packet[0];
        int32_t dx = (int8_t)state->mouse_packet[1];
        int32_t dy = (int8_t)state->mouse_packet[2];
        dak_input_event event;
        dak_ps2_status status = DAK_PS2_OK;
        for (uint8_t bit = 0U; bit < 3U; ++bit) {
            uint8_t mask = (uint8_t)(1U << bit);
            uint8_t before = (uint8_t)((state->mouse_buttons & mask) != 0U);
            uint8_t after = (uint8_t)((flags & mask) != 0U);
            if (before != after) {
                memset(&event, 0, sizeof(event));
                event.device_id = state->mouse_device_id;
                event.timestamp_ns = timestamp(state);
                event.type = DAK_INPUT_POINTER_BUTTON;
                event.code = (uint16_t)(bit + 1U);
                event.value = after != 0U ? 1 : 0;
                if (dak_input_queue_push(state->queue, &event) != DAK_INPUT_OK)
                    status = DAK_PS2_INPUT_BACKPRESSURE;
            }
        }
        state->mouse_buttons = flags & 0x07U;
        if ((flags & 0xc0U) == 0U && (dx != 0 || dy != 0)) {
            memset(&event, 0, sizeof(event));
            event.device_id = state->mouse_device_id;
            event.timestamp_ns = timestamp(state);
            event.type = DAK_INPUT_POINTER_MOTION;
            event.x = dx;
            event.y = -dy;
            if (dak_input_queue_push(state->queue, &event) != DAK_INPUT_OK)
                status = DAK_PS2_INPUT_BACKPRESSURE;
        }
        if (state->mouse_packet_length == 4U && (int8_t)state->mouse_packet[3] != 0) {
            memset(&event, 0, sizeof(event));
            event.device_id = state->mouse_device_id;
            event.timestamp_ns = timestamp(state);
            event.type = DAK_INPUT_SCROLL;
            event.value = (int8_t)state->mouse_packet[3];
            if (dak_input_queue_push(state->queue, &event) != DAK_INPUT_OK)
                status = DAK_PS2_INPUT_BACKPRESSURE;
        }
        state->mouse_packet_count = 0U;
        return status;
    }
}

void dak_ps2_irq1(void *handler_context)
{
    dak_ps2_state *state = (dak_ps2_state *)handler_context;
    if (state == NULL || state->initialized != 1U) return;
    if ((state->ops.read_status(state->ops.context) & PS2_STATUS_OBF) == 0U) return;
    (void)dak_ps2_feed_scancode(state, state->ops.read_data(state->ops.context));
}

void dak_ps2_irq12(void *handler_context)
{
    dak_ps2_state *state = (dak_ps2_state *)handler_context;
    if (state == NULL || state->initialized != 1U) return;
    if ((state->ops.read_status(state->ops.context) & PS2_STATUS_OBF) == 0U) return;
    (void)dak_ps2_feed_mouse_byte(state, state->ops.read_data(state->ops.context));
}

dak_ps2_status dak_ps2_init(
    dak_ps2_state *state, const dak_ps2_ops *ops, dak_input_queue *queue,
    uint32_t keyboard_id, uint32_t mouse_id, uint32_t timeout_iterations)
{
    if (state == NULL || ops == NULL || queue == NULL ||
        keyboard_id == 0U || mouse_id == 0U || keyboard_id == mouse_id ||
        ops->read_status == NULL || ops->read_data == NULL ||
        ops->write_command == NULL || ops->write_data == NULL ||
        timeout_iterations == 0U || ops->irq_register == NULL ||
        ops->irq_enable == NULL || ops->irq_disable == NULL ||
        ops->irq_unregister == NULL)
        return DAK_PS2_INVALID_ARGUMENT;
    memset(state, 0, sizeof(*state));
    state->ops = *ops;
    state->queue = queue;
    state->keyboard_device_id = keyboard_id;
    state->mouse_device_id = mouse_id;
    state->timeout_iterations = timeout_iterations;
    state->mouse_packet_length = 3U;
    state->initialized = 1U;
    return DAK_PS2_OK;
}

dak_ps2_status dak_ps2_start(dak_ps2_state *state)
{
    uint8_t config = 0U, response = 0U;
    if (state == NULL || state->initialized != 1U) return DAK_PS2_INVALID_ARGUMENT;

    if (!controller_command(state, PS2_CMD_DISABLE_KEYBOARD) ||
        !controller_command(state, PS2_CMD_DISABLE_MOUSE))
        return DAK_PS2_TIMEOUT;
    for (unsigned i = 0U; i < 32U; ++i) {
        if ((state->ops.read_status(state->ops.context) & PS2_STATUS_OBF) == 0U) break;
        (void)state->ops.read_data(state->ops.context);
    }
    if (!read_config(state, &config)) return DAK_PS2_TIMEOUT;
    config &= (uint8_t)~0x43U; /* Disable both IRQs and controller translation. */
    if (!write_config(state, config) ||
        !controller_command(state, PS2_CMD_SELF_TEST) ||
        !controller_read(state, &response) || response != 0x55U)
        return DAK_PS2_CONTROLLER_FAILED;
    if (!read_config(state, &config)) return DAK_PS2_TIMEOUT;
    config &= (uint8_t)~0x43U;
    if (!write_config(state, config)) return DAK_PS2_TIMEOUT;

    if (!controller_command(state, PS2_CMD_TEST_KEYBOARD) ||
        !controller_read(state, &response) || response != 0x00U)
        return DAK_PS2_KEYBOARD_UNAVAILABLE;
    state->keyboard_available = 1U;
    if (!controller_command(state, PS2_CMD_TEST_MOUSE) ||
        !controller_read(state, &response) || response != 0x00U)
        state->mouse_available = 0U;
    else
        state->mouse_available = 1U;

    if (!controller_command(state, PS2_CMD_ENABLE_KEYBOARD)) return DAK_PS2_TIMEOUT;
    if (state->mouse_available != 0U &&
        !controller_command(state, PS2_CMD_ENABLE_MOUSE)) return DAK_PS2_TIMEOUT;

    if (!device_command(state, 0, 0xf5U) ||
        !device_command(state, 0, 0xf0U) ||
        !device_command(state, 0, 0x02U) ||
        !device_command(state, 0, 0xf4U))
        return DAK_PS2_KEYBOARD_UNAVAILABLE;

    if (state->mouse_available != 0U) {
        if (!device_command(state, 1, 0xf5U) ||
            !device_command(state, 1, 0xf6U) ||
            !device_command(state, 1, 0xf4U))
            state->mouse_available = 0U;
    }

    if (!state->ops.irq_register(state->ops.context, 1U, dak_ps2_irq1, state))
        return DAK_PS2_IRQ_FAILURE;
    state->irq_registered = 1U;
    if (state->mouse_available != 0U &&
        !state->ops.irq_register(state->ops.context, 12U, dak_ps2_irq12, state)) {
        state->ops.irq_unregister(state->ops.context, 1U);
        state->irq_registered = 0U;
        return DAK_PS2_IRQ_FAILURE;
    }
    config |= 0x01U;
    if (state->mouse_available != 0U) config |= 0x02U;
    if (!write_config(state, config) ||
        !state->ops.irq_enable(state->ops.context, 1U) ||
        (state->mouse_available != 0U &&
         !state->ops.irq_enable(state->ops.context, 12U))) {
        dak_ps2_stop(state);
        return DAK_PS2_IRQ_FAILURE;
    }
    return DAK_PS2_OK;
}

void dak_ps2_stop(dak_ps2_state *state)
{
    if (state == NULL || state->initialized != 1U) return;
    if (state->irq_registered != 0U) {
        state->ops.irq_disable(state->ops.context, 1U);
        if (state->mouse_available != 0U)
            state->ops.irq_disable(state->ops.context, 12U);
        state->ops.irq_unregister(state->ops.context, 1U);
        if (state->mouse_available != 0U)
            state->ops.irq_unregister(state->ops.context, 12U);
        state->irq_registered = 0U;
    }
    (void)controller_command(state, PS2_CMD_DISABLE_KEYBOARD);
    (void)controller_command(state, PS2_CMD_DISABLE_MOUSE);
}

const char *dak_ps2_status_name(dak_ps2_status status)
{
    switch (status) {
    case DAK_PS2_OK: return "ok";
    case DAK_PS2_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_PS2_TIMEOUT: return "timeout";
    case DAK_PS2_CONTROLLER_FAILED: return "controller-self-test-failed";
    case DAK_PS2_KEYBOARD_UNAVAILABLE: return "keyboard-unavailable";
    case DAK_PS2_MOUSE_UNAVAILABLE: return "mouse-unavailable";
    case DAK_PS2_IRQ_FAILURE: return "irq-registration-failed";
    case DAK_PS2_INPUT_BACKPRESSURE: return "input-queue-backpressure";
    default: return "unknown";
    }
}
