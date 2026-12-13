#include "driver_registry.h"
#include <string.h>
static int text_valid(const char *text, size_t capacity) {
    return text != NULL && capacity > 0u && memchr(text, '\0', capacity) != NULL && text[0] != '\0';
}
static int device_matches(const dak_driver_descriptor *driver,
                          const dak_device_descriptor *device) {
    if (driver->bus != device->bus) return 0;
    if (driver->vendor_id != 0u && driver->vendor_id != device->vendor_id) return 0;
    if (driver->device_id != 0u && driver->device_id != device->device_id) return 0;
    if (driver->class_code != UINT16_MAX && driver->class_code != device->class_code) return 0;
    if (driver->subclass != 0xffu && driver->subclass != device->subclass) return 0;
    return (device->capabilities & driver->required_capabilities) ==
           driver->required_capabilities;
}
dak_driver_status dak_driver_registry_init(
    dak_driver_registry *registry, dak_device_record *devices, size_t device_capacity,
    dak_driver_descriptor *drivers, size_t driver_capacity) {
    if (registry == NULL || devices == NULL || drivers == NULL ||
        device_capacity == 0u || device_capacity > DAK_DRIVER_MAX_DEVICES ||
        driver_capacity == 0u || driver_capacity > DAK_DRIVER_MAX_DRIVERS)
        return DAK_DRIVER_INVALID_ARGUMENT;
    memset(devices, 0, device_capacity * sizeof(*devices));
    memset(drivers, 0, driver_capacity * sizeof(*drivers));
    registry->devices = devices;
    registry->drivers = drivers;
    registry->device_capacity = device_capacity;
    registry->device_count = 0u;
    registry->driver_capacity = driver_capacity;
    registry->driver_count = 0u;
    return DAK_DRIVER_OK;
}
dak_driver_status dak_driver_register(
    dak_driver_registry *registry, const dak_driver_descriptor *driver) {
    size_t index;
    if (registry == NULL || driver == NULL || registry->drivers == NULL ||
        driver->id == 0u || driver->bus < DAK_DRIVER_BUS_PCI ||
        driver->bus > DAK_DRIVER_BUS_PLATFORM ||
        !text_valid(driver->name, sizeof(driver->name)) ||
        driver->ops.probe == NULL || driver->ops.start == NULL ||
        driver->ops.stop == NULL) return DAK_DRIVER_INVALID_ARGUMENT;
    for (index = 0u; index < registry->driver_count; ++index)
        if (registry->drivers[index].id == driver->id) return DAK_DRIVER_DUPLICATE;
    if (registry->driver_count == registry->driver_capacity) return DAK_DRIVER_LIMIT;
    registry->drivers[registry->driver_count++] = *driver;
    return DAK_DRIVER_OK;
}
dak_driver_status dak_driver_publish_device(
    dak_driver_registry *registry, const dak_device_descriptor *device) {
    size_t index;
    if (registry == NULL || device == NULL || registry->devices == NULL ||
        device->id == 0u || device->generation == 0u ||
        device->bus < DAK_DRIVER_BUS_PCI || device->bus > DAK_DRIVER_BUS_PLATFORM)
        return DAK_DRIVER_INVALID_ARGUMENT;
    for (index = 0u; index < registry->device_count; ++index)
        if (registry->devices[index].descriptor.id == device->id)
            return DAK_DRIVER_DUPLICATE;
    if (registry->device_count == registry->device_capacity) return DAK_DRIVER_LIMIT;
    registry->devices[registry->device_count].descriptor = *device;
    registry->devices[registry->device_count].state = DAK_DEVICE_DISCOVERED;
    registry->devices[registry->device_count].driver_index = UINT32_MAX;
    registry->devices[registry->device_count].bound = 0u;
    ++registry->device_count;
    return DAK_DRIVER_OK;
}
dak_device_record *dak_driver_find_device(
    dak_driver_registry *registry, uint64_t device_id) {
    size_t index;
    if (registry == NULL || registry->devices == NULL || device_id == 0u) return NULL;
    for (index = 0u; index < registry->device_count; ++index)
        if (registry->devices[index].descriptor.id == device_id)
            return &registry->devices[index];
    return NULL;
}
dak_driver_status dak_driver_bind(dak_driver_registry *registry, uint64_t device_id) {
    dak_device_record *record = dak_driver_find_device(registry, device_id);
    size_t index;
    if (record == NULL) return DAK_DRIVER_NOT_FOUND;
    if (record->state != DAK_DEVICE_DISCOVERED && record->state != DAK_DEVICE_FAILED)
        return DAK_DRIVER_INVALID_ARGUMENT;
    for (index = 0u; index < registry->driver_count; ++index) {
        dak_driver_descriptor *driver = &registry->drivers[index];
        int probe_result;
        if (!device_matches(driver, &record->descriptor)) continue;
        record->state = DAK_DEVICE_PROBING;
        probe_result = driver->ops.probe(driver->ops.context, &record->descriptor);
        if (probe_result <= 0) {
            record->state = DAK_DEVICE_DISCOVERED;
            continue;
        }
        if (driver->ops.start(driver->ops.context, &record->descriptor) != 0) {
            record->state = DAK_DEVICE_FAILED;
            record->driver_index = UINT32_MAX;
            return DAK_DRIVER_START_FAILED;
        }
        record->driver_index = (uint32_t)index;
        record->bound = 1u;
        record->state = DAK_DEVICE_BOUND;
        return DAK_DRIVER_OK;
    }
    record->state = DAK_DEVICE_DISCOVERED;
    return DAK_DRIVER_NO_MATCH;
}
dak_driver_status dak_driver_unbind(
    dak_driver_registry *registry, uint64_t device_id, uint32_t generation) {
    dak_device_record *record = dak_driver_find_device(registry, device_id);
    dak_driver_descriptor *driver;
    if (record == NULL) return DAK_DRIVER_NOT_FOUND;
    if (record->descriptor.generation != generation) return DAK_DRIVER_STALE_GENERATION;
    if (record->bound == 0u || record->driver_index >= registry->driver_count)
        return DAK_DRIVER_INVALID_ARGUMENT;
    driver = &registry->drivers[record->driver_index];
    record->state = DAK_DEVICE_REMOVING;
    if (driver->ops.stop(driver->ops.context, &record->descriptor) != 0) {
        record->state = DAK_DEVICE_BOUND;
        return DAK_DRIVER_STOP_FAILED;
    }
    record->bound = 0u;
    record->driver_index = UINT32_MAX;
    record->state = DAK_DEVICE_DISCOVERED;
    return DAK_DRIVER_OK;
}
const char *dak_driver_status_name(dak_driver_status status) {
    switch (status) {
        case DAK_DRIVER_OK: return "ok";
        case DAK_DRIVER_INVALID_ARGUMENT: return "invalid argument";
        case DAK_DRIVER_LIMIT: return "limit";
        case DAK_DRIVER_DUPLICATE: return "duplicate";
        case DAK_DRIVER_NOT_FOUND: return "not found";
        case DAK_DRIVER_STALE_GENERATION: return "stale generation";
        case DAK_DRIVER_NO_MATCH: return "no matching driver";
        case DAK_DRIVER_PROBE_FAILED: return "probe failed";
        case DAK_DRIVER_START_FAILED: return "start failed";
        case DAK_DRIVER_STOP_FAILED: return "stop failed";
        default: return "unknown driver status";
    }
}
