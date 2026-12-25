#include "pci_probe.h"

#define PCI_CONFIG_ADDRESS 0x0cf8u
#define PCI_CONFIG_DATA    0x0cfcu
#define PCI_MAX_BUSES      256u

static void port_out32(uint16_t port, uint32_t value)
{
    __asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"(port));
}
static uint32_t port_in32(uint16_t port)
{
    uint32_t value;
    __asm__ volatile ("inl %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
static uint32_t config_read(uint8_t bus, uint8_t device,
                            uint8_t function, uint8_t offset)
{
    const uint32_t address = UINT32_C(0x80000000) |
        ((uint32_t)bus << 16u) | ((uint32_t)device << 11u) |
        ((uint32_t)function << 8u) | ((uint32_t)offset & UINT32_C(0xfcu));
    port_out32(PCI_CONFIG_ADDRESS, address);
    return port_in32(PCI_CONFIG_DATA);
}
static void append_hex(char *out, size_t capacity, size_t *used,
                       uint32_t value, unsigned digits)
{
    static const char alphabet[] = "0123456789abcdef";
    unsigned shift;
    if (capacity == 0u || *used >= capacity) return;
    for (shift = digits; shift > 0u && *used + 1u < capacity; --shift) {
        const unsigned bit = (shift - 1u) * 4u;
        out[(*used)++] = alphabet[(value >> bit) & 0x0fu];
    }
    out[*used] = '\0';
}
static void append_text(char *out, size_t capacity, size_t *used,
                        const char *value)
{
    size_t i = 0u;
    if (capacity == 0u || *used >= capacity) return;
    while (value[i] != '\0' && *used + 1u < capacity) {
        out[(*used)++] = value[i++];
    }
    out[*used] = '\0';
}
static void build_ids(duck_device_record *record, uint8_t bus,
                      uint8_t device, uint8_t function,
                      uint16_t vendor, uint16_t product,
                      uint8_t class_code, uint8_t subclass)
{
    size_t n = 0u;
    record->instance_id[0] = '\0';
    append_text(record->instance_id, sizeof(record->instance_id), &n, "pci-");
    append_hex(record->instance_id, sizeof(record->instance_id), &n, bus, 2u);
    append_text(record->instance_id, sizeof(record->instance_id), &n, "-");
    append_hex(record->instance_id, sizeof(record->instance_id), &n, device, 2u);
    append_text(record->instance_id, sizeof(record->instance_id), &n, "-");
    append_hex(record->instance_id, sizeof(record->instance_id), &n, function, 1u);

    n = 0u;
    record->hardware_id[0] = '\0';
    append_text(record->hardware_id, sizeof(record->hardware_id), &n, "PCI\\VEN_");
    append_hex(record->hardware_id, sizeof(record->hardware_id), &n, vendor, 4u);
    append_text(record->hardware_id, sizeof(record->hardware_id), &n, "&DEV_");
    append_hex(record->hardware_id, sizeof(record->hardware_id), &n, product, 4u);

    n = 0u;
    record->friendly_name[0] = '\0';
    append_text(record->friendly_name, sizeof(record->friendly_name), &n, "PCI ");
    append_hex(record->friendly_name, sizeof(record->friendly_name), &n, vendor, 4u);
    append_text(record->friendly_name, sizeof(record->friendly_name), &n, ":");
    append_hex(record->friendly_name, sizeof(record->friendly_name), &n, product, 4u);
    append_text(record->friendly_name, sizeof(record->friendly_name), &n, " class ");
    append_hex(record->friendly_name, sizeof(record->friendly_name), &n, class_code, 2u);
    append_text(record->friendly_name, sizeof(record->friendly_name), &n, ":");
    append_hex(record->friendly_name, sizeof(record->friendly_name), &n, subclass, 2u);
}

duck_pci_probe_status duck_pci_probe_legacy_config(
    duck_device_registry *registry,
    size_t *devices_found,
    size_t *buses_scanned)
{
    uint8_t queue[PCI_MAX_BUSES];
    uint8_t visited[PCI_MAX_BUSES];
    size_t queue_head = 0u, queue_tail = 0u;
    size_t found = 0u, scanned = 0u;

    if (registry == NULL || devices_found == NULL || buses_scanned == NULL)
        return DUCK_PCI_PROBE_INVALID_ARGUMENT;
    *devices_found = 0u;
    *buses_scanned = 0u;

    for (size_t i = 0u; i < PCI_MAX_BUSES; ++i) visited[i] = 0u;
    queue[queue_tail++] = 0u;
    visited[0] = 1u;

    while (queue_head < queue_tail) {
        const uint8_t bus = queue[queue_head++];
        ++scanned;

        for (uint8_t device = 0u; device < 32u; ++device) {
            const uint32_t first_id = config_read(bus, device, 0u, 0x00u);
            const uint16_t first_vendor = (uint16_t)(first_id & 0xffffu);
            uint32_t header_register;
            uint8_t header_type;
            uint8_t function_count;

            if (first_vendor == UINT16_MAX || first_vendor == 0u) continue;
            header_register = config_read(bus, device, 0u, 0x0cu);
            header_type = (uint8_t)((header_register >> 16u) & 0xffu);
            function_count = (header_type & 0x80u) != 0u ? 8u : 1u;

            for (uint8_t function = 0u; function < function_count; ++function) {
                const uint32_t id = function == 0u ? first_id :
                    config_read(bus, device, function, 0x00u);
                const uint16_t vendor = (uint16_t)(id & 0xffffu);
                const uint16_t product = (uint16_t)(id >> 16u);
                const uint32_t class_register =
                    config_read(bus, device, function, 0x08u);
                const uint8_t class_code = (uint8_t)(class_register >> 24u);
                const uint8_t subclass = (uint8_t)(class_register >> 16u);
                const uint32_t fn_header =
                    config_read(bus, device, function, 0x0cu);
                duck_device_record record;

                if (vendor == UINT16_MAX || vendor == 0u) continue;
                for (size_t j = 0u; j < sizeof(record); ++j)
                    ((uint8_t *)&record)[j] = 0u;
                build_ids(&record, bus, device, function, vendor, product,
                          class_code, subclass);
                record.bus = DUCK_DEVICE_BUS_PCI;
                record.state = DUCK_DEVICE_ENUMERATED;
                record.removable = 0u;
                record.critical = class_code == 0x06u ? 1u : 0u;
                record.pci_vendor_id = vendor;
                record.pci_device_id = product;
                record.pci_class_code = class_code;
                record.pci_subclass = subclass;
                record.pci_programming_interface = (uint8_t)(class_register >> 8u);
                record.pci_header_type = (uint8_t)(fn_header >> 16u);
                {
                    const uint32_t interrupt = config_read(bus, device, function, 0x3cu);
                    record.pci_interrupt_line = (uint8_t)interrupt;
                    record.pci_interrupt_pin = (uint8_t)(interrupt >> 8u);
                    const uint8_t bar_count =
                        (record.pci_header_type & 0x7fu) == 0u ? 6u :
                        (record.pci_header_type & 0x7fu) == 1u ? 2u : 0u;
                    for (uint8_t bar = 0u; bar < bar_count; ++bar) {
                        record.pci_bars[bar] = config_read(
                            bus, device, function, (uint8_t)(0x10u + bar * 4u)
                        );
                    }
                }

                if (duck_device_registry_add(registry, &record,
                                             registry->revision) != DUCK_DEVICE_OK) {
                    *devices_found = found;
                    *buses_scanned = scanned;
                    return DUCK_PCI_PROBE_REGISTRY_FULL;
                }
                ++found;

                /* PCI-to-PCI bridges expose the next bus in bus-number register. */
                if (class_code == 0x06u && subclass == 0x04u &&
                    ((fn_header >> 16u) & 0x7fu) == 0x01u) {
                    const uint32_t buses = config_read(bus, device, function, 0x18u);
                    const uint8_t secondary = (uint8_t)(buses >> 8u);
                    const uint8_t subordinate = (uint8_t)(buses >> 16u);
                    if (secondary != 0u && subordinate >= secondary &&
                        visited[secondary] == 0u && queue_tail < PCI_MAX_BUSES) {
                        visited[secondary] = 1u;
                        queue[queue_tail++] = secondary;
                    }
                }
            }
        }
    }

    *devices_found = found;
    *buses_scanned = scanned;
    return DUCK_PCI_PROBE_OK;
}
