#include "dak/drivers/pci_inventory.h"

#include <string.h>

#define PCI_CONFIG_SPACE_BYTES 4096u
#define PCI_STATUS_CAPABILITIES UINT32_C(0x00100000)
#define PCI_CLASS_BRIDGE UINT8_C(0x06)
#define PCI_SUBCLASS_PCI_BRIDGE UINT8_C(0x04)
#define PCI_CAP_ID_PCIE UINT8_C(0x10)
#define PCI_EXTENDED_FIRST UINT16_C(0x100)
#define PCI_EXTENDED_LAST UINT16_C(0xFFC)

static dak_pci_status config_read(
    const dak_pci_inventory *inventory,
    uint16_t segment,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
)
{
    dak_pci_status status;
    if (inventory == NULL || inventory->read_config32 == NULL || value == NULL ||
        device >= 32u || function >= 8u || (offset & 3u) != 0u ||
        offset > PCI_CONFIG_SPACE_BYTES - 4u) {
        return DAK_PCI_INVALID_ARGUMENT;
    }
    status = inventory->read_config32(
        inventory->provider_context, segment, bus, device, function, offset, value
    );
    return status == DAK_PCI_OK ? DAK_PCI_OK : DAK_PCI_PROVIDER_ERROR;
}

static dak_pci_status read_standard_capabilities(
    const dak_pci_inventory *inventory,
    dak_pci_device_v1 *device
)
{
    uint32_t status_register;
    uint32_t pointer_register;
    uint8_t pointer;
    bool visited[64] = {false};
    bool has_pcie = false;
    dak_pci_status status;

    status = config_read(inventory, device->segment, device->bus,
                         device->device, device->function, 0x04u, &status_register);
    if (status != DAK_PCI_OK) return status;
    if ((status_register & PCI_STATUS_CAPABILITIES) == 0u) return DAK_PCI_OK;

    if (device->header_type == 0u || device->header_type == 1u) {
        status = config_read(inventory, device->segment, device->bus,
                             device->device, device->function, 0x34u, &pointer_register);
    } else if (device->header_type == 2u) {
        status = config_read(inventory, device->segment, device->bus,
                             device->device, device->function, 0x14u, &pointer_register);
    } else {
        return DAK_PCI_OK;
    }
    if (status != DAK_PCI_OK) return status;
    pointer = (uint8_t)(pointer_register & 0xffu);

    while (pointer != 0u) {
        uint32_t capability;
        uint8_t index;
        if (pointer < 0x40u || pointer > 0xfcu || (pointer & 3u) != 0u) {
            return DAK_PCI_MALFORMED_CAPABILITY;
        }
        index = (uint8_t)(pointer >> 2u);
        if (visited[index]) return DAK_PCI_MALFORMED_CAPABILITY;
        visited[index] = true;
        status = config_read(inventory, device->segment, device->bus,
                             device->device, device->function, pointer, &capability);
        if (status != DAK_PCI_OK) return status;
        if (device->capability_count >= DAK_PCI_MAX_CAPABILITIES) {
            return DAK_PCI_CAPACITY;
        }
        device->capabilities[device->capability_count].id =
            (uint8_t)(capability & 0xffu);
        device->capabilities[device->capability_count].offset = pointer;
        ++device->capability_count;
        if ((capability & 0xffu) == PCI_CAP_ID_PCIE) has_pcie = true;
        pointer = (uint8_t)((capability >> 8u) & 0xffu);
    }

    if (!has_pcie) return DAK_PCI_OK;

    {
        bool extended_visited[960] = {false};
        uint16_t extended_offset = PCI_EXTENDED_FIRST;
        uint32_t capability_count = 0u;
        while (extended_offset != 0u) {
            uint32_t capability;
            uint16_t capability_id;
            uint16_t next_offset;
            uint16_t index;
            status = config_read(inventory, device->segment, device->bus,
                                 device->device, device->function,
                                 extended_offset, &capability);
            if (status != DAK_PCI_OK) return status;
            capability_id = (uint16_t)(capability & 0xffffu);
            if (capability_id == 0u || capability_id == UINT16_MAX) break;
            if (extended_offset < PCI_EXTENDED_FIRST ||
                extended_offset > PCI_EXTENDED_LAST ||
                (extended_offset & 3u) != 0u) {
                return DAK_PCI_MALFORMED_CAPABILITY;
            }
            index = (uint16_t)((extended_offset - PCI_EXTENDED_FIRST) / 4u);
            if (index >= 960u || extended_visited[index]) {
                return DAK_PCI_MALFORMED_CAPABILITY;
            }
            extended_visited[index] = true;
            if (device->extended_capability_count >=
                DAK_PCI_MAX_EXTENDED_CAPABILITIES) return DAK_PCI_CAPACITY;
            device->extended_capabilities[device->extended_capability_count].id =
                capability_id;
            device->extended_capabilities[device->extended_capability_count].offset =
                extended_offset;
            ++device->extended_capability_count;
            ++capability_count;
            if (capability_count >= DAK_PCI_MAX_EXTENDED_CAPABILITIES) {
                return DAK_PCI_CAPACITY;
            }
            next_offset = (uint16_t)((capability >> 20u) & 0xfffu);
            if (next_offset != 0u &&
                (next_offset < PCI_EXTENDED_FIRST ||
                 next_offset > PCI_EXTENDED_LAST || (next_offset & 3u) != 0u)) {
                return DAK_PCI_MALFORMED_CAPABILITY;
            }
            if (next_offset == extended_offset) return DAK_PCI_MALFORMED_CAPABILITY;
            extended_offset = next_offset;
        }
    }
    return DAK_PCI_OK;
}

static dak_pci_status read_device(
    const dak_pci_inventory *inventory,
    uint16_t segment,
    uint8_t bus,
    uint8_t device_number,
    uint8_t function_number,
    dak_pci_device_v1 *out_device
)
{
    uint32_t id_register;
    uint32_t class_register;
    uint32_t header_register;
    uint32_t subsystem_register = 0u;
    uint32_t interrupt_register = 0u;
    dak_pci_status status;

    (void)memset(out_device, 0, sizeof(*out_device));
    status = config_read(inventory, segment, bus, device_number,
                         function_number, 0x00u, &id_register);
    if (status != DAK_PCI_OK) return status;
    out_device->vendor_id = (uint16_t)(id_register & 0xffffu);
    out_device->device_id = (uint16_t)(id_register >> 16u);
    if (out_device->vendor_id == DAK_PCI_VENDOR_ABSENT ||
        out_device->vendor_id == 0u) return DAK_PCI_INVALID_CONFIG;

    status = config_read(inventory, segment, bus, device_number,
                         function_number, 0x08u, &class_register);
    if (status != DAK_PCI_OK) return status;
    out_device->revision = (uint8_t)(class_register & 0xffu);
    out_device->programming_interface = (uint8_t)((class_register >> 8u) & 0xffu);
    out_device->subclass = (uint8_t)((class_register >> 16u) & 0xffu);
    out_device->class_code = (uint8_t)((class_register >> 24u) & 0xffu);

    status = config_read(inventory, segment, bus, device_number,
                         function_number, 0x0cu, &header_register);
    if (status != DAK_PCI_OK) return status;
    {
        const uint8_t raw_header = (uint8_t)((header_register >> 16u) & 0xffu);
        out_device->multifunction = (raw_header & 0x80u) != 0u;
        out_device->header_type = raw_header & 0x7fu;
    }

    if (out_device->header_type == 0u) out_device->bar_count = 6u;
    else if (out_device->header_type == 1u) out_device->bar_count = 2u;
    else if (out_device->header_type == 2u) out_device->bar_count = 1u;
    else return DAK_PCI_INVALID_CONFIG;

    if (out_device->header_type == 0u || out_device->header_type == 1u) {
        status = config_read(inventory, segment, bus, device_number,
                             function_number, 0x2cu, &subsystem_register);
        if (status != DAK_PCI_OK) return status;
        out_device->subsystem_vendor_id =
            (uint16_t)(subsystem_register & 0xffffu);
        out_device->subsystem_id = (uint16_t)(subsystem_register >> 16u);
    }

    status = config_read(inventory, segment, bus, device_number,
                         function_number, 0x3cu, &interrupt_register);
    if (status != DAK_PCI_OK) return status;
    out_device->interrupt_line = (uint8_t)(interrupt_register & 0xffu);
    out_device->interrupt_pin = (uint8_t)((interrupt_register >> 8u) & 0xffu);

    for (uint8_t index = 0u; index < out_device->bar_count; ++index) {
        status = config_read(inventory, segment, bus, device_number,
                             function_number,
                             (uint16_t)(0x10u + (uint16_t)index * 4u),
                             &out_device->bars[index]);
        if (status != DAK_PCI_OK) return status;
    }

    out_device->segment = segment;
    out_device->bus = bus;
    out_device->device = device_number;
    out_device->function = function_number;
    return read_standard_capabilities(inventory, out_device);
}

dak_pci_status dak_pci_inventory_init(
    dak_pci_inventory *inventory,
    dak_pci_read_config32_fn read_config32,
    void *provider_context
)
{
    if (inventory == NULL || read_config32 == NULL) {
        return DAK_PCI_INVALID_ARGUMENT;
    }
    (void)memset(inventory, 0, sizeof(*inventory));
    inventory->read_config32 = read_config32;
    inventory->provider_context = provider_context;
    inventory->generation = 1u;
    inventory->initialized = true;
    return DAK_PCI_OK;
}

dak_pci_status dak_pci_inventory_enumerate(
    dak_pci_inventory *inventory,
    uint16_t segment,
    uint8_t root_bus
)
{
    uint8_t bus_queue[DAK_PCI_MAX_BUSES];
    bool bus_visited[DAK_PCI_MAX_BUSES] = {false};
    uint16_t queue_head = 0u;
    uint16_t queue_tail = 0u;
    dak_pci_status status;

    if (inventory == NULL || !inventory->initialized ||
        inventory->read_config32 == NULL) return DAK_PCI_INVALID_ARGUMENT;
    if (inventory->generation == UINT32_MAX) return DAK_PCI_CAPACITY;

    inventory->device_count = 0u;
    inventory->buses_visited = 0u;
    bus_queue[queue_tail++] = root_bus;
    bus_visited[root_bus] = true;

    while (queue_head < queue_tail) {
        const uint8_t bus = bus_queue[queue_head++];
        ++inventory->buses_visited;

        for (uint8_t device_number = 0u; device_number < 32u; ++device_number) {
            uint32_t function0_id;
            uint32_t function0_header;
            uint8_t function_count = 1u;
            status = config_read(inventory, segment, bus, device_number,
                                 0u, 0x00u, &function0_id);
            if (status != DAK_PCI_OK) goto fail;
            if ((uint16_t)(function0_id & 0xffffu) == DAK_PCI_VENDOR_ABSENT ||
                (uint16_t)(function0_id & 0xffffu) == 0u) continue;

            status = config_read(inventory, segment, bus, device_number,
                                 0u, 0x0cu, &function0_header);
            if (status != DAK_PCI_OK) goto fail;
            if ((((function0_header >> 16u) & 0x80u) != 0u)) function_count = 8u;

            for (uint8_t function_number = 0u;
                 function_number < function_count; ++function_number) {
                dak_pci_device_v1 candidate;
                uint32_t id_register;
                uint32_t bridge_buses;
                status = config_read(inventory, segment, bus, device_number,
                                     function_number, 0x00u, &id_register);
                if (status != DAK_PCI_OK) goto fail;
                if ((uint16_t)(id_register & 0xffffu) == DAK_PCI_VENDOR_ABSENT ||
                    (uint16_t)(id_register & 0xffffu) == 0u) continue;
                if (inventory->device_count >= DAK_PCI_MAX_DEVICES) {
                    status = DAK_PCI_CAPACITY;
                    goto fail;
                }
                status = read_device(inventory, segment, bus, device_number,
                                     function_number, &candidate);
                if (status != DAK_PCI_OK) goto fail;

                inventory->devices[inventory->device_count++] = candidate;

                if (candidate.class_code == PCI_CLASS_BRIDGE &&
                    candidate.subclass == PCI_SUBCLASS_PCI_BRIDGE &&
                    candidate.header_type == 1u) {
                    status = config_read(inventory, segment, bus, device_number,
                                         function_number, 0x18u, &bridge_buses);
                    if (status != DAK_PCI_OK) goto fail;
                    {
                        const uint8_t secondary_bus =
                            (uint8_t)((bridge_buses >> 8u) & 0xffu);
                        const uint8_t subordinate_bus =
                            (uint8_t)((bridge_buses >> 16u) & 0xffu);
                        if (secondary_bus != 0u && secondary_bus != bus &&
                            !bus_visited[secondary_bus]) {
                            if (queue_tail >= DAK_PCI_MAX_BUSES) {
                                status = DAK_PCI_CAPACITY;
                                goto fail;
                            }
                            bus_visited[secondary_bus] = true;
                            bus_queue[queue_tail++] = secondary_bus;
                        }
                        if (subordinate_bus < secondary_bus) {
                            status = DAK_PCI_INVALID_CONFIG;
                            goto fail;
                        }
                    }
                }
            }
        }
    }

    ++inventory->generation;
    return DAK_PCI_OK;

fail:
    inventory->device_count = 0u;
    inventory->buses_visited = 0u;
    return status;
}

const dak_pci_device_v1 *dak_pci_inventory_find(
    const dak_pci_inventory *inventory,
    uint16_t vendor_id,
    uint16_t device_id
)
{
    if (inventory == NULL || !inventory->initialized) return NULL;
    for (size_t i = 0u; i < inventory->device_count; ++i) {
        const dak_pci_device_v1 *device = &inventory->devices[i];
        if (device->vendor_id == vendor_id && device->device_id == device_id) {
            return device;
        }
    }
    return NULL;
}

const dak_pci_device_v1 *dak_pci_inventory_find_class(
    const dak_pci_inventory *inventory,
    uint8_t class_code,
    uint8_t subclass
)
{
    if (inventory == NULL || !inventory->initialized) return NULL;
    for (size_t i = 0u; i < inventory->device_count; ++i) {
        const dak_pci_device_v1 *device = &inventory->devices[i];
        if (device->class_code == class_code && device->subclass == subclass) {
            return device;
        }
    }
    return NULL;
}

const char *dak_pci_status_name(dak_pci_status status)
{
    switch (status) {
        case DAK_PCI_OK: return "ok";
        case DAK_PCI_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_PCI_PROVIDER_ERROR: return "provider-error";
        case DAK_PCI_CAPACITY: return "capacity";
        case DAK_PCI_MALFORMED_CAPABILITY: return "malformed-capability";
        case DAK_PCI_INVALID_CONFIG: return "invalid-config";
        default: return "unknown";
    }
}
