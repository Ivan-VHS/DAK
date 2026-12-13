#include "device.h"

static int id_field_matches_u16(uint16_t wanted, uint16_t actual) {
    return wanted == DAK_ID_ANY_U16 || wanted == actual;
}

static int id_field_matches_u8(uint8_t wanted, uint8_t actual) {
    return wanted == DAK_ID_ANY_U8 || wanted == actual;
}

static int match_id(const dak_device_id *wanted, const dak_device_id *actual) {
    return id_field_matches_u16(wanted->bus, actual->bus) &&
        id_field_matches_u16(wanted->vendor, actual->vendor) &&
        id_field_matches_u16(wanted->device, actual->device) &&
        id_field_matches_u16(wanted->subvendor, actual->subvendor) &&
        id_field_matches_u16(wanted->subdevice, actual->subdevice) &&
        id_field_matches_u8(wanted->class_code, actual->class_code) &&
        id_field_matches_u8(wanted->subclass, actual->subclass) &&
        id_field_matches_u8(wanted->programming_interface,
                            actual->programming_interface);
}

static unsigned match_specificity(const dak_device_id *id) {
    unsigned score = 0u;
    score += id->bus != DAK_ID_ANY_U16 ? 8u : 0u;
    score += id->vendor != DAK_ID_ANY_U16 ? 16u : 0u;
    score += id->device != DAK_ID_ANY_U16 ? 16u : 0u;
    score += id->subvendor != DAK_ID_ANY_U16 ? 4u : 0u;
    score += id->subdevice != DAK_ID_ANY_U16 ? 4u : 0u;
    score += id->class_code != DAK_ID_ANY_U8 ? 8u : 0u;
    score += id->subclass != DAK_ID_ANY_U8 ? 4u : 0u;
    score += id->programming_interface != DAK_ID_ANY_U8 ? 2u : 0u;
    return score;
}

static int driver_names_equal(const char *left, const char *right) {
    size_t index;
    if (left == NULL || right == NULL) return 0;
    for (index = 0u; index < DAK_DRIVER_NAME_MAX; ++index) {
        if (left[index] != right[index]) return 0;
        if (left[index] == '\0') return 1;
    }
    return 1;
}

static int driver_name_valid(const dak_driver *driver) {
    size_t i;
    if (driver == NULL) return 0;
    for (i = 0u; i < DAK_DRIVER_NAME_MAX; ++i) {
        if (driver->name[i] == '\0') return i != 0u;
    }
    return 0;
}

static int resource_valid(const dak_device_resource *resource) {
    if (resource->type == DAK_RESOURCE_NONE ||
        resource->type > DAK_RESOURCE_DMA || resource->length == 0u) {
        return 0;
    }
    if (resource->start > UINT64_MAX - resource->length) return 0;
    if (resource->type == DAK_RESOURCE_IRQ &&
        (resource->start > UINT32_MAX || resource->length != 1u)) {
        return 0;
    }
    return 1;
}

void dak_driver_registry_init(dak_driver_registry *registry) {
    if (registry == NULL) return;
    registry->count = 0u;
    for (size_t index = 0u; index < DAK_DRIVER_MAX_COUNT; ++index) {
        registry->drivers[index] = NULL;
    }
}

dak_driver_status dak_device_validate(const dak_device *device) {
    uint32_t i;
    if (device == NULL || device->struct_size < sizeof(*device) ||
        device->instance_id == 0u ||
        device->id.bus == DAK_BUS_NONE ||
        device->id.bus > DAK_BUS_SPI ||
        device->resource_count > DAK_DEVICE_MAX_RESOURCES ||
        device->reserved != 0u) {
        return DAK_DRIVER_INVALID_ARGUMENT;
    }
    for (i = 0u; i < device->resource_count; ++i) {
        if (!resource_valid(&device->resources[i])) {
            return DAK_DRIVER_INVALID_RESOURCE;
        }
    }
    return DAK_DRIVER_OK;
}

dak_driver_status dak_driver_register(
    dak_driver_registry *registry, const dak_driver *driver) {
    size_t i;
    if (registry == NULL || !driver_name_valid(driver) ||
        driver->abi_version != DAK_DRIVER_ABI_VERSION ||
        driver->struct_size < sizeof(*driver) ||
        driver->matches == NULL || driver->match_count == 0u ||
        driver->probe == NULL) {
        return driver != NULL && driver->abi_version != DAK_DRIVER_ABI_VERSION
            ? DAK_DRIVER_ABI_MISMATCH : DAK_DRIVER_INVALID_ARGUMENT;
    }
    if (registry->count > DAK_DRIVER_MAX_COUNT) return DAK_DRIVER_CAPACITY;
    for (i = 0u; i < registry->count; ++i) {
        if (registry->drivers[i] == driver ||
            driver_names_equal(registry->drivers[i]->name, driver->name)) {
            return DAK_DRIVER_DUPLICATE;
        }
    }
    if (registry->count == DAK_DRIVER_MAX_COUNT) return DAK_DRIVER_CAPACITY;
    registry->drivers[registry->count++] = driver;
    return DAK_DRIVER_OK;
}

dak_driver_status dak_driver_unregister(
    dak_driver_registry *registry, const dak_driver *driver) {
    size_t i;
    if (registry == NULL || driver == NULL) return DAK_DRIVER_INVALID_ARGUMENT;
    for (i = 0u; i < registry->count; ++i) {
        if (registry->drivers[i] == driver) {
            size_t j;
            for (j = i + 1u; j < registry->count; ++j) {
                registry->drivers[j - 1u] = registry->drivers[j];
            }
            registry->drivers[--registry->count] = NULL;
            return DAK_DRIVER_OK;
        }
    }
    return DAK_DRIVER_NOT_FOUND;
}

dak_driver_status dak_driver_bind(
    dak_driver_registry *registry, dak_device *device) {
    const dak_driver *best = NULL;
    unsigned best_score = 0u;
    int ambiguous = 0;
    size_t i;

    if (registry == NULL) return DAK_DRIVER_INVALID_ARGUMENT;
    {
        dak_driver_status valid = dak_device_validate(device);
        if (valid != DAK_DRIVER_OK) return valid;
    }
    if (device->state == DAK_DEVICE_BOUND || device->bound_driver != NULL) {
        return DAK_DRIVER_ALREADY_BOUND;
    }
    if (device->state != DAK_DEVICE_DISCOVERED) {
        return DAK_DRIVER_INVALID_ARGUMENT;
    }

    for (i = 0u; i < registry->count; ++i) {
        const dak_driver *candidate = registry->drivers[i];
        size_t j;
        if ((candidate->required_capabilities & device->capabilities) !=
            candidate->required_capabilities) continue;
        for (j = 0u; j < candidate->match_count; ++j) {
            const dak_device_id *id = &candidate->matches[j].id;
            unsigned score;
            if (!match_id(id, &device->id)) continue;
            score = match_specificity(id);
            if (best == NULL || score > best_score) {
                best = candidate;
                best_score = score;
                ambiguous = 0;
            } else if (score == best_score && best != candidate) {
                ambiguous = 1;
            }
        }
    }
    if (best == NULL) return DAK_DRIVER_NO_MATCH;
    if (ambiguous) return DAK_DRIVER_AMBIGUOUS;

    if (best->probe(device, best) != DAK_DRIVER_OK) {
        device->state = DAK_DEVICE_FAILED;
        device->bound_driver = NULL;
        device->driver_data = NULL;
        return DAK_DRIVER_PROBE_FAILED;
    }
    device->bound_driver = best;
    device->state = DAK_DEVICE_BOUND;
    return DAK_DRIVER_OK;
}

void dak_device_unbind(dak_device *device) {
    const dak_driver *driver;
    if (device == NULL || device->state != DAK_DEVICE_BOUND ||
        device->bound_driver == NULL) return;
    driver = (const dak_driver *)device->bound_driver;
    if (driver->remove != NULL) driver->remove(device, driver);
    device->driver_data = NULL;
    device->bound_driver = NULL;
    device->state = DAK_DEVICE_REMOVED;
}
