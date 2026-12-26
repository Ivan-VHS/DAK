#ifndef DAK_DESKTOP_INPUT_H
#define DAK_DESKTOP_INPUT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DESKTOP_INPUT_QUEUE_MAX 256U

typedef enum {
    DAK_INPUT_KEY = 1,
    DAK_INPUT_POINTER_MOTION = 2,
    DAK_INPUT_POINTER_BUTTON = 3,
    DAK_INPUT_SCROLL = 4,
    DAK_INPUT_TOUCH = 5,
    DAK_INPUT_DISPLAY_CHANGED = 6,
    DAK_INPUT_GAMEPAD_BUTTON = 7,
    DAK_INPUT_GAMEPAD_AXIS = 8,
    DAK_INPUT_DEVICE_ADDED = 9,
    DAK_INPUT_DEVICE_REMOVED = 10
} dak_input_event_type;

typedef struct {
    uint64_t sequence;
    uint64_t timestamp_ns;
    uint32_t device_id;
    uint16_t type;
    uint16_t code;
    int32_t x;
    int32_t y;
    int32_t value;
    uint32_t modifiers;
} dak_input_event;

typedef struct {
    dak_input_event *events;
    uint32_t capacity;
    uint32_t head;
    uint32_t tail;
    uint32_t count;
    uint64_t next_sequence;
    uint32_t initialized;
} dak_input_queue;

typedef enum {
    DAK_INPUT_OK = 0,
    DAK_INPUT_INVALID_ARGUMENT = 1,
    DAK_INPUT_INVALID_CAPACITY = 2,
    DAK_INPUT_INVALID_EVENT = 3,
    DAK_INPUT_QUEUE_FULL = 4,
    DAK_INPUT_QUEUE_EMPTY = 5,
    DAK_INPUT_SEQUENCE_EXHAUSTED = 6
} dak_input_status;

/* Caller owns storage and serializes access. No allocation or blocking occurs. */
dak_input_status dak_input_queue_init(dak_input_queue *queue,
                                      dak_input_event *storage,
                                      uint32_t capacity);
dak_input_status dak_input_queue_push(dak_input_queue *queue,
                                      const dak_input_event *event);
dak_input_status dak_input_queue_pop(dak_input_queue *queue,
                                     dak_input_event *event);
uint32_t dak_input_queue_count(const dak_input_queue *queue);
const char *dak_input_status_name(dak_input_status status);

#ifdef __cplusplus
}
#endif
#endif
