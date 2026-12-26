#include "dak/input/hid.h"

#include <limits.h>
#include <string.h>

static dak_input_event make_event(uint32_t device, uint64_t time,
                                  uint16_t type, uint16_t code, int32_t value)
{
    dak_input_event event;
    memset(&event, 0, sizeof(event));
    event.device_id = device;
    event.timestamp_ns = time;
    event.type = type;
    event.code = code;
    event.value = value;
    return event;
}

static int queue_preflight(const dak_input_queue *q, size_t count)
{
    if (q == NULL || q->initialized != 1U || q->events == NULL ||
        q->capacity == 0U || q->count > q->capacity || q->tail >= q->capacity)
        return 0;
    if (count > (size_t)(q->capacity - q->count)) return 0;
    if (count != 0U && (q->next_sequence == 0U ||
        (uint64_t)(count - 1U) > UINT64_MAX - q->next_sequence)) return -1;
    return 1;
}

static dak_hid_status push_batch(dak_input_queue *q,
                                 const dak_input_event *events, size_t count)
{
    int available = queue_preflight(q, count);
    if (available == 0) return DAK_HID_QUEUE_FULL;
    if (available < 0) return DAK_HID_SEQUENCE_EXHAUSTED;
    for (size_t i = 0U; i < count; ++i) {
        if (dak_input_queue_push(q, &events[i]) != DAK_INPUT_OK)
            return DAK_HID_INVALID_ARGUMENT;
    }
    return DAK_HID_OK;
}

static int contains_key(const uint8_t keys[DAK_HID_BOOT_KEY_COUNT], uint8_t key)
{
    for (size_t i = 0U; i < DAK_HID_BOOT_KEY_COUNT; ++i)
        if (keys[i] == key) return 1;
    return 0;
}

dak_hid_status dak_hid_boot_keyboard_decode(
    dak_input_queue *q, uint32_t device, uint64_t time,
    const uint8_t report[8], dak_hid_keyboard_state *state)
{
    dak_input_event pending[20];
    size_t count = 0U;
    const uint8_t *keys;

    if (q == NULL || report == NULL || state == NULL || device == 0U || time == 0U)
        return DAK_HID_INVALID_ARGUMENT;
    keys = report + 2U;
    for (size_t i = 0U; i < DAK_HID_BOOT_KEY_COUNT; ++i) {
        if (keys[i] >= 1U && keys[i] <= 3U) return DAK_HID_ROLLOVER;
        if (keys[i] > 0xe7U) return DAK_HID_INVALID_REPORT;
        if (keys[i] != 0U)
            for (size_t j = i + 1U; j < DAK_HID_BOOT_KEY_COUNT; ++j)
                if (keys[i] == keys[j]) return DAK_HID_INVALID_REPORT;
    }

    for (uint8_t bit = 0U; bit < 8U; ++bit) {
        uint8_t mask = (uint8_t)(1U << bit);
        uint8_t before = (uint8_t)(state->initialized != 0U &&
                                   (state->modifiers & mask) != 0U);
        uint8_t after = (uint8_t)((report[0] & mask) != 0U);
        if (before != after)
            pending[count++] = make_event(device, time, DAK_INPUT_KEY,
                (uint16_t)(0xe0U + bit), after != 0U ? 1 : 0);
    }
    for (size_t i = 0U; i < DAK_HID_BOOT_KEY_COUNT; ++i) {
        if (state->keys[i] != 0U && !contains_key(keys, state->keys[i]))
            pending[count++] = make_event(device, time, DAK_INPUT_KEY, state->keys[i], 0);
    }
    for (size_t i = 0U; i < DAK_HID_BOOT_KEY_COUNT; ++i) {
        if (keys[i] != 0U &&
            !(state->initialized != 0U && contains_key(state->keys, keys[i])))
            pending[count++] = make_event(device, time, DAK_INPUT_KEY, keys[i], 1);
    }
    {
        dak_hid_status status = push_batch(q, pending, count);
        if (status != DAK_HID_OK) return status;
    }
    state->modifiers = report[0];
    memcpy(state->keys, keys, DAK_HID_BOOT_KEY_COUNT);
    state->initialized = 1U;
    return DAK_HID_OK;
}

dak_hid_status dak_hid_boot_mouse_decode(
    dak_input_queue *q, uint32_t device, uint64_t time,
    const uint8_t *report, size_t length, dak_hid_mouse_state *state)
{
    dak_input_event pending[10];
    size_t count = 0U;
    int32_t dx, dy;

    if (q == NULL || report == NULL || state == NULL || device == 0U || time == 0U ||
        (length != 3U && length != 4U)) return DAK_HID_INVALID_ARGUMENT;
    dx = report[1] < 0x80U ? (int32_t)report[1] : (int32_t)report[1] - 256;
    dy = report[2] < 0x80U ? (int32_t)report[2] : (int32_t)report[2] - 256;
    for (uint8_t bit = 0U; bit < 8U; ++bit) {
        uint8_t mask = (uint8_t)(1U << bit);
        uint8_t before = (uint8_t)(state->initialized != 0U &&
                                   (state->buttons & mask) != 0U);
        uint8_t after = (uint8_t)((report[0] & mask) != 0U);
        if (before != after)
            pending[count++] = make_event(device, time, DAK_INPUT_POINTER_BUTTON,
                (uint16_t)(bit + 1U), after != 0U ? 1 : 0);
    }
    if (dx != 0 || dy != 0) {
        pending[count] = make_event(device, time, DAK_INPUT_POINTER_MOTION, 0U, 0);
        pending[count].x = dx;
        pending[count].y = dy;
        ++count;
    }
    if (length == 4U && report[3] != 0U) {
        int32_t wheel = report[3] < 0x80U ? (int32_t)report[3] :
                        (int32_t)report[3] - 256;
        pending[count++] = make_event(device, time, DAK_INPUT_SCROLL, 0U, wheel);
    }
    {
        dak_hid_status status = push_batch(q, pending, count);
        if (status != DAK_HID_OK) return status;
    }
    state->buttons = report[0];
    state->initialized = 1U;
    return DAK_HID_OK;
}

static int extract_bits(const uint8_t *report, size_t length,
                        uint16_t offset, uint8_t bits, uint32_t *out)
{
    size_t total = length * 8U;
    uint32_t value = 0U;
    if (bits == 0U || bits > 32U || (size_t)offset > total ||
        (size_t)bits > total - (size_t)offset) return 0;
    for (uint8_t i = 0U; i < bits; ++i) {
        size_t at = (size_t)offset + i;
        if ((report[at / 8U] & (uint8_t)(1U << (at % 8U))) != 0U)
            value |= UINT32_C(1) << i;
    }
    *out = value;
    return 1;
}

static int32_t axis_raw_value(uint32_t raw, const dak_hid_axis_field *field)
{
    int64_t value = raw;
    if (field->is_signed != 0U &&
        (raw & (UINT32_C(1) << (field->bit_size - 1U))) != 0U)
        value -= INT64_C(1) << field->bit_size;
    return (int32_t)value;
}

static int16_t normalize_axis(int32_t value, int32_t low, int32_t high)
{
    int64_t clamped = value;
    int64_t scaled;
    if (clamped < low) clamped = low;
    if (clamped > high) clamped = high;
    scaled = ((clamped - low) * INT64_C(65534)) /
             ((int64_t)high - low) - INT64_C(32767);
    if (scaled < -32767) scaled = -32767;
    if (scaled > 32767) scaled = 32767;
    return (int16_t)scaled;
}

dak_hid_status dak_hid_gamepad_decode(
    dak_input_queue *q, uint32_t device, uint64_t time,
    const dak_hid_gamepad_layout *layout, const uint8_t *report,
    size_t length, dak_hid_gamepad_state *state)
{
    dak_input_event pending[DAK_HID_GAMEPAD_MAX_BUTTONS + DAK_HID_GAMEPAD_MAX_AXES];
    uint8_t buttons[DAK_HID_GAMEPAD_MAX_BUTTONS];
    int16_t axes[DAK_HID_GAMEPAD_MAX_AXES];
    size_t count = 0U;

    if (q == NULL || layout == NULL || report == NULL || state == NULL ||
        device == 0U || time == 0U || layout->report_length == 0U ||
        layout->report_length != length || layout->report_length > 4096U ||
        (layout->button_count != 0U && layout->buttons == NULL) ||
        (layout->axis_count != 0U && layout->axes == NULL) ||
        layout->button_count > DAK_HID_GAMEPAD_MAX_BUTTONS ||
        layout->axis_count > DAK_HID_GAMEPAD_MAX_AXES)
        return DAK_HID_INVALID_ARGUMENT;

    for (size_t i = 0U; i < layout->button_count; ++i) {
        uint32_t raw;
        const dak_hid_button_field *field = &layout->buttons[i];
        if (field->usage == 0U || !extract_bits(report, length, field->bit_offset, 1U, &raw))
            return DAK_HID_INVALID_REPORT;
        buttons[i] = (uint8_t)(raw != 0U);
        if (state->initialized == 0U || state->buttons[i] != buttons[i])
            pending[count++] = make_event(device, time, DAK_INPUT_GAMEPAD_BUTTON,
                                           field->usage, buttons[i]);
    }
    for (size_t i = 0U; i < layout->axis_count; ++i) {
        uint32_t raw;
        int32_t value;
        const dak_hid_axis_field *field = &layout->axes[i];
        if (field->usage == 0U || field->bit_size == 0U || field->bit_size > 32U ||
            field->is_signed > 1U || field->logical_minimum >= field->logical_maximum ||
            !extract_bits(report, length, field->bit_offset, field->bit_size, &raw))
            return DAK_HID_INVALID_REPORT;
        value = axis_raw_value(raw, field);
        if (value < field->logical_minimum || value > field->logical_maximum)
            return DAK_HID_INVALID_REPORT;
        axes[i] = normalize_axis(value, field->logical_minimum, field->logical_maximum);
        if (state->initialized == 0U || state->axes[i] != axes[i])
            pending[count++] = make_event(device, time, DAK_INPUT_GAMEPAD_AXIS,
                                           field->usage, axes[i]);
    }
    {
        dak_hid_status status = push_batch(q, pending, count);
        if (status != DAK_HID_OK) return status;
    }
    memcpy(state->buttons, buttons, layout->button_count);
    memcpy(state->axes, axes, layout->axis_count * sizeof(axes[0]));
    state->initialized = 1U;
    return DAK_HID_OK;
}

/* Minimal bounded descriptor parser: one report ID and one gamepad collection. */
typedef struct hid_global {
    uint32_t page, size, count, report_id;
    int32_t logical_min, logical_max;
} hid_global;

typedef struct hid_usage {
    uint16_t page, usage;
} hid_usage;

static int32_t signed_item(uint32_t raw, uint8_t bytes)
{
    unsigned bits = (unsigned)bytes * 8U;
    int64_t value = raw;
    if (bits != 0U && bits < 32U &&
        (raw & (UINT32_C(1) << (bits - 1U))) != 0U)
        value -= INT64_C(1) << bits;
    else if (bits == 32U && (raw & UINT32_C(0x80000000)) != 0U)
        value -= INT64_C(0x100000000);
    return (int32_t)value;
}

dak_hid_status dak_hid_parse_gamepad_descriptor(
    const uint8_t *data, size_t length, dak_hid_gamepad_layout *layout,
    dak_hid_button_field *button_storage, size_t button_capacity,
    dak_hid_axis_field *axis_storage, size_t axis_capacity)
{
    hid_global global = {0U, 0U, 0U, 0U, 0, 0};
    hid_global stack[8];
    hid_usage usages[64];
    uint8_t collection_gamepad[32];
    size_t stack_depth = 0U, usage_count = 0U, offset = 0U;
    uint16_t usage_min = 0U, usage_max = 0U, usage_page = 0U;
    uint8_t have_min = 0U, have_max = 0U, report_id_seen = 0U, depth = 0U;
    uint32_t report_bits = 0U;
    dak_hid_gamepad_layout parsed;

    if (data == NULL || layout == NULL || length == 0U || length > 65536U ||
        (button_capacity != 0U && button_storage == NULL) ||
        (axis_capacity != 0U && axis_storage == NULL) ||
        button_capacity > DAK_HID_GAMEPAD_MAX_BUTTONS ||
        axis_capacity > DAK_HID_GAMEPAD_MAX_AXES)
        return DAK_HID_INVALID_ARGUMENT;
    memset(&parsed, 0, sizeof(parsed));

    while (offset < length) {
        uint8_t prefix = data[offset++], size, type, tag;
        uint32_t value = 0U;
        if (prefix == 0xfeU) {
            uint8_t long_size;
            if (length - offset < 2U) return DAK_HID_INVALID_REPORT;
            long_size = data[offset++];
            ++offset;
            if ((size_t)long_size > length - offset) return DAK_HID_INVALID_REPORT;
            offset += long_size;
            continue;
        }
        switch (prefix & 3U) {
        case 0U: size = 0U; break;
        case 1U: size = 1U; break;
        case 2U: size = 2U; break;
        default: size = 4U; break;
        }
        type = (uint8_t)((prefix >> 2U) & 3U);
        tag = (uint8_t)(prefix >> 4U);
        if ((size_t)size > length - offset) return DAK_HID_INVALID_REPORT;
        for (uint8_t i = 0U; i < size; ++i)
            value |= (uint32_t)data[offset + i] << (8U * i);
        offset += size;

        if (type == 1U) { /* Global */
            switch (tag) {
            case 0U: if (value > UINT16_MAX) return DAK_HID_INVALID_REPORT; global.page = value; break;
            case 1U: global.logical_min = signed_item(value, size); break;
            case 2U:
                global.logical_max = global.logical_min < 0 ?
                    signed_item(value, size) :
                    (value > INT32_MAX ? INT32_MIN : (int32_t)value);
                if (global.logical_max == INT32_MIN) return DAK_HID_INVALID_REPORT;
                break;
            case 7U: if (value == 0U || value > 32U) return DAK_HID_INVALID_REPORT; global.size = value; break;
            case 8U:
                if (size != 1U || value == 0U || value > UINT8_MAX) return DAK_HID_INVALID_REPORT;
                if (report_id_seen != 0U && parsed.report_id != (uint8_t)value)
                    return DAK_HID_UNSUPPORTED_LAYOUT;
                parsed.report_id = (uint8_t)value; report_id_seen = 1U; break;
            case 9U: if (value == 0U || value > 64U) return DAK_HID_INVALID_REPORT; global.count = value; break;
            case 10U: if (size != 0U || stack_depth >= 8U) return DAK_HID_INVALID_REPORT; stack[stack_depth++] = global; break;
            case 11U: if (size != 0U || stack_depth == 0U) return DAK_HID_INVALID_REPORT; global = stack[--stack_depth]; break;
            default: break;
            }
        } else if (type == 2U) { /* Local */
            uint16_t page = (uint16_t)global.page;
            uint16_t usage = (uint16_t)(value & 0xffffU);
            if (size == 4U && (value >> 16U) != 0U) page = (uint16_t)(value >> 16U);
            if (tag == 0U) {
                if (usage_count >= 64U) return DAK_HID_UNSUPPORTED_LAYOUT;
                usages[usage_count++] = (hid_usage){page, usage};
            } else if (tag == 1U) {
                usage_min = usage; usage_page = page; have_min = 1U;
            } else if (tag == 2U) {
                usage_max = usage;
                if (have_min == 0U || usage_page != page || usage < usage_min)
                    return DAK_HID_INVALID_REPORT;
                have_max = 1U;
            }
        } else if (type == 0U) { /* Main */
            if (tag == 10U) {
                uint8_t parent = depth != 0U ? collection_gamepad[depth - 1U] : 0U;
                uint8_t gamepad = parent;
                if ((value & 0xffU) == 1U && usage_count != 0U &&
                    usages[usage_count - 1U].page == 1U &&
                    (usages[usage_count - 1U].usage == 4U ||
                     usages[usage_count - 1U].usage == 5U)) gamepad = 1U;
                if (depth >= 32U) return DAK_HID_INVALID_REPORT;
                collection_gamepad[depth++] = gamepad;
            } else if (tag == 12U) {
                if (size != 0U || depth == 0U) return DAK_HID_INVALID_REPORT;
                --depth;
            } else if (tag == 8U) { /* Input */
                uint64_t field_bits;
                uint8_t in_gamepad = depth != 0U ? collection_gamepad[depth - 1U] : 0U;
                if (global.size == 0U || global.count == 0U) return DAK_HID_INVALID_REPORT;
                field_bits = (uint64_t)global.size * global.count;
                if (field_bits > UINT32_MAX || report_bits > UINT32_MAX - field_bits)
                    return DAK_HID_INVALID_REPORT;
                if (in_gamepad != 0U && (value & 1U) == 0U && (value & 2U) != 0U) {
                    for (uint32_t i = 0U; i < global.count; ++i) {
                        uint16_t page = (uint16_t)global.page, usage = 0U;
                        if (i < usage_count) { page = usages[i].page; usage = usages[i].usage; }
                        else if (have_min != 0U && have_max != 0U &&
                                 (uint32_t)usage_min + i <= usage_max) {
                            page = usage_page; usage = (uint16_t)(usage_min + i);
                        } else if (usage_count == 1U) {
                            page = usages[0].page; usage = usages[0].usage;
                        }
                        if (page == 9U) {
                            if (global.size != 1U || usage == 0U ||
                                parsed.button_count >= button_capacity ||
                                (uint64_t)report_bits + i * global.size > UINT16_MAX)
                                return DAK_HID_UNSUPPORTED_LAYOUT;
                            button_storage[parsed.button_count++] =
                                (dak_hid_button_field){usage,
                                    (uint16_t)(report_bits + i * global.size)};
                        } else if (page == 1U && usage >= 0x30U && usage <= 0x38U) {
                            if (parsed.axis_count >= axis_capacity ||
                                global.logical_min >= global.logical_max ||
                                (global.logical_min < 0 && global.size < 2U) ||
                                (uint64_t)report_bits + i * global.size > UINT16_MAX)
                                return DAK_HID_UNSUPPORTED_LAYOUT;
                            axis_storage[parsed.axis_count++] =
                                (dak_hid_axis_field){usage,
                                    (uint16_t)(report_bits + i * global.size),
                                    (uint8_t)global.size,
                                    (uint8_t)(global.logical_min < 0),
                                    global.logical_min, global.logical_max};
                        }
                    }
                }
                report_bits += (uint32_t)field_bits;
            }
            usage_count = 0U; have_min = 0U; have_max = 0U; usage_page = 0U;
        }
    }

    if (depth != 0U || report_bits == 0U ||
        (parsed.button_count == 0U && parsed.axis_count == 0U))
        return DAK_HID_UNSUPPORTED_LAYOUT;
    parsed.buttons = button_storage;
    parsed.axes = axis_storage;
    parsed.report_length = ((size_t)report_bits + 7U) / 8U;
    if (parsed.report_length == 0U || parsed.report_length > 4096U)
        return DAK_HID_UNSUPPORTED_LAYOUT;
    *layout = parsed;
    return DAK_HID_OK;
}
