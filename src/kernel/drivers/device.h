#ifndef DAK_KERNEL_DEVICE_H
#define DAK_KERNEL_DEVICE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DRIVER_ABI_VERSION 1u
#define DAK_DRIVER_MAX_COUNT 64u
#define DAK_DEVICE_MAX_RESOURCES 8u
#define DAK_DRIVER_NAME_MAX 48u
#define DAK_ID_ANY_U16 UINT16_MAX
#define DAK_ID_ANY_U8 UINT8_MAX

typedef enum dak_bus_type {
    DAK_BUS_NONE = 0,
    DAK_BUS_PCI = 1,
    DAK_BUS_USB = 2,
    DAK_BUS_PLATFORM = 3,
    DAK_BUS_VIRTIO = 4,
    DAK_BUS_I2C = 5,
    DAK_BUS_SPI = 6
} dak_bus_type;

typedef enum dak_resource_type {
    DAK_RESOURCE_NONE = 0,
    DAK_RESOURCE_MMIO = 1,
    DAK_RESOURCE_IOPORT = 2,
    DAK_RESOURCE_IRQ = 3,
    DAK_RESOURCE_DMA = 4
} dak_resource_type;

typedef enum dak_device_state {
    DAK_DEVICE_DISCOVERED = 0,
    DAK_DEVICE_BOUND = 1,
    DAK_DEVICE_FAILED = 2,
    DAK_DEVICE_REMOVED = 3
} dak_device_state;

typedef enum dak_driver_status {
    DAK_DRIVER_OK = 0,
    DAK_DRIVER_INVALID_ARGUMENT = -1,
    DAK_DRIVER_CAPACITY = -2,
    DAK_DRIVER_DUPLICATE = -3,
    DAK_DRIVER_NOT_FOUND = -4,
    DAK_DRIVER_NO_MATCH = -5,
    DAK_DRIVER_AMBIGUOUS = -6,
    DAK_DRIVER_PROBE_FAILED = -7,
    DAK_DRIVER_ALREADY_BOUND = -8,
    DAK_DRIVER_INVALID_RESOURCE = -9,
    DAK_DRIVER_ABI_MISMATCH = -10
} dak_driver_status;

enum {
    DAK_DEVICE_CAP_MMIO = UINT64_C(1) << 0,
    DAK_DEVICE_CAP_DMA = UINT64_C(1) << 1,
    DAK_DEVICE_CAP_IRQ = UINT64_C(1) << 2,
    DAK_DEVICE_CAP_BUS_MASTER = UINT64_C(1) << 3,
    DAK_DEVICE_CAP_HOTPLUG = UINT64_C(1) << 4
};

typedef struct dak_device_id {
    uint16_t bus;
    uint16_t vendor;
    uint16_t device;
    uint16_t subvendor;
    uint16_t subdevice;
    uint8_t class_code;
    uint8_t subclass;
    uint8_t programming_interface;
} dak_device_id;

typedef struct dak_device_resource {
    uint64_t start;
    uint64_t length;
    uint32_t type;
    uint32_t flags;
} dak_device_resource;

typedef struct dak_device {
    uint32_t struct_size;
    uint32_t state;
    uint64_t instance_id;
    uint64_t capabilities;
    dak_device_id id;
    uint32_t resource_count;
    uint32_t reserved;
    dak_device_resource resources[DAK_DEVICE_MAX_RESOURCES];
    void *driver_data;
    const void *bound_driver;
} dak_device;

typedef struct dak_driver_match {
    dak_device_id id;
} dak_driver_match;

struct dak_driver;
typedef dak_driver_status (*dak_driver_probe_fn)(
    dak_device *device, const struct dak_driver *driver);
typedef void (*dak_driver_remove_fn)(
    dak_device *device, const struct dak_driver *driver);

typedef struct dak_driver {
    uint32_t abi_version;
    uint32_t struct_size;
    char name[DAK_DRIVER_NAME_MAX];
    const dak_driver_match *matches;
    size_t match_count;
    uint64_t required_capabilities;
    dak_driver_probe_fn probe;
    dak_driver_remove_fn remove;
} dak_driver;

typedef struct dak_driver_registry {
    const dak_driver *drivers[DAK_DRIVER_MAX_COUNT];
    size_t count;
} dak_driver_registry;

/* Bootstrap registry is single-writer until the kernel lock layer is online. */
void dak_driver_registry_init(dak_driver_registry *registry);
dak_driver_status dak_driver_register(
    dak_driver_registry *registry, const dak_driver *driver);
dak_driver_status dak_driver_unregister(
    dak_driver_registry *registry, const dak_driver *driver);
dak_driver_status dak_device_validate(const dak_device *device);
dak_driver_status dak_driver_bind(
    dak_driver_registry *registry, dak_device *device);
void dak_device_unbind(dak_device *device);

#ifdef __cplusplus
}
#endif

#endif
