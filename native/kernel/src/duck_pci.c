#include "duck_pci.h"

#define PCI_CONFIG_VENDOR_DEVICE 0x00u
#define PCI_CONFIG_COMMAND_STATUS 0x04u
#define PCI_CONFIG_CLASS_REVISION 0x08u
#define PCI_CONFIG_HEADER_TYPE 0x0cu
#define PCI_CONFIG_BAR0 0x10u
#define PCI_CONFIG_INTERRUPT 0x3cu
#define PCI_VENDOR_ABSENT 0xffffu

static int read_config(
    const duck_pci_config_ops *ops,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
)
{
    if (ops == NULL || ops->read32 == NULL || value == NULL ||
        offset > 0xfcu || (offset & 3u) != 0u) return 0;
    return ops->read32(ops->context, bus, device, function, offset, value) != 0;
}

static int read_function(
    const duck_pci_config_ops *ops,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    duck_pci_device *out,
    int *present
)
{
    uint32_t identity, command_status, class_revision, header, interrupt;
    uint32_t bar_index;
    uint8_t header_kind;

    *present = 0;
    if (!read_config(ops, bus, device, function, PCI_CONFIG_VENDOR_DEVICE, &identity)) return 0;
    if ((uint16_t)(identity & 0xffffu) == PCI_VENDOR_ABSENT ||
        (uint16_t)(identity & 0xffffu) == 0u) return 1;
    if (!read_config(ops, bus, device, function, PCI_CONFIG_COMMAND_STATUS, &command_status) ||
        !read_config(ops, bus, device, function, PCI_CONFIG_CLASS_REVISION, &class_revision) ||
        !read_config(ops, bus, device, function, PCI_CONFIG_HEADER_TYPE, &header) ||
        !read_config(ops, bus, device, function, PCI_CONFIG_INTERRUPT, &interrupt)) return 0;

    out->bus = bus;
    out->device = device;
    out->function = function;
    out->vendor_id = (uint16_t)(identity & 0xffffu);
    out->device_id = (uint16_t)(identity >> 16u);
    out->command = (uint16_t)(command_status & 0xffffu);
    out->status = (uint16_t)(command_status >> 16u);
    out->revision_id = (uint8_t)(class_revision & 0xffu);
    out->programming_interface = (uint8_t)((class_revision >> 8u) & 0xffu);
    out->subclass = (uint8_t)((class_revision >> 16u) & 0xffu);
    out->class_code = (uint8_t)(class_revision >> 24u);
    out->header_type = (uint8_t)((header >> 16u) & 0xffu);
    out->interrupt_line = (uint8_t)(interrupt & 0xffu);
    out->interrupt_pin = (uint8_t)((interrupt >> 8u) & 0xffu);
    out->bar_count = 0u;
    for (bar_index = 0u; bar_index < DUCK_PCI_BAR_COUNT; ++bar_index) out->bars[bar_index] = 0u;

    header_kind = (uint8_t)(out->header_type & 0x7fu);
    if (header_kind == 0u) out->bar_count = 6u;
    else if (header_kind == 1u) out->bar_count = 2u;
    else out->bar_count = 0u;

    for (bar_index = 0u; bar_index < out->bar_count; ++bar_index) {
        if (!read_config(
                ops, bus, device, function,
                (uint16_t)(PCI_CONFIG_BAR0 + (bar_index * 4u)),
                &out->bars[bar_index])) return 0;
    }
    *present = 1;
    return 1;
}

duck_pci_status duck_pci_scan(
    const duck_pci_config_ops *ops,
    uint8_t bus_first,
    uint8_t bus_last,
    duck_pci_device *devices,
    size_t capacity,
    size_t *device_count
)
{
    size_t count = 0u;
    uint16_t bus;
    if (device_count != NULL) *device_count = 0u;
    if (ops == NULL || ops->read32 == NULL || devices == NULL ||
        capacity == 0u || device_count == NULL || bus_first > bus_last)
        return DUCK_PCI_INVALID_ARGUMENT;

    for (bus = bus_first; bus <= (uint16_t)bus_last; ++bus) {
        unsigned int device;
        for (device = 0u; device < 32u; ++device) {
            duck_pci_device first_function;
            int present = 0;
            uint8_t function_limit = 1u;
            uint8_t function;
            if (!read_function(ops, (uint8_t)bus, (uint8_t)device, 0u,
                               &first_function, &present)) {
                *device_count = count;
                return DUCK_PCI_IO_ERROR;
            }
            if (!present) continue;
            if (count >= capacity) {
                *device_count = count;
                return DUCK_PCI_CAPACITY_EXHAUSTED;
            }
            devices[count++] = first_function;
            if ((first_function.header_type & 0x80u) != 0u)
                function_limit = DUCK_PCI_MAX_FUNCTIONS;
            for (function = 1u; function < function_limit; ++function) {
                duck_pci_device candidate;
                if (!read_function(ops, (uint8_t)bus, (uint8_t)device, function,
                                   &candidate, &present)) {
                    *device_count = count;
                    return DUCK_PCI_IO_ERROR;
                }
                if (!present) continue;
                if (count >= capacity) {
                    *device_count = count;
                    return DUCK_PCI_CAPACITY_EXHAUSTED;
                }
                devices[count++] = candidate;
            }
        }
    }
    *device_count = count;
    return DUCK_PCI_OK;
}

const char *duck_pci_status_name(duck_pci_status status)
{
    switch (status) {
    case DUCK_PCI_OK: return "ok";
    case DUCK_PCI_INVALID_ARGUMENT: return "invalid argument";
    case DUCK_PCI_IO_ERROR: return "configuration read failed";
    case DUCK_PCI_CAPACITY_EXHAUSTED: return "device buffer capacity exhausted";
    default: return "unknown PCI status";
    }
}
