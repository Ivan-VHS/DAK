#ifndef OPLAGE_DEVICE_INVENTORY_H
#define OPLAGE_DEVICE_INVENTORY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPLAGE_DEVICE_NAME_CAP 256u
#define OPLAGE_DEVICE_MANUFACTURER_CAP 256u
#define OPLAGE_DEVICE_INSTANCE_ID_CAP 512u
#define OPLAGE_DEVICE_HARDWARE_ID_CAP 512u
#define OPLAGE_DEVICE_STATUS_CAP 64u
#define OPLAGE_DEVICE_INVENTORY_MAX 4096u

typedef enum oplage_device_result {
    OPLAGE_DEVICE_OK = 0,
    OPLAGE_DEVICE_BUFFER_TOO_SMALL = 1,
    OPLAGE_DEVICE_INVALID_ARGUMENT = 2,
    OPLAGE_DEVICE_PLATFORM_UNAVAILABLE = 3,
    OPLAGE_DEVICE_SYSTEM_ERROR = 4
} oplage_device_result;

typedef struct oplage_device_record {
    char name[OPLAGE_DEVICE_NAME_CAP];
    char manufacturer[OPLAGE_DEVICE_MANUFACTURER_CAP];
    char instance_id[OPLAGE_DEVICE_INSTANCE_ID_CAP];
    char hardware_id[OPLAGE_DEVICE_HARDWARE_ID_CAP];
    char status[OPLAGE_DEVICE_STATUS_CAP];
    unsigned long problem_code;
} oplage_device_record;

/*
 * Enumerates present Plug and Play devices.
 *
 * A NULL records pointer with capacity 0 is a bounded sizing pass.
 * On BUFFER_TOO_SMALL, *count reports the required number of records.
 * No device state is changed and no driver package is loaded.
 */
oplage_device_result oplage_device_inventory_read(
    oplage_device_record *records,
    size_t capacity,
    size_t *count,
    char *error_text,
    size_t error_capacity);

const char *oplage_device_result_name(oplage_device_result result);

#ifdef __cplusplus
}
#endif

#endif
