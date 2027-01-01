#ifndef DAK_INPUT_SERVICE_H
#define DAK_INPUT_SERVICE_H

#include <stddef.h>
#include <stdint.h>
#include "desktop_input.h"
#include "desktop_services.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_INPUT_SERVICE_MAX_DEVICES 32U
#define DAK_INPUT_SERVICE_QUEUE_CAPACITY 256U
#define DAK_INPUT_FEATURE_READ_EVENTS 131U
#define DAK_INPUT_CAP_DEVICE_READ DAK_DESKTOP_CAP_DEVICE_READ
#define DAK_INPUT_CAP_WINDOW_CONTROL DAK_DESKTOP_CAP_WINDOW_CONTROL

typedef enum dak_input_device_class {
    DAK_INPUT_DEVICE_KEYBOARD = 1,
    DAK_INPUT_DEVICE_POINTER = 2,
    DAK_INPUT_DEVICE_GAMEPAD = 3,
    DAK_INPUT_DEVICE_BLUETOOTH = 4
} dak_input_device_class;

typedef struct dak_input_device_info {
    uint32_t device_id;
    uint32_t generation;
    uint16_t vendor_id;
    uint16_t product_id;
    uint8_t device_class;
    uint8_t bus;
    uint8_t wireless;
    uint8_t reserved;
} dak_input_device_info;

typedef struct dak_input_service_device {
    dak_input_device_info info;
    uint64_t driver_owner;
    uint8_t active;
    uint8_t reserved[7];
} dak_input_service_device;

typedef struct dak_input_service {
    dak_input_queue queue;
    dak_input_event event_storage[DAK_INPUT_SERVICE_QUEUE_CAPACITY];
    dak_input_service_device devices[DAK_INPUT_SERVICE_MAX_DEVICES];
    uint64_t focused_task_id;
    uint64_t focused_generation;
    uint32_t initialized;
} dak_input_service;

typedef enum dak_input_service_status {
    DAK_INPUT_SERVICE_OK = 0,
    DAK_INPUT_SERVICE_INVALID_ARGUMENT = 1,
    DAK_INPUT_SERVICE_CAPACITY = 2,
    DAK_INPUT_SERVICE_NOT_FOUND = 3,
    DAK_INPUT_SERVICE_DUPLICATE = 4,
    DAK_INPUT_SERVICE_ACCESS_DENIED = 5,
    DAK_INPUT_SERVICE_NO_FOCUS = 6,
    DAK_INPUT_SERVICE_QUEUE_FULL = 7,
    DAK_INPUT_SERVICE_QUEUE_EMPTY = 8,
    DAK_INPUT_SERVICE_BAD_DEVICE = 9
} dak_input_service_status;

/*
 * One focused desktop client receives input. Raw events are not broadcast.
 * Driver-side callers serialize device lifecycle and queue publication.
 */
dak_input_service_status dak_input_service_init(dak_input_service *service);
dak_input_service_status dak_input_service_set_focus(
    dak_input_service *service, const DakDesktopPrincipal *principal);
dak_input_service_status dak_input_service_clear_focus(
    dak_input_service *service, const DakDesktopPrincipal *principal);
dak_input_service_status dak_input_service_register_device(
    dak_input_service *service, const dak_input_device_info *info,
    uint64_t driver_owner);
dak_input_service_status dak_input_service_remove_device(
    dak_input_service *service, uint32_t device_id, uint32_t generation,
    uint64_t driver_owner);
dak_input_service_status dak_input_service_publish(
    dak_input_service *service, const dak_input_event *event);
dak_input_service_status dak_input_service_read(
    dak_input_service *service, const DakDesktopPrincipal *principal,
    dak_input_event *event_out);
DakDesktopStatus dak_input_service_register_provider(
    dak_input_service *service, DakDesktopRegistry *registry);
int dak_input_service_provider_dispatch(
    void *context, uint16_t feature_id,
    const DakDesktopPrincipal *principal,
    const void *input, size_t input_size,
    void *output, size_t output_capacity, size_t *output_size);
const char *dak_input_service_status_name(dak_input_service_status status);

#ifdef __cplusplus
}
#endif
#endif
