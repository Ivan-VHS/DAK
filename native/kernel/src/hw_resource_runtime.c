#include "hw_resource_runtime.h"

#include "duckos/arch_x86_64.h"
#include "duckos/kernel.h"

#define DUCK_MMIO_PML4_FIRST 480u
#define DUCK_MMIO_PML4_LAST  510u
#define DUCK_MMIO_WINDOW_MASK (DUCK_NATIVE_MMIO_WINDOW_SIZE - 1u)

static void cpuid(
    uint32_t leaf, uint32_t subleaf,
    uint32_t *eax, uint32_t *ebx, uint32_t *ecx, uint32_t *edx)
{
    uint32_t a, b, c, d;
    __asm__ volatile ("cpuid"
        : "=a"(a), "=b"(b), "=c"(c), "=d"(d)
        : "a"(leaf), "c"(subleaf));
    if (eax != NULL) *eax = a;
    if (ebx != NULL) *ebx = b;
    if (ecx != NULL) *ecx = c;
    if (edx != NULL) *edx = d;
}

static uint64_t physical_address_mask(uint8_t bits)
{
    const uint64_t address_bits = (UINT64_C(1) << bits) - 1u;
    return address_bits & ~(uint64_t)(DUCKOS_PAGE_TABLE_PAGE_SIZE - 1u);
}

static void detect_cpu_address_features(
    uint8_t *physical_bits, uint8_t *supports_nx)
{
    uint32_t max_extended = 0u;
    uint32_t eax = 0u, edx = 0u;
    *physical_bits = 36u;
    *supports_nx = 0u;
    cpuid(UINT32_C(0x80000000), 0u, &max_extended, NULL, NULL, NULL);
    if (max_extended >= UINT32_C(0x80000001)) {
        cpuid(UINT32_C(0x80000001), 0u, NULL, NULL, NULL, &edx);
        *supports_nx = (edx & (UINT32_C(1) << 20u)) != 0u ? 1u : 0u;
    }
    if (max_extended >= UINT32_C(0x80000008)) {
        cpuid(UINT32_C(0x80000008), 0u, &eax, NULL, NULL, NULL);
        const uint8_t detected = (uint8_t)(eax & 0xffu);
        if (detected >= 32u && detected <= 52u) *physical_bits = detected;
    }
}

static uint64_t *map_physical_page(void *context, uint64_t physical)
{
    const duck_native_hw_resource_runtime *runtime =
        (const duck_native_hw_resource_runtime *)context;
    uint64_t virtual_address;
    if (runtime == NULL ||
        runtime->hhdm_offset > UINT64_MAX - physical) return NULL;
    virtual_address = runtime->hhdm_offset + physical;
    if (virtual_address > (uint64_t)UINTPTR_MAX ||
        (virtual_address & (DUCKOS_PAGE_TABLE_PAGE_SIZE - 1u)) != 0u)
        return NULL;
    return (uint64_t *)(uintptr_t)virtual_address;
}

static uint64_t allocate_page_table_page(void *context)
{
    duck_native_hw_resource_runtime *runtime =
        (duck_native_hw_resource_runtime *)context;
    void *virtual_address;
    uint64_t virtual_value;
    if (runtime == NULL) return 0u;
    virtual_address = duckos_alloc_page();
    if (virtual_address == NULL) return 0u;
    virtual_value = (uint64_t)(uintptr_t)virtual_address;
    if (virtual_value < runtime->hhdm_offset) {
        duckos_free_page(virtual_address);
        return 0u;
    }
    return virtual_value - runtime->hhdm_offset;
}

static void release_page_table_page(void *context, uint64_t physical)
{
    duck_native_hw_resource_runtime *runtime =
        (duck_native_hw_resource_runtime *)context;
    if (runtime == NULL || runtime->hhdm_offset > UINT64_MAX - physical)
        return;
    duckos_free_page((void *)(uintptr_t)(runtime->hhdm_offset + physical));
}

static void invalidate_virtual_address(void *context, uint64_t virtual_address)
{
    (void)context;
    duckos_invlpg(virtual_address);
}

static uint64_t pml4_window_base(uint32_t index)
{
    return UINT64_C(0xffff000000000000) | ((uint64_t)index << 39u);
}

static void *map_mmio(void *context, uint64_t physical, size_t length,
                      uint32_t attributes)
{
    duck_native_hw_resource_runtime *runtime =
        (duck_native_hw_resource_runtime *)context;
    size_t slot = DAK_MMIO_MAX_MAPPINGS;
    uint64_t virtual_base;
    uint64_t flags;
    size_t mapped_pages = 0u;

    if (runtime == NULL || runtime->page_tables_ready == 0u ||
        runtime->mmio_ready == 0u || length == 0u ||
        (physical & (DUCKOS_PAGE_TABLE_PAGE_SIZE - 1u)) != 0u ||
        (length & (DUCKOS_PAGE_TABLE_PAGE_SIZE - 1u)) != 0u ||
        length > DUCK_NATIVE_MMIO_WINDOW_SIZE ||
        (attributes & (DAK_MMIO_READ | DAK_MMIO_WRITE)) == 0u ||
        (attributes & DAK_MMIO_UNCACHED) == 0u ||
        (attributes & DAK_MMIO_WRITE_COMBINING) != 0u ||
        physical > UINT64_MAX - (uint64_t)length)
        return NULL;

    for (size_t i = 0u; i < DAK_MMIO_MAX_MAPPINGS; ++i) {
        if (runtime->windows[i].active == 0u) {
            slot = i;
            break;
        }
    }
    if (slot == DAK_MMIO_MAX_MAPPINGS) return NULL;

    if (slot > (UINT64_MAX - runtime->mmio_virtual_base) /
                   DUCK_NATIVE_MMIO_WINDOW_SIZE) return NULL;
    virtual_base = runtime->mmio_virtual_base +
        (uint64_t)slot * DUCK_NATIVE_MMIO_WINDOW_SIZE;
    flags = DUCKOS_PAGE_PRESENT | DUCKOS_PAGE_WRITABLE |
        DUCKOS_PAGE_PCD | DUCKOS_PAGE_PWT;
    if (runtime->supports_nx != 0u) flags |= DUCKOS_PAGE_NX;

    for (size_t offset = 0u; offset < length;
         offset += DUCKOS_PAGE_TABLE_PAGE_SIZE) {
        const duckos_page_table_status status = duckos_page_table_map(
            &runtime->page_tables,
            virtual_base + (uint64_t)offset,
            physical + (uint64_t)offset,
            flags);
        if (status != DUCKOS_PAGE_TABLE_OK) break;
        ++mapped_pages;
    }

    if (mapped_pages != length / DUCKOS_PAGE_TABLE_PAGE_SIZE) {
        for (size_t offset = 0u;
             offset < mapped_pages * DUCKOS_PAGE_TABLE_PAGE_SIZE;
             offset += DUCKOS_PAGE_TABLE_PAGE_SIZE) {
            (void)duckos_page_table_unmap(
                &runtime->page_tables, virtual_base + (uint64_t)offset);
        }
        return NULL;
    }

    runtime->windows[slot].physical = physical;
    runtime->windows[slot].length = length;
    runtime->windows[slot].virtual_address = (void *)(uintptr_t)virtual_base;
    runtime->windows[slot].active = 1u;
    return runtime->windows[slot].virtual_address;
}

static int unmap_mmio(void *context, void *virtual_address, size_t length)
{
    duck_native_hw_resource_runtime *runtime =
        (duck_native_hw_resource_runtime *)context;
    if (runtime == NULL || virtual_address == NULL || length == 0u)
        return 0;
    for (size_t i = 0u; i < DAK_MMIO_MAX_MAPPINGS; ++i) {
        duck_native_mmio_window *window = &runtime->windows[i];
        if (window->active == 0u ||
            window->virtual_address != virtual_address ||
            window->length != length) continue;

        for (size_t offset = 0u; offset < window->length;
             offset += DUCKOS_PAGE_TABLE_PAGE_SIZE) {
            if (duckos_page_table_unmap(
                    &runtime->page_tables,
                    (uint64_t)(uintptr_t)window->virtual_address +
                        (uint64_t)offset) != DUCKOS_PAGE_TABLE_OK)
                return 0;
        }
        window->active = 0u;
        window->virtual_address = NULL;
        window->physical = 0u;
        window->length = 0u;
        return 1;
    }
    return 0;
}

duck_native_hw_resource_init_status duck_native_hw_resources_init(
    duck_native_hw_resource_runtime *runtime,
    uint64_t hhdm_offset)
{
    duckos_page_table_ops page_ops;
    dak_mmio_ops mmio_ops;
    uint64_t root_physical;
    uint8_t physical_bits;
    uint8_t supports_nx;

    if (runtime == NULL || hhdm_offset == 0u)
        return DUCK_NATIVE_HW_RESOURCES_INVALID_ARGUMENT;

    for (size_t i = 0u; i < sizeof(*runtime); ++i)
        ((uint8_t *)runtime)[i] = 0u;
    runtime->hhdm_offset = hhdm_offset;
    detect_cpu_address_features(&physical_bits, &supports_nx);
    runtime->physical_address_bits = physical_bits;
    runtime->supports_nx = supports_nx;

    root_physical = duckos_read_cr3() &
        physical_address_mask(physical_bits);
    if (root_physical == 0u)
        return DUCK_NATIVE_HW_RESOURCES_PAGE_TABLE_UNAVAILABLE;

    page_ops.context = runtime;
    page_ops.allocate_page = allocate_page_table_page;
    page_ops.release_page = release_page_table_page;
    page_ops.map_page = map_physical_page;
    page_ops.invalidate_page = invalidate_virtual_address;

    runtime->page_tables.root_physical = root_physical;
    runtime->page_tables.physical_address_mask =
        physical_address_mask(physical_bits);
    runtime->page_tables.physical_address_bits = physical_bits;
    runtime->page_tables.supports_nx = supports_nx;
    runtime->page_tables.active = 1u;
    runtime->page_tables.reserved = 0u;
    runtime->page_tables.ops = page_ops;
    for (size_t i = 0u; i < DUCKOS_PAGE_TABLE_ENTRIES / 64u; ++i)
        runtime->page_tables.borrowed_root_entries[i] = 0u;
    runtime->page_tables_ready = 1u;

    for (uint32_t slot = DUCK_MMIO_PML4_FIRST;
         slot <= DUCK_MMIO_PML4_LAST; ++slot) {
        const uint64_t candidate = pml4_window_base(slot);
        if (duckos_page_table_root_slot_available(
                &runtime->page_tables, candidate)) {
            runtime->mmio_virtual_base = candidate;
            break;
        }
    }
    if (runtime->mmio_virtual_base == 0u) {
        runtime->page_tables_ready = 0u;
        return DUCK_NATIVE_HW_RESOURCES_NO_VIRTUAL_WINDOW;
    }

    mmio_ops.context = runtime;
    mmio_ops.map = map_mmio;
    mmio_ops.unmap = unmap_mmio;
    dak_mmio_manager_init(&runtime->mmio, &mmio_ops);

    /* No IOMMU/DMA remapping is present yet: all DMA allocations are denied. */
    dak_dma_manager_init(&runtime->dma, NULL, 0, 0);
    /* APIC/IOAPIC programming is not enabled by ACPI table inspection alone. */
    dak_irq_manager_init(&runtime->irq, NULL);

    runtime->mmio_ready = 1u;
    return DUCK_NATIVE_HW_RESOURCES_OK;
}
