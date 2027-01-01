#ifndef DAK_TOUCHSCREEN_MANAGER_H
#define DAK_TOUCHSCREEN_MANAGER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_TOUCH_ABI 1u
#define DAK_TOUCH_MAX_CONTACTS 10u
#define DAK_TOUCH_GESTURE_QUEUE 16u
#define DAK_TOUCH_SYSTEM_PROCESS 1u
#define DAK_TOUCH_MAX_DIMENSION 16384u

typedef enum dak_touch_phase {
    DAK_TOUCH_DOWN = 1,
    DAK_TOUCH_MOVE = 2,
    DAK_TOUCH_UP = 3,
    DAK_TOUCH_CANCEL = 4
} dak_touch_phase;

typedef enum dak_touch_gesture_type {
    DAK_GESTURE_TAP = 1,
    DAK_GESTURE_SWIPE_LEFT = 2,
    DAK_GESTURE_SWIPE_RIGHT = 3,
    DAK_GESTURE_SWIPE_UP = 4,
    DAK_GESTURE_SWIPE_DOWN = 5,
    DAK_GESTURE_PINCH_IN = 6,
    DAK_GESTURE_PINCH_OUT = 7,
    DAK_GESTURE_CANCELLED = 8
} dak_touch_gesture_type;

typedef enum dak_touch_status {
    DAK_TOUCH_OK = 0,
    DAK_TOUCH_INVALID_ARGUMENT = 1,
    DAK_TOUCH_PERMISSION_DENIED = 2,
    DAK_TOUCH_OUT_OF_BOUNDS = 3,
    DAK_TOUCH_CONTACT_NOT_FOUND = 4,
    DAK_TOUCH_CONTACT_EXISTS = 5,
    DAK_TOUCH_CAPACITY = 6,
    DAK_TOUCH_QUEUE_FULL = 7,
    DAK_TOUCH_QUEUE_EMPTY = 8,
    DAK_TOUCH_TIME_NOT_MONOTONIC = 9,
    DAK_TOUCH_OVERFLOW = 10
} dak_touch_status;

typedef struct dak_touch_event_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t contact_id;
    uint32_t phase;
    uint32_t x;
    uint32_t y;
    uint64_t timestamp_ns;
} dak_touch_event_v1;

typedef struct dak_touch_gesture_v1 {
    uint32_t type;
    uint32_t primary_contact_id;
    uint32_t secondary_contact_id;
    uint32_t x;
    uint32_t y;
    int32_t delta_x;
    int32_t delta_y;
    uint64_t timestamp_ns;
} dak_touch_gesture_v1;

typedef struct dak_touch_contact {
    uint32_t contact_id;
    uint32_t start_x;
    uint32_t start_y;
    uint32_t x;
    uint32_t y;
    uint64_t start_ns;
    uint64_t last_ns;
    bool moved;
    bool active;
} dak_touch_contact;

typedef struct dak_touchscreen_manager {
    dak_touch_contact contacts[DAK_TOUCH_MAX_CONTACTS];
    dak_touch_gesture_v1 gestures[DAK_TOUCH_GESTURE_QUEUE];
    uint32_t surface_width;
    uint32_t surface_height;
    uint32_t input_service_process;
    uint32_t focused_process;
    uint32_t queue_head;
    uint32_t queue_count;
    uint64_t pinch_start_distance_squared;
    uint64_t dropped_gestures;
    bool pinch_active;
    bool pinch_emitted;
    bool initialized;
} dak_touchscreen_manager;

dak_touch_status dak_touchscreen_init(
    dak_touchscreen_manager *manager,
    uint32_t input_service_process,
    uint32_t surface_width,
    uint32_t surface_height
);

dak_touch_status dak_touchscreen_set_focus(
    dak_touchscreen_manager *manager,
    uint32_t compositor_process,
    uint32_t focused_process
);

dak_touch_status dak_touchscreen_feed(
    dak_touchscreen_manager *manager,
    uint32_t input_service_process,
    const dak_touch_event_v1 *event
);

dak_touch_status dak_touchscreen_read_gesture(
    dak_touchscreen_manager *manager,
    uint32_t focused_process,
    dak_touch_gesture_v1 *out_gesture
);

dak_touch_status dak_touchscreen_cancel_all(
    dak_touchscreen_manager *manager,
    uint32_t input_service_process,
    uint64_t timestamp_ns
);

const char *dak_touch_status_name(dak_touch_status status);

#ifdef __cplusplus
}
#endif

#endif
