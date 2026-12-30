#include "duck_pci_ecam.h"

#define ACPI_MCFG_FIXED_BYTES 44u
#define ACPI_MCFG_ALLOCATION_BYTES 16u
#define PCI_ECAM_BUS_BYTES UINT64_C(0x100000)
#define PCI_ECAM_DEVICE_SHIFT 15u
#define PCI_ECAM_FUNCTION_SHIFT 12u
#define PCI_ECAM_REGISTER_LIMIT 0xffcu

static uint16_t read_le16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t read_le32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] |
        ((uint32_t)bytes[1] << 8u) |
        ((uint32_t)bytes[2] << 16u) |
        ((uint32_t)bytes[3] << 24u);
}

static uint64_t read_le64(const uint8_t *bytes)
{
    return (uint64_t)read_le32(bytes) |
        ((uint64_t)read_le32(bytes + 4) << 32u);
}

static int all_zero(const uint8_t *bytes, size_t length)
{
    size_t index;
    for (index = 0u; index < length; ++index) {
        if (bytes[index] != 0u) return 0;
    }
    return 1;
}

static uint8_t checksum8(const uint8_t *bytes, size_t length)
{
    uint8_t sum = 0u;
    size_t index;
    for (index = 0u; index < length; ++index) sum = (uint8_t)(sum + bytes[index]);
    return sum;
}

static int window_valid(const duck_pci_ecam_window *window)
{
    uint64_t bus_count;
    uint64_t required_bytes;
    if (window == NULL || window->start_bus > window->end_bus ||
        (window->physical_base & (PCI_ECAM_BUS_BYTES - 1u)) != 0u) return 0;
    bus_count = (uint64_t)window->end_bus - (uint64_t)window->start_bus + 1u;
    required_bytes = bus_count * PCI_ECAM_BUS_BYTES;
    return window->physical_base <= UINT64_MAX - required_bytes;
}

static int windows_overlap(const duck_pci_ecam_window *left, const duck_pci_ecam_window *right)
{
    const uint64_t left_size = ((uint64_t)left->end_bus - left->start_bus + 1u) * PCI_ECAM_BUS_BYTES;
    const uint64_t right_size = ((uint64_t)right->end_bus - right->start_bus + 1u) * PCI_ECAM_BUS_BYTES;
    const uint64_t left_end = left->physical_base + left_size;
    const uint64_t right_end = right->physical_base + right_size;
    if (left->segment_group == right->segment_group &&
        left->start_bus <= right->end_bus && right->start_bus <= left->end_bus) return 1;
    return left->physical_base < right_end && right->physical_base < left_end;
}

duck_pci_ecam_status duck_pci_ecam_parse_mcfg(
    const void *table,
    size_t available_bytes,
    duck_pci_ecam_window *windows,
    size_t capacity,
    size_t *window_count
)
{
    const uint8_t *bytes = (const uint8_t *)table;
    uint32_t table_length;
    size_t entry_count;
    size_t index;
    if (window_count != NULL) *window_count = 0u;
    if (table == NULL || windows == NULL || capacity == 0u || window_count == NULL)
        return DUCK_PCI_ECAM_INVALID_ARGUMENT;
    if (available_bytes < ACPI_MCFG_FIXED_BYTES ||
        bytes[0] != 'M' || bytes[1] != 'C' || bytes[2] != 'F' || bytes[3] != 'G')
        return DUCK_PCI_ECAM_INVALID_MCFG;

    table_length = read_le32(bytes + 4u);
    if (table_length < ACPI_MCFG_FIXED_BYTES || (size_t)table_length > available_bytes ||
        ((size_t)table_length - ACPI_MCFG_FIXED_BYTES) % ACPI_MCFG_ALLOCATION_BYTES != 0u ||
        !all_zero(bytes + 36u, 8u)) return DUCK_PCI_ECAM_INVALID_MCFG;
    if (checksum8(bytes, (size_t)table_length) != 0u) return DUCK_PCI_ECAM_CHECKSUM_ERROR;

    entry_count = ((size_t)table_length - ACPI_MCFG_FIXED_BYTES) / ACPI_MCFG_ALLOCATION_BYTES;
    if (entry_count == 0u) return DUCK_PCI_ECAM_INVALID_MCFG;
    if (entry_count > capacity) return DUCK_PCI_ECAM_CAPACITY_EXHAUSTED;

    for (index = 0u; index < entry_count; ++index) {
        const uint8_t *entry = bytes + ACPI_MCFG_FIXED_BYTES + index * ACPI_MCFG_ALLOCATION_BYTES;
        duck_pci_ecam_window candidate;
        size_t prior;
        candidate.physical_base = read_le64(entry);
        candidate.segment_group = read_le16(entry + 8u);
        candidate.start_bus = entry[10];
        candidate.end_bus = entry[11];
        if (!all_zero(entry + 12u, 4u) || !window_valid(&candidate))
            return DUCK_PCI_ECAM_INVALID_WINDOW;
        for (prior = 0u; prior < index; ++prior) {
            if (windows_overlap(&windows[prior], &candidate))
                return DUCK_PCI_ECAM_INVALID_WINDOW;
        }
        windows[index] = candidate;
    }
    *window_count = entry_count;
    return DUCK_PCI_ECAM_OK;
}

duck_pci_ecam_status duck_pci_ecam_bind(
    duck_pci_ecam_mapping *mapping,
    const duck_pci_ecam_window *window,
    const volatile void *mapped_base,
    uint64_t mapped_bytes
)
{
    uint64_t bus_count;
    uint64_t required_bytes;
    uintptr_t virtual_address;
    if (mapping == NULL || window == NULL || mapped_base == NULL)
        return DUCK_PCI_ECAM_INVALID_ARGUMENT;
    if (!window_valid(window)) return DUCK_PCI_ECAM_INVALID_WINDOW;
    bus_count = (uint64_t)window->end_bus - (uint64_t)window->start_bus + 1u;
    required_bytes = bus_count * PCI_ECAM_BUS_BYTES;
    if (mapped_bytes < required_bytes) return DUCK_PCI_ECAM_MAPPING_TOO_SMALL;
    virtual_address = (uintptr_t)mapped_base;
    if ((virtual_address & (uintptr_t)3u) != 0u ||
        virtual_address > UINTPTR_MAX - (uintptr_t)required_bytes)
        return DUCK_PCI_ECAM_INVALID_ARGUMENT;
    mapping->virtual_base = (const volatile uint8_t *)mapped_base;
    mapping->mapped_bytes = mapped_bytes;
    mapping->window = *window;
    return DUCK_PCI_ECAM_OK;
}

int duck_pci_ecam_read32(
    void *context,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
)
{
    const duck_pci_ecam_mapping *mapping = (const duck_pci_ecam_mapping *)context;
    uint64_t relative_bus;
    uint64_t byte_offset;
    uintptr_t virtual_address;
    if (mapping == NULL || mapping->virtual_base == NULL || value == NULL ||
        device >= 32u || function >= 8u || offset > PCI_ECAM_REGISTER_LIMIT ||
        (offset & 3u) != 0u || bus < mapping->window.start_bus ||
        bus > mapping->window.end_bus) return 0;

    relative_bus = (uint64_t)bus - (uint64_t)mapping->window.start_bus;
    byte_offset = (relative_bus << 20u) |
        ((uint64_t)device << PCI_ECAM_DEVICE_SHIFT) |
        ((uint64_t)function << PCI_ECAM_FUNCTION_SHIFT) |
        (uint64_t)offset;
    if (byte_offset > mapping->mapped_bytes ||
        mapping->mapped_bytes - byte_offset < sizeof(uint32_t)) return 0;
    virtual_address = (uintptr_t)mapping->virtual_base;
    if (virtual_address > UINTPTR_MAX - (uintptr_t)byte_offset) return 0;
    virtual_address += (uintptr_t)byte_offset;
    if ((virtual_address & (uintptr_t)3u) != 0u) return 0;

    *value = *(const volatile uint32_t *)virtual_address;
    return 1;
}

const char *duck_pci_ecam_status_name(duck_pci_ecam_status status)
{
    switch (status) {
    case DUCK_PCI_ECAM_OK: return "ok";
    case DUCK_PCI_ECAM_INVALID_ARGUMENT: return "invalid argument";
    case DUCK_PCI_ECAM_INVALID_MCFG: return "invalid ACPI MCFG table";
    case DUCK_PCI_ECAM_CHECKSUM_ERROR: return "ACPI MCFG checksum mismatch";
    case DUCK_PCI_ECAM_INVALID_WINDOW: return "invalid or overlapping ECAM window";
    case DUCK_PCI_ECAM_CAPACITY_EXHAUSTED: return "ECAM window buffer capacity exhausted";
    case DUCK_PCI_ECAM_MAPPING_TOO_SMALL: return "mapped ECAM window is too small";
    default: return "unknown ECAM status";
    }
}
