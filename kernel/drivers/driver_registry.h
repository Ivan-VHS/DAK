#ifndef DAK_DRIVER_REGISTRY_H
#define DAK_DRIVER_REGISTRY_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_DRIVER_MAX_DEVICES 64u
#define DAK_DRIVER_MAX_DRIVERS 32u
#define DAK_DRIVER_NAME_BYTES 48u
typedef enum dak_driver_bus {
    DAK_DRIVER_BUS_PCI = 1, DAK_DRIVER_BUS_USB,
    DAK_DRIVER_BUS_VIRTIO, DAK_DRIVER_BUS_PLATFORM
} dak_driver_bus;
typedef enum dak_device_state {
    DAK_DEVICE_EMPTY = 0, DAK_DEVICE_DISCOVERED,
    DAK_DEVICE_PROBING, DAK_DEVICE_BOUND,
    DAK_DEVICE_FAILED, DAK_DEVICE_REMOVING
} dak_device_state;
typedef enum dak_driver_status {
    DAK_DRIVER_OK = 0, DAK_DRIVER_INVALID_ARGUMENT,
    DAK_DRIVER_LIMIT, DAK_DRIVER_DUPLICATE,
    DAK_DRIVER_NOT_FOUND, DAK_DRIVER_STALE_GENERATION,
    DAK_DRIVER_NO_MATCH, DAK_DRIVER_PROBE_FAILED,
    DAK_DRIVER_START_FAILED, DAK_DRIVER_STOP_FAILED
} dak_driver_status;
typedef struct dak_device_descriptor {
    uint64_t id;
    uint32_t generation;
    uint32_t bus;
    uint16_t vendor_id;
    uint16_t device_id;
    uint16_t class_code;
    uint8_t subclass;
    uint8_t function;
    uint64_t capabilities;
} dak_device_descriptor;
typedef struct dak_driver_ops {
    void *context;
    int (*probe)(void *context, const dak_device_descriptor *device);
    int (*start)(void *context, const dak_device_descriptor *device);
    int (*stop)(void *context, const dak_device_descriptor *device);
} dak_driver_ops;
typedef struct dak_driver_descriptor {
    uint32_t id;
    uint32_t bus;
    uint16_t vendor_id; /* zero matches any vendor */
    uint16_t device_id; /* zero matches any device */
    uint16_t class_code; /* UINT16_MAX disables class matching */
    uint8_t subclass; /* 0xff disables subclass matching */
    uint8_t reserved;
    uint64_t required_capabilities;
    char name[DAK_DRIVER_NAME_BYTES];
    dak_driver_ops ops;
} dak_driver_descriptor;
typedef struct dak_device_record {
    dak_device_descriptor descriptor;
    dak_device_state state;
    uint32_t driver_index;
    uint8_t bound;
    uint8_t reserved[3];
} dak_device_record;
typedef struct dak_driver_registry {
    dak_device_record *devices;
    dak_driver_descriptor *drivers;
    size_t device_capacity, device_count;
    size_t driver_capacity, driver_count;
} dak_driver_registry;
/* Only statically linked, trusted kernel drivers may be registered.
 * This registry does not enumerate PCI/USB or perform MMIO itself. */
dak_driver_status dak_driver_registry_init(
    dak_driver_registry *registry,
    dak_device_record *devices, size_t device_capacity,
    dak_driver_descriptor *drivers, size_t driver_capacity);
dak_driver_status dak_driver_register(
    dak_driver_registry *registry, const dak_driver_descriptor *driver);
dak_driver_status dak_driver_publish_device(
    dak_driver_registry *registry, const dak_device_descriptor *device);
dak_driver_status dak_driver_bind(dak_driver_registry *registry, uint64_t device_id);
dak_driver_status dak_driver_unbind(
    dak_driver_registry *registry, uint64_t device_id, uint32_t generation);
dak_device_record *dak_driver_find_device(
    dak_driver_registry *registry, uint64_t device_id);
const char *dak_driver_status_name(dak_driver_status status);
#ifdef __cplusplus
}
#endif
#endif
