#include "pci.h"

#define PCI_VENDOR_DEVICE 0x00u
#define PCI_CLASS_REVISION 0x08u
#define PCI_HEADER_TYPE 0x0cu
#define PCI_SUBSYSTEM_ID 0x2cu
#define PCI_BASE_ADDRESS_0 0x10u
#define PCI_INTERRUPT 0x3cu
#define PCI_BRIDGE_BUS_NUMBERS 0x18u
#define PCI_STATUS_CAPABILITIES (UINT32_C(1) << 20u)
#define PCI_CAPABILITY_POINTER_TYPE0 0x34u
#define PCI_CAPABILITY_POINTER_CARDBUS 0x14u
#define PCI_CAPABILITY_MIN_OFFSET 0x40u
#define PCI_CAPABILITY_MAX_OFFSET 0xfcu
#define PCI_CAPABILITY_EXPRESS 0x10u
#define PCI_CAPABILITY_MAX_HOPS 48u

#define PCI_HEADER_NORMAL 0x00u
#define PCI_HEADER_BRIDGE 0x01u
#define PCI_HEADER_CARDBUS 0x02u
#define PCI_HEADER_MULTIFUNCTION 0x80u
#define PCI_CLASS_BRIDGE 0x06u
#define PCI_SUBCLASS_PCI_BRIDGE 0x04u

static void clear_function(dak_pci_function *function) {
    unsigned char *bytes = (unsigned char *)function;
    size_t index;
    for (index = 0u; index < sizeof(*function); ++index) bytes[index] = 0u;
}

static int read_config(
    const dak_pci_config_ops *ops,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
) {
    uint16_t config_size;
    if (ops == NULL || ops->read32 == NULL || value == NULL ||
        device >= 32u || function >= 8u || (offset & 3u) != 0u) {
        return 0;
    }
    config_size = ops->config_space_size == 0u
        ? (uint16_t)DAK_PCI_CONFIG_SPACE_SIZE : ops->config_space_size;
    if (config_size < sizeof(uint32_t) ||
        offset > (uint16_t)(config_size - sizeof(uint32_t))) return 0;
    return ops->read32(ops->context, bus, device, function, offset, value) != 0;
}

static uint64_t make_instance_id(uint8_t bus, uint8_t device, uint8_t function) {
    return (((uint64_t)bus << 8u) |
            ((uint64_t)device << 3u) |
            (uint64_t)function) + 1u;
}

static uint8_t bar_count_for_header(uint8_t header_type) {
    switch (header_type & 0x7fu) {
        case PCI_HEADER_NORMAL: return 6u;
        case PCI_HEADER_BRIDGE: return 2u;
        case PCI_HEADER_CARDBUS: return 1u;
        default: return 0u;
    }
}

static int read_bars(
    const dak_pci_config_ops *ops,
    dak_pci_function *function
) {
    uint8_t index;
    function->bar_count = bar_count_for_header(function->header_type);

    for (index = 0u; index < function->bar_count; ++index) {
        uint32_t low;
        dak_pci_bar *bar = &function->bars[index];
        const uint16_t offset = (uint16_t)(PCI_BASE_ADDRESS_0 + (uint16_t)index * 4u);
        if (!read_config(ops, function->bus, function->device_number,
                         function->function, offset, &low)) return 0;

        if ((low & 1u) != 0u) {
            bar->type = DAK_PCI_BAR_IO;
            bar->base = (uint64_t)(low & UINT32_C(0xfffffffc));
            bar->assigned = bar->base != 0u ? 1u : 0u;
            continue;
        }

        {
            const uint32_t memory_type = (low >> 1u) & 3u;
            bar->prefetchable = (uint8_t)((low >> 3u) & 1u);
            if (memory_type == 2u) {
                uint32_t high;
                if (index + 1u >= function->bar_count ||
                    !read_config(ops, function->bus, function->device_number,
                        function->function, (uint16_t)(offset + 4u), &high)) {
                    return 0;
                }
                bar->type = DAK_PCI_BAR_MEMORY64;
                bar->base = ((uint64_t)high << 32u) |
                    (uint64_t)(low & UINT32_C(0xfffffff0));
                bar->consumes_next = 1u;
                bar->assigned = bar->base != 0u ? 1u : 0u;
                ++index;
            } else if (memory_type == 0u || memory_type == 1u) {
                bar->type = DAK_PCI_BAR_MEMORY32;
                bar->base = memory_type == 1u
                    ? (uint64_t)(low & UINT32_C(0x000ffff0))
                    : (uint64_t)(low & UINT32_C(0xfffffff0));
                bar->assigned = bar->base != 0u ? 1u : 0u;
            } else {
                /* Reserved memory BAR encoding: keep it visible but unusable. */
                bar->type = DAK_PCI_BAR_NONE;
                bar->base = 0u;
                bar->assigned = 0u;
            }
        }
    }
    return 1;
}


static int write_config(
    const dak_pci_config_ops *ops,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t value
) {
    uint16_t config_size;
    if (ops == NULL || ops->write32 == NULL ||
        device >= 32u || function >= 8u || (offset & 3u) != 0u) return 0;
    config_size = ops->config_space_size == 0u
        ? (uint16_t)DAK_PCI_CONFIG_SPACE_SIZE : ops->config_space_size;
    if (config_size < sizeof(uint32_t) ||
        offset > (uint16_t)(config_size - sizeof(uint32_t))) return 0;
    return ops->write32(ops->context, bus, device, function, offset, value) != 0;
}

static int power_of_two_u64(uint64_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int size_one_bar(
    const dak_pci_config_ops *ops,
    dak_pci_function *function,
    uint8_t index
) {
    dak_pci_bar *bar = &function->bars[index];
    const uint16_t offset = (uint16_t)(PCI_BASE_ADDRESS_0 + (uint16_t)index * 4u);
    uint32_t original_low = 0u;
    uint32_t original_high = 0u;
    uint32_t mask_low = 0u;
    uint32_t mask_high = 0u;
    int is_64 = bar->type == DAK_PCI_BAR_MEMORY64;
    int low_touched = 0;
    int high_touched = 0;
    int ok = 1;
    uint64_t mask;
    uint64_t size;

    bar->size = 0u;
    bar->sizing_valid = 0u;
    if (bar->type == DAK_PCI_BAR_NONE) return 1;
    if (bar->type != DAK_PCI_BAR_IO &&
        bar->type != DAK_PCI_BAR_MEMORY32 &&
        bar->type != DAK_PCI_BAR_MEMORY64) return 1;

    if (!read_config(ops, function->bus, function->device_number,
                     function->function, offset, &original_low)) return 0;
    if (is_64 &&
        (index + 1u >= function->bar_count ||
         !read_config(ops, function->bus, function->device_number,
                      function->function, (uint16_t)(offset + 4u),
                      &original_high))) return 0;

    if (!write_config(ops, function->bus, function->device_number,
                      function->function, offset, UINT32_MAX)) return 0;
    low_touched = 1;
    if (is_64) {
        if (!write_config(ops, function->bus, function->device_number,
                          function->function, (uint16_t)(offset + 4u),
                          UINT32_MAX)) {
            ok = 0;
            goto restore;
        }
        high_touched = 1;
    }
    if (!read_config(ops, function->bus, function->device_number,
                     function->function, offset, &mask_low)) {
        ok = 0;
        goto restore;
    }
    if (is_64 &&
        !read_config(ops, function->bus, function->device_number,
                     function->function, (uint16_t)(offset + 4u),
                     &mask_high)) {
        ok = 0;
        goto restore;
    }

restore:
    if (high_touched &&
        !write_config(ops, function->bus, function->device_number,
                      function->function, (uint16_t)(offset + 4u),
                      original_high)) ok = 0;
    if (low_touched &&
        !write_config(ops, function->bus, function->device_number,
                      function->function, offset, original_low)) ok = 0;
    if (!ok) return 0;

    if (bar->type == DAK_PCI_BAR_IO) {
        if ((mask_low & UINT32_C(0xffff0000)) == 0u) {
            const uint16_t mask16 = (uint16_t)(mask_low & UINT32_C(0x0000fffc));
            size = (uint64_t)((uint16_t)(~mask16 + 1u));
        } else {
            mask = (uint64_t)(mask_low & UINT32_C(0xfffffffc));
            size = (uint64_t)((uint32_t)(~(uint32_t)mask) + 1u);
        }
        if (size > UINT64_C(0x10000)) return 1;
    } else if (is_64) {
        mask = ((uint64_t)mask_high << 32u) |
            (uint64_t)(mask_low & UINT32_C(0xfffffff0));
        size = ~mask + 1u;
    } else {
        mask = (uint64_t)(mask_low & UINT32_C(0xfffffff0));
        size = (uint64_t)((uint32_t)(~(uint32_t)mask) + 1u);
    }

    if (!power_of_two_u64(size) ||
        size < (bar->type == DAK_PCI_BAR_IO ? 4u : 16u)) return 1;
    if (bar->assigned != 0u) {
        if ((bar->base & (size - 1u)) != 0u ||
            bar->base > UINT64_MAX - size) return 1;
        if (bar->type == DAK_PCI_BAR_IO &&
            (bar->base > UINT64_C(0xffff) ||
             size > UINT64_C(0x10000) - bar->base)) return 1;
    }

    bar->size = size;
    bar->sizing_valid = 1u;
    return 1;
}

dak_pci_status dak_pci_size_bars(
    const dak_pci_config_ops *ops,
    dak_pci_function *functions,
    size_t count
) {
    if (ops == NULL || ops->read32 == NULL || ops->write32 == NULL ||
        (count != 0u && functions == NULL)) return DAK_PCI_INVALID_ARGUMENT;

    for (size_t i = 0u; i < count; ++i) {
        dak_pci_function *function = &functions[i];
        uint32_t original_command = 0u;
        int command_disabled = 0;
        int bars_ok = 1;

        if (!read_config(ops, function->bus, function->device_number,
                         function->function, 0x04u, &original_command)) {
            return DAK_PCI_CONFIG_ERROR;
        }
        /* Status is W1C: write zero to its upper half while updating Command. */
        if (!write_config(ops, function->bus, function->device_number,
                          function->function, 0x04u,
                          (original_command & UINT32_C(0x0000ffff)) & ~UINT32_C(0x0007))) {
            return DAK_PCI_CONFIG_ERROR;
        }
        command_disabled = 1;

        for (uint8_t bar = 0u; bar < function->bar_count; ++bar) {
            dak_pci_bar *resource = &function->bars[bar];
            if (resource->type == DAK_PCI_BAR_NONE) continue;
            if (!size_one_bar(ops, function, bar)) {
                bars_ok = 0;
                break;
            }
            if (resource->consumes_next != 0u) ++bar;
        }

        if (command_disabled &&
            !write_config(ops, function->bus, function->device_number,
                          function->function, 0x04u,
                          original_command & UINT32_C(0x0000ffff))) {
            return DAK_PCI_CONFIG_ERROR;
        }
        if (!bars_ok) return DAK_PCI_CONFIG_ERROR;

        function->device.resource_count = 0u;
        function->device.capabilities &= ~DAK_DEVICE_CAP_MMIO;
        for (uint8_t bar = 0u; bar < function->bar_count; ++bar) {
            const dak_pci_bar *resource = &function->bars[bar];
            dak_device_resource *out;
            if (resource->assigned == 0u || resource->sizing_valid == 0u) {
                if (resource->consumes_next != 0u) ++bar;
                continue;
            }
            if (function->device.resource_count >= DAK_DEVICE_MAX_RESOURCES)
                return DAK_PCI_CAPACITY;
            out = &function->device.resources[function->device.resource_count++];
            out->start = resource->base;
            out->length = resource->size;
            out->type = resource->type == DAK_PCI_BAR_IO
                ? DAK_RESOURCE_IOPORT : DAK_RESOURCE_MMIO;
            out->flags = 0u;
            if (out->type == DAK_RESOURCE_MMIO)
                function->device.capabilities |= DAK_DEVICE_CAP_MMIO;
            if (resource->consumes_next != 0u) ++bar;
        }
        if (function->device.resource_count == 0u)
            function->device.capabilities &= ~DAK_DEVICE_CAP_MMIO;
    }
    return DAK_PCI_OK;
}

static int discover_pcie_extended_capabilities(
    const dak_pci_config_ops *ops,
    dak_pci_function *function
) {
    uint16_t config_size;
    uint16_t offset = 0x100u;
    uint16_t visited[256];
    uint16_t visited_count = 0u;
    unsigned hop;

    config_size = ops->config_space_size == 0u
        ? (uint16_t)DAK_PCI_CONFIG_SPACE_SIZE : ops->config_space_size;
    if (config_size < DAK_PCI_EXTENDED_CONFIG_SPACE_SIZE) return 1;

    for (hop = 0u; hop < 256u && offset != 0u; ++hop) {
        uint32_t header;
        uint16_t id;
        uint16_t next;
        if (offset < 0x100u || offset > 0xffcu || (offset & 3u) != 0u) {
            function->pcie_capability_invalid = 1u;
            return 1;
        }
        for (uint16_t index = 0u; index < visited_count; ++index) {
            if (visited[index] == offset) {
                function->pcie_capability_invalid = 1u;
                return 1;
            }
        }
        visited[visited_count++] = offset;

        /* A mixed ECAM/legacy scan can encounter a device without ECAM mapping. */
        if (!read_config(ops, function->bus, function->device_number,
                         function->function, offset, &header)) return 1;
        if (header == 0u || header == UINT32_MAX) return 1;

        id = (uint16_t)(header & UINT32_C(0xffff));
        next = (uint16_t)((header >> 20u) & UINT32_C(0x0fff));
        if (id == 0u || id == UINT16_MAX) return 1;
        if (function->pcie_extended_capability_count < UINT16_MAX) {
            ++function->pcie_extended_capability_count;
        }
        if (function->pcie_extended_capability_count <=
            DAK_PCI_EXT_CAP_MAX_RECORDED) {
            function->pcie_extended_capability_ids[
                function->pcie_extended_capability_count - 1u] = id;
        }
        if (next == 0u) return 1;
        offset = next;
    }

    if (offset != 0u) function->pcie_capability_invalid = 1u;
    return 1;
}

static int discover_pcie_capability(
    const dak_pci_config_ops *ops,
    dak_pci_function *function
) {
    uint32_t status;
    uint32_t pointer_word;
    uint16_t pointer_offset;
    uint8_t pointer;
    uint8_t hops = 0u;

    if (!read_config(ops, function->bus, function->device_number,
                     function->function, 0x04u, &status)) return 0;
    if ((status & PCI_STATUS_CAPABILITIES) == 0u) return 1;

    pointer_offset = (function->header_type & 0x7fu) == PCI_HEADER_CARDBUS
        ? PCI_CAPABILITY_POINTER_CARDBUS
        : PCI_CAPABILITY_POINTER_TYPE0;
    if (!read_config(ops, function->bus, function->device_number,
                     function->function, pointer_offset, &pointer_word)) {
        return 0;
    }
    pointer = (uint8_t)(pointer_word & UINT32_C(0xff));

    while (pointer != 0u && hops < PCI_CAPABILITY_MAX_HOPS) {
        uint32_t capability;
        uint8_t next;
        if (pointer < PCI_CAPABILITY_MIN_OFFSET ||
            pointer > PCI_CAPABILITY_MAX_OFFSET || (pointer & 3u) != 0u) {
            function->pcie_capability_invalid = 1u;
            return 1;
        }
        if (!read_config(ops, function->bus, function->device_number,
                         function->function, pointer, &capability)) return 0;
        next = (uint8_t)((capability >> 8u) & UINT32_C(0xff));
        if ((capability & UINT32_C(0xff)) == PCI_CAPABILITY_EXPRESS) {
            function->pcie_present = 1u;
            function->pcie_capability_offset = pointer;
            function->pcie_device_type =
                (uint8_t)((capability >> 20u) & UINT32_C(0x0f));
            return discover_pcie_extended_capabilities(ops, function);
        }
        pointer = next;
        ++hops;
    }

    if (pointer != 0u) function->pcie_capability_invalid = 1u;
    return 1;
}

static int fill_function(
    const dak_pci_config_ops *ops,
    uint8_t bus,
    uint8_t device,
    uint8_t function_number,
    dak_pci_function *out
) {
    uint32_t identity;
    uint32_t class_revision;
    uint32_t header;
    uint32_t interrupt;
    uint16_t vendor;
    uint16_t device_id;
    uint8_t header_type;
    uint8_t class_code;
    uint8_t subclass;
    uint8_t programming_interface;

    if (!read_config(ops, bus, device, function_number,
                     PCI_VENDOR_DEVICE, &identity)) return -1;
    if (identity == UINT32_MAX) return 0;

    vendor = (uint16_t)(identity & UINT32_C(0xffff));
    device_id = (uint16_t)(identity >> 16u);
    if (vendor == UINT16_MAX || vendor == 0u) return 0;

    if (!read_config(ops, bus, device, function_number,
                     PCI_CLASS_REVISION, &class_revision) ||
        !read_config(ops, bus, device, function_number,
                     PCI_HEADER_TYPE, &header) ||
        !read_config(ops, bus, device, function_number,
                     PCI_INTERRUPT, &interrupt)) return -1;

    class_code = (uint8_t)(class_revision >> 24u);
    subclass = (uint8_t)(class_revision >> 16u);
    programming_interface = (uint8_t)(class_revision >> 8u);
    header_type = (uint8_t)(header >> 16u);

    clear_function(out);
    out->bus = bus;
    out->device_number = device;
    out->function = function_number;
    out->header_type = header_type;
    out->interrupt_line = (uint8_t)(interrupt & UINT32_C(0xff));
    out->interrupt_pin = (uint8_t)((interrupt >> 8u) & UINT32_C(0xff));

    out->device.struct_size = (uint32_t)sizeof(out->device);
    out->device.state = DAK_DEVICE_DISCOVERED;
    out->device.instance_id = make_instance_id(bus, device, function_number);
    out->device.id.bus = DAK_BUS_PCI;
    out->device.id.vendor = vendor;
    out->device.id.device = device_id;
    out->device.id.subvendor = DAK_ID_ANY_U16;
    out->device.id.subdevice = DAK_ID_ANY_U16;
    out->device.id.class_code = class_code;
    out->device.id.subclass = subclass;
    out->device.id.programming_interface = programming_interface;
    out->device.driver_data = out;

    if ((header_type & 0x7fu) == PCI_HEADER_NORMAL) {
        uint32_t subsystem;
        if (!read_config(ops, bus, device, function_number,
                         PCI_SUBSYSTEM_ID, &subsystem)) return -1;
        out->device.id.subvendor = (uint16_t)(subsystem & UINT32_C(0xffff));
        out->device.id.subdevice = (uint16_t)(subsystem >> 16u);
    }

    if (!read_bars(ops, out)) return -1;
    {
        uint8_t index;
        for (index = 0u; index < out->bar_count; ++index) {
            if (out->bars[index].assigned != 0u &&
                (out->bars[index].type == DAK_PCI_BAR_MEMORY32 ||
                 out->bars[index].type == DAK_PCI_BAR_MEMORY64)) {
                out->device.capabilities |= DAK_DEVICE_CAP_MMIO;
            }
        }
    }

    if (class_code == PCI_CLASS_BRIDGE && subclass == PCI_SUBCLASS_PCI_BRIDGE) {
        uint32_t buses;
        if (!read_config(ops, bus, device, function_number,
                         PCI_BRIDGE_BUS_NUMBERS, &buses)) return -1;
        out->primary_bus = (uint8_t)(buses & UINT32_C(0xff));
        out->secondary_bus = (uint8_t)(buses >> 8u);
        out->subordinate_bus = (uint8_t)(buses >> 16u);
    }

    if (!discover_pcie_capability(ops, out)) return -1;
    return 1;
}

dak_pci_status dak_pci_enumerate(
    const dak_pci_config_ops *ops,
    dak_pci_function *functions,
    size_t capacity,
    size_t *out_count
) {
    size_t count = 0u;
    uint16_t bus;

    if (out_count == NULL || ops == NULL || ops->read32 == NULL ||
        (capacity != 0u && functions == NULL)) {
        return DAK_PCI_INVALID_ARGUMENT;
    }
    *out_count = 0u;
    if (capacity == 0u) return DAK_PCI_CAPACITY;

    for (bus = 0u; bus <= UINT8_MAX; ++bus) {
        uint8_t device;
        for (device = 0u; device < 32u; ++device) {
            uint32_t identity;
            uint32_t header;
            uint8_t function_limit = 1u;
            uint8_t function_number;

            if (!read_config(ops, (uint8_t)bus, device, 0u,
                             PCI_VENDOR_DEVICE, &identity)) {
                return DAK_PCI_CONFIG_ERROR;
            }
            if (identity == UINT32_MAX ||
                (uint16_t)(identity & UINT32_C(0xffff)) == UINT16_MAX ||
                (uint16_t)(identity & UINT32_C(0xffff)) == 0u) {
                continue;
            }
            if (!read_config(ops, (uint8_t)bus, device, 0u,
                             PCI_HEADER_TYPE, &header)) {
                return DAK_PCI_CONFIG_ERROR;
            }
            if (((uint8_t)(header >> 16u) & PCI_HEADER_MULTIFUNCTION) != 0u) {
                function_limit = 8u;
            }

            for (function_number = 0u;
                 function_number < function_limit;
                 ++function_number) {
                dak_pci_function candidate;
                int found = fill_function(
                    ops, (uint8_t)bus, device, function_number, &candidate
                );
                if (found < 0) {
                    *out_count = count;
                    return DAK_PCI_CONFIG_ERROR;
                }
                if (found > 0) {
                    if (count == capacity) {
                        *out_count = count;
                        return DAK_PCI_CAPACITY;
                    }
                    functions[count] = candidate;
                    functions[count].device.driver_data = &functions[count];
                    ++count;
                }
            }
        }
    }

    *out_count = count;
    return DAK_PCI_OK;
}

static dak_driver_status pci_bridge_probe(
    dak_device *device,
    const dak_driver *driver
) {
    dak_pci_function *function;
    (void)driver;
    if (device == NULL || device->driver_data == NULL) {
        return DAK_DRIVER_INVALID_ARGUMENT;
    }
    function = (dak_pci_function *)device->driver_data;
    if ((function->header_type & 0x7fu) != PCI_HEADER_BRIDGE ||
        function->primary_bus != function->bus ||
        function->secondary_bus == 0u ||
        function->secondary_bus == function->bus ||
        function->subordinate_bus < function->secondary_bus) {
        return DAK_DRIVER_PROBE_FAILED;
    }
    function->bridge_topology_valid = 1u;
    return DAK_DRIVER_OK;
}

static const dak_driver_match pci_bridge_matches[] = {{
    {
        DAK_BUS_PCI, DAK_ID_ANY_U16, DAK_ID_ANY_U16,
        DAK_ID_ANY_U16, DAK_ID_ANY_U16,
        PCI_CLASS_BRIDGE, PCI_SUBCLASS_PCI_BRIDGE, DAK_ID_ANY_U8
    }
}};

static const dak_driver pci_bridge_driver = {
    DAK_DRIVER_ABI_VERSION,
    sizeof(dak_driver),
    "dak-pci-bridge",
    pci_bridge_matches,
    sizeof(pci_bridge_matches) / sizeof(pci_bridge_matches[0]),
    0u,
    pci_bridge_probe,
    NULL
};

dak_driver_status dak_pci_register_builtin_drivers(
    dak_driver_registry *registry
) {
    return dak_driver_register(registry, &pci_bridge_driver);
}

dak_pci_status dak_pci_bind_all(
    dak_driver_registry *registry,
    dak_pci_function *functions,
    size_t count,
    dak_pci_binding_summary *summary
) {
    size_t index;
    dak_pci_binding_summary result = {0u, 0u, 0u, 0u};
    if (registry == NULL || summary == NULL ||
        (count != 0u && functions == NULL)) {
        return DAK_PCI_INVALID_ARGUMENT;
    }
    result.discovered = count;
    for (index = 0u; index < count; ++index) {
        const dak_driver_status status =
            dak_driver_bind(registry, &functions[index].device);
        if (status == DAK_DRIVER_OK) {
            ++result.bound;
        } else if (status == DAK_DRIVER_NO_MATCH) {
            ++result.unbound;
        } else {
            ++result.failed;
        }
    }
    *summary = result;
    return DAK_PCI_OK;
}
