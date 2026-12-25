#include "pci.h"

#define PCI_CONFIG_ADDRESS 0x0cf8u
#define PCI_CONFIG_DATA 0x0cfcu
#define DAK_PCI_ECAM_WINDOW_VIRTUAL UINT64_C(0xffffe00000000000)
#define DAK_PCI_ECAM_WINDOW_SIZE UINT64_C(0x00100000)
#define DAK_PCI_ECAM_PAGE_COUNT 256u

typedef struct dak_pci_x86_ecam_context {
    duckos_page_table_space *page_tables;
    uint64_t hhdm_offset;
    const dak_pci_ecam_allocation *allocations;
    size_t allocation_count;
    int current_bus;
    size_t current_allocation;
    uint64_t current_virtual_base;
    uint8_t current_uses_hhdm;
} dak_pci_x86_ecam_context;

static dak_pci_x86_ecam_context active_ecam;
static void unmap_current_bus(dak_pci_x86_ecam_context *context);
static int map_ecam_bus(dak_pci_x86_ecam_context *context,
                        size_t allocation_index, uint8_t bus);

static uint32_t config_address(
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset
) {
    return UINT32_C(0x80000000) |
        ((uint32_t)bus << 16u) |
        ((uint32_t)device << 11u) |
        ((uint32_t)function << 8u) |
        ((uint32_t)offset & UINT32_C(0xfc));
}

static int x86_64_read32(
    void *context,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
) {
    uint32_t address;
    uint32_t result;
    (void)context;
    if (value == NULL || device >= 32u || function >= 8u ||
        offset > 0xfcu || (offset & 3u) != 0u) return 0;

    address = config_address(bus, device, function, offset);
    __asm__ volatile ("outl %0, %1" : : "a"(address), "Nd"((uint16_t)PCI_CONFIG_ADDRESS));
    __asm__ volatile ("inl %1, %0" : "=a"(result) : "Nd"((uint16_t)PCI_CONFIG_DATA));
    *value = result;
    return 1;
}

static int x86_64_write32(
    void *context,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t value
) {
    uint32_t address;
    (void)context;
    if (device >= 32u || function >= 8u ||
        offset > 0xfcu || (offset & 3u) != 0u) return 0;
    address = config_address(bus, device, function, offset);
    __asm__ volatile ("outl %0, %1" : : "a"(address), "Nd"((uint16_t)PCI_CONFIG_ADDRESS));
    __asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"((uint16_t)PCI_CONFIG_DATA));
    return 1;
}

static int x86_64_ecam_write32(
    void *opaque,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t value
) {
    dak_pci_x86_ecam_context *context = (dak_pci_x86_ecam_context *)opaque;
    if (context == NULL || device >= 32u || function >= 8u ||
        offset > 0xffcu || (offset & 3u) != 0u) return 0;

    for (size_t index = 0u; index < context->allocation_count; ++index) {
        const dak_pci_ecam_allocation *allocation = &context->allocations[index];
        if (allocation->segment != 0u ||
            bus < allocation->start_bus || bus > allocation->end_bus) continue;
        if (map_ecam_bus(context, index, bus)) {
            const uint64_t address = context->current_virtual_base +
                ((uint64_t)device << 15u) +
                ((uint64_t)function << 12u) + (uint64_t)offset;
            *(volatile uint32_t *)(uintptr_t)address = value;
            return 1;
        }
        break;
    }

    unmap_current_bus(context);
    if (offset > 0xfcu) return 0;
    return x86_64_write32(NULL, bus, device, function, offset, value);
}

static void unmap_current_bus(dak_pci_x86_ecam_context *context) {
    if (context == NULL || context->page_tables == NULL ||
        context->current_bus < 0) return;
    if (context->current_uses_hhdm == 0u) {
        for (uint32_t page = 0u; page < DAK_PCI_ECAM_PAGE_COUNT; ++page) {
            const uint64_t address = DAK_PCI_ECAM_WINDOW_VIRTUAL +
                (uint64_t)page * DUCKOS_PAGE_TABLE_PAGE_SIZE;
            (void)duckos_page_table_unmap(context->page_tables, address);
        }
    }
    context->current_bus = -1;
    context->current_allocation = 0u;
    context->current_virtual_base = 0u;
    context->current_uses_hhdm = 0u;
}

static int map_ecam_bus(
    dak_pci_x86_ecam_context *context,
    size_t allocation_index,
    uint8_t bus
) {
    const dak_pci_ecam_allocation *allocation;
    uint64_t physical_bus_base;
    uint64_t hhdm_bus_base;
    uint64_t flags;
    uint32_t hhdm_mapped_pages = 0u;
    uint32_t mapped_pages = 0u;

    if (context == NULL || context->page_tables == NULL ||
        allocation_index >= context->allocation_count ||
        context->page_tables->supports_nx == 0u) return 0;

    if (context->current_bus == (int)bus &&
        context->current_allocation == allocation_index) return 1;

    unmap_current_bus(context);
    allocation = &context->allocations[allocation_index];

    if (bus < allocation->start_bus || bus > allocation->end_bus) return 0;
    {
        const uint64_t relative_bus =
            (uint64_t)bus - (uint64_t)allocation->start_bus;
        if (allocation->base > UINT64_MAX - (relative_bus << 20u)) return 0;
        physical_bus_base = allocation->base + (relative_bus << 20u);
    }
    if (physical_bus_base > UINT64_MAX - DAK_PCI_ECAM_WINDOW_SIZE) return 0;
    if (context->hhdm_offset >
        UINT64_MAX - (physical_bus_base + DAK_PCI_ECAM_WINDOW_SIZE -
                      DUCKOS_PAGE_TABLE_PAGE_SIZE)) return 0;
    hhdm_bus_base = context->hhdm_offset + physical_bus_base;

    flags = DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE |
        DUCKOS_PAGE_PCD | DUCKOS_PAGE_PWT | DUCKOS_PAGE_NX;

    /*
     * Limine may already have mapped firmware-reserved MMIO through HHDM.
     * Reuse that alias after changing its cache policy instead of creating
     * a second cache-inconsistent virtual alias.
     */
    for (uint32_t page = 0u; page < DAK_PCI_ECAM_PAGE_COUNT; ++page) {
        const uint64_t physical = physical_bus_base +
            (uint64_t)page * DUCKOS_PAGE_TABLE_PAGE_SIZE;
        const uint64_t hhdm_virtual = hhdm_bus_base +
            (uint64_t)page * DUCKOS_PAGE_TABLE_PAGE_SIZE;
        uint64_t translated = 0u;
        uint64_t effective_flags = 0u;
        const duckos_page_table_status status = duckos_page_table_translate(
            context->page_tables, hhdm_virtual, &translated, &effective_flags);

        if (status == DUCKOS_PAGE_TABLE_OK) {
            if (translated != physical) return 0;
            ++hhdm_mapped_pages;
        } else if (status != DUCKOS_PAGE_TABLE_NOT_MAPPED) {
            return 0;
        }
    }

    if (hhdm_mapped_pages == DAK_PCI_ECAM_PAGE_COUNT) {
        for (uint32_t page = 0u; page < DAK_PCI_ECAM_PAGE_COUNT; ++page) {
            const uint64_t address = hhdm_bus_base +
                (uint64_t)page * DUCKOS_PAGE_TABLE_PAGE_SIZE;
            if (duckos_page_table_protect(
                    context->page_tables, address, flags
                ) != DUCKOS_PAGE_TABLE_OK) {
                /* Any pages already protected remain safely uncached. */
                return 0;
            }
        }
        context->current_bus = (int)bus;
        context->current_allocation = allocation_index;
        context->current_virtual_base = hhdm_bus_base;
        context->current_uses_hhdm = 1u;
        return 1;
    }

    /* Partial HHDM coverage is ambiguous; do not build a mixed alias window. */
    if (hhdm_mapped_pages != 0u) return 0;

    for (uint32_t page = 0u; page < DAK_PCI_ECAM_PAGE_COUNT; ++page) {
        const uint64_t physical = physical_bus_base +
            (uint64_t)page * DUCKOS_PAGE_TABLE_PAGE_SIZE;
        const uint64_t virtual_address = DAK_PCI_ECAM_WINDOW_VIRTUAL +
            (uint64_t)page * DUCKOS_PAGE_TABLE_PAGE_SIZE;
        uint64_t translated = 0u;
        uint64_t effective_flags = 0u;
        const duckos_page_table_status window_status =
            duckos_page_table_translate(
                context->page_tables,
                virtual_address,
                &translated,
                &effective_flags
            );

        if (window_status != DUCKOS_PAGE_TABLE_NOT_MAPPED) break;
        if (duckos_page_table_map(
                context->page_tables, virtual_address, physical, flags
            ) != DUCKOS_PAGE_TABLE_OK) {
            break;
        }
        ++mapped_pages;
    }

    if (mapped_pages != DAK_PCI_ECAM_PAGE_COUNT) {
        for (uint32_t page = 0u; page < mapped_pages; ++page) {
            const uint64_t address = DAK_PCI_ECAM_WINDOW_VIRTUAL +
                (uint64_t)page * DUCKOS_PAGE_TABLE_PAGE_SIZE;
            (void)duckos_page_table_unmap(context->page_tables, address);
        }
        return 0;
    }

    context->current_bus = (int)bus;
    context->current_allocation = allocation_index;
    context->current_virtual_base = DAK_PCI_ECAM_WINDOW_VIRTUAL;
    context->current_uses_hhdm = 0u;
    return 1;
}

static int x86_64_ecam_read32(
    void *opaque,
    uint8_t bus,
    uint8_t device,
    uint8_t function,
    uint16_t offset,
    uint32_t *value
) {
    dak_pci_x86_ecam_context *context =
        (dak_pci_x86_ecam_context *)opaque;
    size_t index;

    if (context == NULL || value == NULL || device >= 32u ||
        function >= 8u || offset > 0xffcu || (offset & 3u) != 0u) {
        return 0;
    }

    for (index = 0u; index < context->allocation_count; ++index) {
        const dak_pci_ecam_allocation *allocation =
            &context->allocations[index];
        if (allocation->segment != 0u ||
            bus < allocation->start_bus || bus > allocation->end_bus) {
            continue;
        }
        if (map_ecam_bus(context, index, bus)) {
            const uint64_t address = context->current_virtual_base +
                ((uint64_t)device << 15u) +
                ((uint64_t)function << 12u) +
                (uint64_t)offset;
            *value = *(volatile const uint32_t *)(uintptr_t)address;
            return 1;
        }
        break;
    }

    /* Drop a previous temporary ECAM aperture before using the legacy path. */
    unmap_current_bus(context);
    /*
     * Mechanism #1 only exposes the conventional 256-byte config header.
     * An unavailable ECAM mapping must look like an absent extended
     * capability, not abort enumeration of the whole PCI segment.
     */
    if (offset > 0xfcu) {
        *value = UINT32_MAX;
        return 1;
    }
    /* The legacy mechanism is a compatibility fallback, never a write path. */
    return x86_64_read32(NULL, bus, device, function, offset, value);
}

void dak_pci_x86_64_config_ops(dak_pci_config_ops *ops) {
    if (ops == NULL) return;
    ops->context = NULL;
    ops->read32 = x86_64_read32;
    ops->config_space_size = DAK_PCI_CONFIG_SPACE_SIZE;
    ops->reserved = 0u;
    ops->write32 = x86_64_write32;
}

void dak_pci_x86_64_config_ops_with_ecam(
    dak_pci_config_ops *ops,
    duckos_page_table_space *page_tables,
    uint64_t hhdm_offset,
    const dak_pci_ecam_allocation *allocations,
    size_t allocation_count
) {
    size_t index;
    size_t usable = 0u;

    if (ops == NULL) return;
    if (page_tables == NULL || allocations == NULL ||
        allocation_count == 0u ||
        allocation_count > DAK_ACPI_MCFG_MAX_ALLOCATIONS ||
        page_tables->supports_nx == 0u) {
        dak_pci_x86_64_config_ops(ops);
        return;
    }
    for (index = 0u; index < allocation_count; ++index) {
        if (allocations[index].segment == 0u) ++usable;
    }
    if (usable == 0u) {
        dak_pci_x86_64_config_ops(ops);
        return;
    }

    active_ecam.page_tables = page_tables;
    active_ecam.hhdm_offset = hhdm_offset;
    active_ecam.allocations = allocations;
    active_ecam.allocation_count = allocation_count;
    active_ecam.current_bus = -1;
    active_ecam.current_allocation = 0u;

    ops->context = &active_ecam;
    ops->read32 = x86_64_ecam_read32;
    ops->config_space_size = DAK_PCI_EXTENDED_CONFIG_SPACE_SIZE;
    ops->reserved = 0u;
    ops->write32 = x86_64_ecam_write32;
}
