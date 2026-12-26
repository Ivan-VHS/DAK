#include "desktop_input.h"

#include <stddef.h>
#include <string.h>

static int event_valid(const dak_input_event *event)
{
    if (event == NULL || event->device_id == 0U || event->timestamp_ns == 0U)
        return 0;

    switch (event->type) {
    case DAK_INPUT_KEY:
        return event->code != 0U &&
               (event->value == 0 || event->value == 1 || event->value == 2);
    case DAK_INPUT_POINTER_MOTION:
        return event->code == 0U;
    case DAK_INPUT_POINTER_BUTTON:
        return event->code != 0U && (event->value == 0 || event->value == 1);
    case DAK_INPUT_SCROLL:
        return event->code <= 1U;
    case DAK_INPUT_TOUCH:
        return event->code <= 15U &&
               (event->value == 0 || event->value == 1 || event->value == 2);
    case DAK_INPUT_DISPLAY_CHANGED:
        return event->code == 0U;
    case DAK_INPUT_GAMEPAD_BUTTON:
        return event->code != 0U && (event->value == 0 || event->value == 1);
    case DAK_INPUT_GAMEPAD_AXIS:
        return event->code != 0U && event->value >= -32767 &&
               event->value <= 32767;
    case DAK_INPUT_DEVICE_ADDED:
    case DAK_INPUT_DEVICE_REMOVED:
        return event->code == 0U && event->value == 0;
    default:
        return 0;
    }
}

dak_input_status dak_input_queue_init(dak_input_queue *queue,
                                      dak_input_event *storage,
                                      uint32_t capacity)
{
    if (queue == NULL || storage == NULL) return DAK_INPUT_INVALID_ARGUMENT;
    if (capacity == 0U || capacity > DAK_DESKTOP_INPUT_QUEUE_MAX)
        return DAK_INPUT_INVALID_CAPACITY;

    memset(queue, 0, sizeof(*queue));
    memset(storage, 0, (size_t)capacity * sizeof(*storage));
    queue->events = storage;
    queue->capacity = capacity;
    queue->next_sequence = 1U;
    queue->initialized = 1U;
    return DAK_INPUT_OK;
}

dak_input_status dak_input_queue_push(dak_input_queue *queue,
                                      const dak_input_event *event)
{
    dak_input_event copy;
    if (queue == NULL || queue->initialized != 1U || queue->events == NULL ||
        queue->capacity == 0U || queue->count > queue->capacity ||
        queue->tail >= queue->capacity)
        return DAK_INPUT_INVALID_ARGUMENT;
    if (!event_valid(event)) return DAK_INPUT_INVALID_EVENT;
    if (queue->count >= queue->capacity) return DAK_INPUT_QUEUE_FULL;
    if (queue->next_sequence == 0U) return DAK_INPUT_SEQUENCE_EXHAUSTED;

    copy = *event;
    copy.sequence = queue->next_sequence;
    queue->next_sequence = queue->next_sequence == UINT64_MAX
        ? 0U : queue->next_sequence + 1U;
    queue->events[queue->tail] = copy;
    queue->tail = (queue->tail + 1U) % queue->capacity;
    ++queue->count;
    return DAK_INPUT_OK;
}

dak_input_status dak_input_queue_pop(dak_input_queue *queue,
                                     dak_input_event *event)
{
    if (queue == NULL || event == NULL || queue->initialized != 1U ||
        queue->events == NULL || queue->capacity == 0U ||
        queue->count > queue->capacity || queue->head >= queue->capacity)
        return DAK_INPUT_INVALID_ARGUMENT;
    if (queue->count == 0U) return DAK_INPUT_QUEUE_EMPTY;

    *event = queue->events[queue->head];
    memset(&queue->events[queue->head], 0, sizeof(queue->events[queue->head]));
    queue->head = (queue->head + 1U) % queue->capacity;
    --queue->count;
    return DAK_INPUT_OK;
}

uint32_t dak_input_queue_count(const dak_input_queue *queue)
{
    if (queue == NULL || queue->initialized != 1U) return 0U;
    return queue->count;
}

const char *dak_input_status_name(dak_input_status status)
{
    switch (status) {
    case DAK_INPUT_OK: return "ok";
    case DAK_INPUT_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_INPUT_INVALID_CAPACITY: return "invalid-capacity";
    case DAK_INPUT_INVALID_EVENT: return "invalid-event";
    case DAK_INPUT_QUEUE_FULL: return "queue-full";
    case DAK_INPUT_QUEUE_EMPTY: return "queue-empty";
    case DAK_INPUT_SEQUENCE_EXHAUSTED: return "sequence-exhausted";
    default: return "unknown";
    }
}
