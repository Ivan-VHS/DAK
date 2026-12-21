#include "desktop_input.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_input_event event_make(uint16_t type, uint16_t code, int32_t value)
{
    dak_input_event event;
    memset(&event, 0, sizeof(event));
    event.timestamp_ns = 100U;
    event.device_id = 1U;
    event.type = type;
    event.code = code;
    event.value = value;
    return event;
}

static void test_fifo_and_sequence(void)
{
    dak_input_queue queue;
    dak_input_event storage[2];
    dak_input_event input = event_make(DAK_INPUT_KEY, 30U, 1);
    dak_input_event output;

    assert(dak_input_queue_init(&queue, storage, 2U) == DAK_INPUT_OK);
    assert(dak_input_queue_push(&queue, &input) == DAK_INPUT_OK);
    input = event_make(DAK_INPUT_POINTER_MOTION, 0U, 0);
    input.x = 42;
    assert(dak_input_queue_push(&queue, &input) == DAK_INPUT_OK);
    assert(dak_input_queue_count(&queue) == 2U);
    assert(dak_input_queue_pop(&queue, &output) == DAK_INPUT_OK);
    assert(output.sequence == 1U && output.type == DAK_INPUT_KEY);
    assert(dak_input_queue_pop(&queue, &output) == DAK_INPUT_OK);
    assert(output.sequence == 2U && output.x == 42);
    assert(dak_input_queue_pop(&queue, &output) == DAK_INPUT_QUEUE_EMPTY);
}

static void test_capacity_and_wraparound(void)
{
    dak_input_queue queue;
    dak_input_event storage[2];
    dak_input_event event = event_make(DAK_INPUT_POINTER_BUTTON, 1U, 1);
    dak_input_event output;

    assert(dak_input_queue_init(&queue, storage, 2U) == DAK_INPUT_OK);
    assert(dak_input_queue_push(&queue, &event) == DAK_INPUT_OK);
    assert(dak_input_queue_push(&queue, &event) == DAK_INPUT_OK);
    assert(dak_input_queue_push(&queue, &event) == DAK_INPUT_QUEUE_FULL);
    assert(dak_input_queue_pop(&queue, &output) == DAK_INPUT_OK);
    assert(dak_input_queue_push(&queue, &event) == DAK_INPUT_OK);
    assert(dak_input_queue_pop(&queue, &output) == DAK_INPUT_OK);
    assert(dak_input_queue_pop(&queue, &output) == DAK_INPUT_OK);
    assert(output.sequence == 3U);
}

static void test_reject_invalid_inputs(void)
{
    dak_input_queue queue;
    dak_input_event storage[1];
    dak_input_event event = event_make(DAK_INPUT_KEY, 0U, 1);

    assert(dak_input_queue_init(NULL, storage, 1U) == DAK_INPUT_INVALID_ARGUMENT);
    assert(dak_input_queue_init(&queue, storage, 0U) == DAK_INPUT_INVALID_CAPACITY);
    assert(dak_input_queue_init(&queue, storage, 1U) == DAK_INPUT_OK);
    assert(dak_input_queue_push(&queue, &event) == DAK_INPUT_INVALID_EVENT);
    event = event_make(99U, 1U, 0);
    assert(dak_input_queue_push(&queue, &event) == DAK_INPUT_INVALID_EVENT);
    event = event_make(DAK_INPUT_KEY, 1U, 9);
    assert(dak_input_queue_push(&queue, &event) == DAK_INPUT_INVALID_EVENT);
    event = event_make(DAK_INPUT_DISPLAY_CHANGED, 0U, 0);
    event.device_id = 0U;
    assert(dak_input_queue_push(&queue, &event) == DAK_INPUT_INVALID_EVENT);
}

int main(void)
{
    test_fifo_and_sequence();
    test_capacity_and_wraparound();
    test_reject_invalid_inputs();
    puts("DAK desktop input queue tests passed");
    return 0;
}
