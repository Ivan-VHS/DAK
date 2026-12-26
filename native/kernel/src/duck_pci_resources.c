#include "duck_pci_resources.h"

static int is_power_of_two(uint64_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int add_u64(uint64_t a, uint64_t b, uint64_t *out)
{
    if (out == NULL || a > UINT64_MAX - b) return 0;
    *out = a + b;
    return 1;
}

static int ranges_overlap(uint64_t a, uint64_t a_len, uint64_t b, uint64_t b_len)
{
    uint64_t a_end, b_end;
    if (!add_u64(a, a_len, &a_end) || !add_u64(b, b_len, &b_end)) return 1;
    return a < b_end && b < a_end;
}

void duck_pci_resource_manager_init(duck_pci_resource_manager *manager)
{
    uint8_t *bytes;
    size_t index;
    if (manager == NULL) return;
    bytes = (uint8_t *)manager;
    for (index = 0u; index < sizeof(*manager); ++index) bytes[index] = 0u;
    manager->next_lease_id = 1u;
}

duck_pci_resource_status duck_pci_resource_add_window(
    duck_pci_resource_manager *manager,
    duck_pci_resource_kind kind,
    uint64_t base,
    uint64_t length
)
{
    uint64_t end;
    uint32_t index;
    if (manager == NULL || length == 0u ||
        kind < DUCK_PCI_RESOURCE_IO || kind > DUCK_PCI_RESOURCE_MMIO64 ||
        !add_u64(base, length, &end)) return DUCK_PCI_RESOURCE_INVALID_ARGUMENT;
    if (manager->window_count >= DUCK_PCI_RESOURCE_MAX_WINDOWS)
        return DUCK_PCI_RESOURCE_CAPACITY;
    for (index = 0u; index < manager->window_count; ++index) {
        const duck_pci_resource_window *window = &manager->windows[index];
        if (window->kind == kind && ranges_overlap(base, length, window->base, window->length))
            return DUCK_PCI_RESOURCE_OVERLAP;
    }
    manager->windows[manager->window_count].base = base;
    manager->windows[manager->window_count].length = length;
    manager->windows[manager->window_count].cursor = base;
    manager->windows[manager->window_count].kind = kind;
    ++manager->window_count;
    return DUCK_PCI_RESOURCE_OK;
}

duck_pci_resource_status duck_pci_resource_allocate(
    duck_pci_resource_manager *manager,
    duck_pci_resource_kind kind,
    uint64_t length,
    uint64_t alignment,
    uint32_t owner_id,
    uint64_t *lease_id,
    uint64_t *base
)
{
    uint32_t window_index;
    if (lease_id != NULL) *lease_id = 0u;
    if (base != NULL) *base = 0u;
    if (manager == NULL || lease_id == NULL || base == NULL || owner_id == 0u ||
        length == 0u || !is_power_of_two(alignment) ||
        kind < DUCK_PCI_RESOURCE_IO || kind > DUCK_PCI_RESOURCE_MMIO64)
        return DUCK_PCI_RESOURCE_INVALID_ARGUMENT;
    if (manager->next_lease_id == UINT64_MAX) return DUCK_PCI_RESOURCE_CAPACITY;

    for (window_index = 0u; window_index < manager->window_count; ++window_index) {
        duck_pci_resource_window *window = &manager->windows[window_index];
        uint64_t window_end;
        uint64_t candidate;
        uint32_t attempts;
        if (window->kind != kind ||
            !add_u64(window->base, window->length, &window_end)) continue;
        candidate = window->base;
        for (attempts = 0u; attempts <= manager->lease_count; ++attempts) {
            uint64_t adjusted, end;
            uint32_t lease_index, slot_index;
            int collision = 0;
            if (!add_u64(candidate, alignment - 1u, &adjusted)) break;
            candidate = adjusted & ~(alignment - 1u);
            if (!add_u64(candidate, length, &end) || end > window_end) break;
            for (lease_index = 0u; lease_index < manager->lease_count; ++lease_index) {
                const duck_pci_resource_lease *lease = &manager->leases[lease_index];
                uint64_t lease_end;
                if (lease->active == 0u || lease->window_index != window_index) continue;
                if (!add_u64(lease->base, lease->length, &lease_end)) {
                    collision = 1;
                    break;
                }
                if (candidate < lease_end && lease->base < end) {
                    candidate = lease_end;
                    collision = 1;
                    break;
                }
            }
            if (collision != 0) continue;

            for (slot_index = 0u; slot_index < manager->lease_count; ++slot_index)
                if (manager->leases[slot_index].active == 0u) break;
            if (slot_index == manager->lease_count) {
                if (manager->lease_count >= DUCK_PCI_RESOURCE_MAX_LEASES)
                    return DUCK_PCI_RESOURCE_CAPACITY;
                ++manager->lease_count;
            }
            manager->leases[slot_index].lease_id = manager->next_lease_id;
            manager->leases[slot_index].base = candidate;
            manager->leases[slot_index].length = length;
            manager->leases[slot_index].owner_id = owner_id;
            manager->leases[slot_index].window_index = (uint16_t)window_index;
            manager->leases[slot_index].active = 1u;
            *lease_id = manager->next_lease_id++;
            *base = candidate;
            if (end > window->cursor) window->cursor = end;
            return DUCK_PCI_RESOURCE_OK;
        }
    }
    return DUCK_PCI_RESOURCE_EXHAUSTED;
}

duck_pci_resource_status duck_pci_resource_release(
    duck_pci_resource_manager *manager,
    uint64_t lease_id,
    uint32_t owner_id
)
{
    uint32_t index;
    if (manager == NULL || lease_id == 0u || owner_id == 0u)
        return DUCK_PCI_RESOURCE_INVALID_ARGUMENT;
    for (index = 0u; index < manager->lease_count; ++index) {
        duck_pci_resource_lease *lease = &manager->leases[index];
        if (lease->active == 0u || lease->lease_id != lease_id) continue;
        if (lease->owner_id != owner_id) return DUCK_PCI_RESOURCE_NOT_FOUND;
        lease->active = 0u;
        return DUCK_PCI_RESOURCE_OK;
    }
    return DUCK_PCI_RESOURCE_NOT_FOUND;
}
