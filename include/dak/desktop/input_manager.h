#ifndef DAK_DESKTOP_INPUT_MANAGER_H
#define DAK_DESKTOP_INPUT_MANAGER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "desktop_input.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_INPUT_MANAGER_ABI 1u
#define DAK_INPUT_MANAGER_MAX_DEVICES 64u
#define DAK_INPUT_MANAGER_SYSTEM_PROCESS 1u

typedef enum dak_input_device_kind {
    DAK_INPUT_DEVICE_KEYBOARD = 1,
    DAK_INPUT_DEVICE_POINTER = 2,
    DAK_INPUT_DEVICE_TOUCHSCREEN = 3,
    DAK_INPUT_DEVICE_GAMEPAD = 4
} dak_input_device_kind;

typedef enum dak_input_manager_status {
    DAK_INPUT_MANAGER_OK = 0,
    DAK_INPUT_MANAGER_INVALID_ARGUMENT = 1,
    DAK_INPUT_MANAGER_PERMISSION_DENIED = 2,
    DAK_INPUT_MANAGER_DEVICE_NOT_FOUND = 3,
    DAK_INPUT_MANAGER_DEVICE_EXISTS = 4,
    DAK_INPUT_MANAGER_CAPACITY = 5,
    DAK_INPUT_MANAGER_QUEUE_FULL = 6,
    DAK_INPUT_MANAGER_QUEUE_EMPTY = 7,
    DAK_INPUT_MANAGER_INVALID_EVENT = 8,
    DAK_INPUT_MANAGER_STALE_DEVICE = 9,
    DAK_INPUT_MANAGER_OVERFLOW = 10
} dak_input_manager_status;

typedef struct dak_input_device_record {
    uint32_t device_id;
    uint32_t owner_service_process;
    uint32_t generation;
    dak_input_device_kind kind;
    bool attached;
} dak_input_device_record;

typedef struct dak_input_manager {
    dak_input_queue queue;
    dak_input_event queue_storage[DAK_DESKTOP_INPUT_QUEUE_MAX];
    dak_input_device_record devices[DAK_INPUT_MANAGER_MAX_DEVICES];
    uint32_t focused_process;
    uint32_t generation;
    uint32_t device_count;
    bool initialized;
} dak_input_manager;

/* System identity 1 owns registration and focus changes. */
dak_input_manager_status dak_input_manager_init(dak_input_manager *manager);
dak_input_manager_status dak_input_manager_register_device(
    dak_input_manager *manager,
    uint32_t registrar_process,
    uint32_t device_id,
    uint32_t owner_service_process,
    dak_input_device_kind kind
);
dak_input_manager_status dak_input_manager_unregister_device(
    dak_input_manager *manager,
    uint32_t caller_process,
    uint32_t device_id
);
dak_input_manager_status dak_input_manager_set_focus(
    dak_input_manager *manager,
    uint32_t compositor_process,
    uint32_t focused_process
);
dak_input_manager_status dak_input_manager_publish(
    dak_input_manager *manager,
    uint32_t owner_service_process,
    const dak_input_event *event
);
/* Only the focused process can consume input events. */
dak_input_manager_status dak_input_manager_read(
    dak_input_manager *manager,
    uint32_t caller_process,
    dak_input_event *event
);
const char *dak_input_manager_status_name(dak_input_manager_status status);

#ifdef __cplusplus
}
#endif

#endif
