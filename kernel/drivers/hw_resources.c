#include "hw_resources.h"

static int add_u64(uint64_t left, uint64_t right, uint64_t *out) {
    if (out == NULL || left > UINT64_MAX - right) return 0;
    *out = left + right;
    return 1;
}

static int range_overlaps(
    uint64_t a, size_t a_length, uint64_t b, size_t b_length
) {
    uint64_t a_end;
    uint64_t b_end;
    if (!add_u64(a, (uint64_t)a_length, &a_end) ||
        !add_u64(b, (uint64_t)b_length, &b_end)) return 1;
    return a < b_end && b < a_end;
}

static int power_of_two(size_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static void bytes_zero(void *pointer, size_t length) {
    volatile unsigned char *bytes = (volatile unsigned char *)pointer;
    size_t index;
    for (index = 0u; index < length; ++index) bytes[index] = 0u;
}

void dak_mmio_manager_init(dak_mmio_manager *manager, const dak_mmio_ops *ops) {
    if (manager == NULL) return;
    manager->next_lease_id = 1u;
    manager->count = 0u;
    manager->ops.context = ops != NULL ? ops->context : NULL;
    manager->ops.map = ops != NULL ? ops->map : NULL;
    manager->ops.unmap = ops != NULL ? ops->unmap : NULL;
    for (size_t index = 0u; index < DAK_MMIO_MAX_MAPPINGS; ++index) {
        manager->leases[index].active = 0u;
        manager->leases[index].lease_id = 0u;
    }
}

dak_hw_resource_status dak_mmio_map(
    dak_mmio_manager *manager,
    uint64_t owner_id,
    uint64_t physical,
    size_t length,
    uint32_t attributes,
    uint64_t *out_lease_id,
    volatile void **out_virtual_address
) {
    uint64_t physical_end;
    size_t slot = DAK_MMIO_MAX_MAPPINGS;
    void *virtual_address;

    if (manager == NULL || owner_id == 0u || length == 0u ||
        out_lease_id == NULL || out_virtual_address == NULL ||
        manager->ops.map == NULL || manager->ops.unmap == NULL ||
        (physical & (DAK_HW_PAGE_SIZE - 1u)) != 0u ||
        (length & (DAK_HW_PAGE_SIZE - 1u)) != 0u ||
        (attributes & (DAK_MMIO_READ | DAK_MMIO_WRITE)) == 0u ||
        (attributes & ~(DAK_MMIO_READ | DAK_MMIO_WRITE |
                        DAK_MMIO_UNCACHED | DAK_MMIO_WRITE_COMBINING |
                        DAK_MMIO_DEVICE)) != 0u ||
        ((attributes & DAK_MMIO_UNCACHED) != 0u &&
         (attributes & DAK_MMIO_WRITE_COMBINING) != 0u) ||
        !add_u64(physical, (uint64_t)length, &physical_end)) {
        return DAK_HW_RESOURCE_INVALID_ARGUMENT;
    }
    (void)physical_end;

    for (size_t index = 0u; index < DAK_MMIO_MAX_MAPPINGS; ++index) {
        const dak_mmio_lease *lease = &manager->leases[index];
        if (lease->active == 0u) {
            if (slot == DAK_MMIO_MAX_MAPPINGS) slot = index;
            continue;
        }
        if (range_overlaps(physical, length, lease->physical, lease->length)) {
            return DAK_HW_RESOURCE_CONFLICT;
        }
    }
    if (slot == DAK_MMIO_MAX_MAPPINGS ||
        manager->count >= DAK_MMIO_MAX_MAPPINGS ||
        manager->next_lease_id == 0u ||
        manager->next_lease_id == UINT64_MAX) {
        return DAK_HW_RESOURCE_CAPACITY;
    }

    virtual_address = manager->ops.map(
        manager->ops.context, physical, length, attributes);
    if (virtual_address == NULL) return DAK_HW_RESOURCE_BACKEND_FAILURE;

    manager->leases[slot].lease_id = manager->next_lease_id++;
    manager->leases[slot].owner_id = owner_id;
    manager->leases[slot].physical = physical;
    manager->leases[slot].length = length;
    manager->leases[slot].attributes = attributes;
    manager->leases[slot].virtual_address = virtual_address;
    manager->leases[slot].active = 1u;
    ++manager->count;

    *out_lease_id = manager->leases[slot].lease_id;
    *out_virtual_address = (volatile void *)virtual_address;
    return DAK_HW_RESOURCE_OK;
}

dak_hw_resource_status dak_mmio_unmap(
    dak_mmio_manager *manager, uint64_t owner_id, uint64_t lease_id
) {
    if (manager == NULL || owner_id == 0u || lease_id == 0u) {
        return DAK_HW_RESOURCE_INVALID_ARGUMENT;
    }
    for (size_t index = 0u; index < DAK_MMIO_MAX_MAPPINGS; ++index) {
        dak_mmio_lease *lease = &manager->leases[index];
        if (lease->active == 0u || lease->lease_id != lease_id) continue;
        if (lease->owner_id != owner_id) return DAK_HW_RESOURCE_UNSAFE;
        if (!manager->ops.unmap(
                manager->ops.context, lease->virtual_address, lease->length)) {
            return DAK_HW_RESOURCE_BACKEND_FAILURE;
        }
        lease->active = 0u;
        lease->virtual_address = NULL;
        --manager->count;
        return DAK_HW_RESOURCE_OK;
    }
    return DAK_HW_RESOURCE_NOT_FOUND;
}

void dak_dma_manager_init(
    dak_dma_manager *manager,
    const dak_dma_ops *ops,
    int iommu_ready,
    int identity_dma_allowed
) {
    if (manager == NULL) return;
    manager->ops.context = ops != NULL ? ops->context : NULL;
    manager->ops.allocate = ops != NULL ? ops->allocate : NULL;
    manager->ops.release = ops != NULL ? ops->release : NULL;
    manager->ops.map_iova = ops != NULL ? ops->map_iova : NULL;
    manager->ops.unmap_iova = ops != NULL ? ops->unmap_iova : NULL;
    manager->next_allocation_id = 1u;
    manager->count = 0u;
    manager->iommu_ready = iommu_ready != 0 ? 1u : 0u;
    manager->identity_dma_allowed = identity_dma_allowed != 0 ? 1u : 0u;
    for (size_t index = 0u; index < DAK_DMA_MAX_ALLOCATIONS; ++index) {
        manager->allocations[index].active = 0u;
        manager->allocations[index].allocation_id = 0u;
    }
}

static int address_fits_bits(uint64_t address, size_t length, uint8_t bits) {
    uint64_t end;
    if (bits == 0u || bits > 64u ||
        !add_u64(address, (uint64_t)length - 1u, &end)) return 0;
    if (bits == 64u) return 1;
    return end < (UINT64_C(1) << bits);
}

dak_hw_resource_status dak_dma_allocate(
    dak_dma_manager *manager,
    uint64_t owner_id,
    size_t length,
    size_t alignment,
    uint8_t device_address_bits,
    uint32_t direction,
    uint64_t *out_allocation_id,
    void **out_virtual_address,
    uint64_t *out_device_address
) {
    size_t slot = DAK_DMA_MAX_ALLOCATIONS;
    uint64_t physical_address = 0u;
    uint64_t device_address = 0u;
    void *virtual_address;

    if (manager == NULL || owner_id == 0u || length == 0u ||
        out_allocation_id == NULL || out_virtual_address == NULL ||
        out_device_address == NULL || !power_of_two(alignment) ||
        alignment < DAK_HW_PAGE_SIZE ||
        device_address_bits < 20u || device_address_bits > 64u ||
        (direction != DAK_DMA_TO_DEVICE &&
         direction != DAK_DMA_FROM_DEVICE &&
         direction != DAK_DMA_BIDIRECTIONAL) ||
        manager->ops.allocate == NULL || manager->ops.release == NULL) {
        return DAK_HW_RESOURCE_INVALID_ARGUMENT;
    }
    if (manager->iommu_ready == 0u && manager->identity_dma_allowed == 0u) {
        return DAK_HW_RESOURCE_UNSAFE;
    }
    if (manager->iommu_ready != 0u &&
        (manager->ops.map_iova == NULL || manager->ops.unmap_iova == NULL)) {
        return DAK_HW_RESOURCE_UNSAFE;
    }

    for (size_t index = 0u; index < DAK_DMA_MAX_ALLOCATIONS; ++index) {
        if (manager->allocations[index].active == 0u) {
            slot = index;
            break;
        }
    }
    if (slot == DAK_DMA_MAX_ALLOCATIONS ||
        manager->count >= DAK_DMA_MAX_ALLOCATIONS ||
        manager->next_allocation_id == 0u ||
        manager->next_allocation_id == UINT64_MAX) {
        return DAK_HW_RESOURCE_CAPACITY;
    }

    virtual_address = manager->ops.allocate(
        manager->ops.context, length, alignment, &physical_address);
    if (virtual_address == NULL) return DAK_HW_RESOURCE_BACKEND_FAILURE;
    if ((physical_address & (alignment - 1u)) != 0u ||
        ((uintptr_t)virtual_address & (uintptr_t)(alignment - 1u)) != 0u) {
        manager->ops.release(
            manager->ops.context, virtual_address, physical_address, length);
        return DAK_HW_RESOURCE_BACKEND_FAILURE;
    }

    if (manager->iommu_ready != 0u) {
        if (!manager->ops.map_iova(
                manager->ops.context, physical_address, length,
                direction, &device_address) ||
            !address_fits_bits(device_address, length, device_address_bits)) {
            if (device_address != 0u) {
                manager->ops.unmap_iova(
                    manager->ops.context, device_address, length, direction);
            }
            manager->ops.release(
                manager->ops.context, virtual_address, physical_address, length);
            return DAK_HW_RESOURCE_BACKEND_FAILURE;
        }
    } else {
        device_address = physical_address;
        if (!address_fits_bits(device_address, length, device_address_bits)) {
            manager->ops.release(
                manager->ops.context, virtual_address, physical_address, length);
            return DAK_HW_RESOURCE_UNSAFE;
        }
    }

    bytes_zero(virtual_address, length);
    manager->allocations[slot].allocation_id = manager->next_allocation_id++;
    manager->allocations[slot].owner_id = owner_id;
    manager->allocations[slot].physical_address = physical_address;
    manager->allocations[slot].device_address = device_address;
    manager->allocations[slot].length = length;
    manager->allocations[slot].direction = direction;
    manager->allocations[slot].virtual_address = virtual_address;
    manager->allocations[slot].active = 1u;
    manager->allocations[slot].iommu_mapped = manager->iommu_ready;
    ++manager->count;

    *out_allocation_id = manager->allocations[slot].allocation_id;
    *out_virtual_address = virtual_address;
    *out_device_address = device_address;
    return DAK_HW_RESOURCE_OK;
}

dak_hw_resource_status dak_dma_release(
    dak_dma_manager *manager, uint64_t owner_id, uint64_t allocation_id
) {
    if (manager == NULL || owner_id == 0u || allocation_id == 0u) {
        return DAK_HW_RESOURCE_INVALID_ARGUMENT;
    }
    for (size_t index = 0u; index < DAK_DMA_MAX_ALLOCATIONS; ++index) {
        dak_dma_allocation *allocation = &manager->allocations[index];
        if (allocation->active == 0u ||
            allocation->allocation_id != allocation_id) continue;
        if (allocation->owner_id != owner_id) return DAK_HW_RESOURCE_UNSAFE;
        if (allocation->iommu_mapped != 0u) {
            if (!manager->ops.unmap_iova(
                    manager->ops.context,
                    allocation->device_address,
                    allocation->length,
                    allocation->direction
                )) {
                return DAK_HW_RESOURCE_BACKEND_FAILURE;
            }
        }
        bytes_zero(allocation->virtual_address, allocation->length);
        manager->ops.release(
            manager->ops.context,
            allocation->virtual_address,
            allocation->physical_address,
            allocation->length
        );
        allocation->active = 0u;
        allocation->virtual_address = NULL;
        --manager->count;
        return DAK_HW_RESOURCE_OK;
    }
    return DAK_HW_RESOURCE_NOT_FOUND;
}

void dak_irq_manager_init(dak_irq_manager *manager, const dak_irq_ops *ops) {
    if (manager == NULL) return;
    manager->ops.context = ops != NULL ? ops->context : NULL;
    manager->ops.route = ops != NULL ? ops->route : NULL;
    manager->ops.mask = ops != NULL ? ops->mask : NULL;
    manager->ops.unmask = ops != NULL ? ops->unmask : NULL;
    manager->ops.eoi = ops != NULL ? ops->eoi : NULL;
    manager->ops.release = ops != NULL ? ops->release : NULL;
    manager->count = 0u;
    for (size_t index = 0u; index < DAK_IRQ_MAX_ROUTES; ++index) {
        manager->bindings[index].active = 0u;
        manager->bindings[index].enabled = 0u;
        manager->bindings[index].handler = NULL;
    }
}

dak_hw_resource_status dak_irq_bind(
    dak_irq_manager *manager,
    uint64_t owner_id,
    uint32_t gsi,
    uint32_t flags,
    dak_irq_handler_fn handler,
    void *handler_context,
    uint8_t *out_vector
) {
    size_t slot = DAK_IRQ_MAX_ROUTES;
    uint8_t vector = 0u;

    if (manager == NULL || owner_id == 0u || handler == NULL ||
        out_vector == NULL || manager->ops.route == NULL ||
        manager->ops.mask == NULL || manager->ops.unmask == NULL ||
        manager->ops.eoi == NULL || manager->ops.release == NULL ||
        (flags & ~(DAK_IRQ_LEVEL_TRIGGERED | DAK_IRQ_ACTIVE_LOW)) != 0u) {
        return DAK_HW_RESOURCE_INVALID_ARGUMENT;
    }
    for (size_t index = 0u; index < DAK_IRQ_MAX_ROUTES; ++index) {
        if (manager->bindings[index].active == 0u) {
            if (slot == DAK_IRQ_MAX_ROUTES) slot = index;
            continue;
        }
        if (manager->bindings[index].gsi == gsi) {
            return DAK_HW_RESOURCE_CONFLICT;
        }
    }
    if (slot == DAK_IRQ_MAX_ROUTES ||
        manager->count >= DAK_IRQ_MAX_ROUTES) return DAK_HW_RESOURCE_CAPACITY;

    if (!manager->ops.route(manager->ops.context, gsi, flags, &vector)) {
        return DAK_HW_RESOURCE_BACKEND_FAILURE;
    }
    if (vector < 32u) {
        manager->ops.release(manager->ops.context, vector);
        return DAK_HW_RESOURCE_BACKEND_FAILURE;
    }
    for (size_t index = 0u; index < DAK_IRQ_MAX_ROUTES; ++index) {
        if (manager->bindings[index].active != 0u &&
            manager->bindings[index].vector == vector) {
            manager->ops.release(manager->ops.context, vector);
            return DAK_HW_RESOURCE_CONFLICT;
        }
    }
    if (!manager->ops.mask(manager->ops.context, vector)) {
        manager->ops.release(manager->ops.context, vector);
        return DAK_HW_RESOURCE_BACKEND_FAILURE;
    }

    manager->bindings[slot].owner_id = owner_id;
    manager->bindings[slot].gsi = gsi;
    manager->bindings[slot].flags = flags;
    manager->bindings[slot].vector = vector;
    manager->bindings[slot].active = 1u;
    manager->bindings[slot].enabled = 0u;
    manager->bindings[slot].handler = handler;
    manager->bindings[slot].handler_context = handler_context;
    ++manager->count;
    *out_vector = vector;
    return DAK_HW_RESOURCE_OK;
}

static dak_irq_binding *find_irq(
    dak_irq_manager *manager, uint64_t owner_id, uint8_t vector
) {
    if (manager == NULL) return NULL;
    for (size_t index = 0u; index < DAK_IRQ_MAX_ROUTES; ++index) {
        dak_irq_binding *binding = &manager->bindings[index];
        if (binding->active != 0u && binding->owner_id == owner_id &&
            binding->vector == vector) return binding;
    }
    return NULL;
}

dak_hw_resource_status dak_irq_enable(
    dak_irq_manager *manager, uint64_t owner_id, uint8_t vector
) {
    dak_irq_binding *binding = find_irq(manager, owner_id, vector);
    if (binding == NULL) return DAK_HW_RESOURCE_NOT_FOUND;
    if (binding->enabled != 0u) return DAK_HW_RESOURCE_OK;
    if (!manager->ops.unmask(manager->ops.context, vector)) {
        return DAK_HW_RESOURCE_BACKEND_FAILURE;
    }
    binding->enabled = 1u;
    return DAK_HW_RESOURCE_OK;
}

dak_hw_resource_status dak_irq_disable(
    dak_irq_manager *manager, uint64_t owner_id, uint8_t vector
) {
    dak_irq_binding *binding = find_irq(manager, owner_id, vector);
    if (binding == NULL) return DAK_HW_RESOURCE_NOT_FOUND;
    if (binding->enabled == 0u) return DAK_HW_RESOURCE_OK;
    if (!manager->ops.mask(manager->ops.context, vector)) {
        return DAK_HW_RESOURCE_BACKEND_FAILURE;
    }
    binding->enabled = 0u;
    return DAK_HW_RESOURCE_OK;
}

dak_hw_resource_status dak_irq_unbind(
    dak_irq_manager *manager, uint64_t owner_id, uint8_t vector
) {
    dak_irq_binding *binding = find_irq(manager, owner_id, vector);
    if (binding == NULL) return DAK_HW_RESOURCE_NOT_FOUND;
    if (binding->enabled != 0u &&
        !manager->ops.mask(manager->ops.context, vector)) {
        return DAK_HW_RESOURCE_BACKEND_FAILURE;
    }
    manager->ops.release(manager->ops.context, vector);
    binding->active = 0u;
    binding->enabled = 0u;
    binding->handler = NULL;
    binding->handler_context = NULL;
    --manager->count;
    return DAK_HW_RESOURCE_OK;
}

int dak_irq_dispatch(dak_irq_manager *manager, uint8_t vector) {
    if (manager == NULL) return 0;
    for (size_t index = 0u; index < DAK_IRQ_MAX_ROUTES; ++index) {
        dak_irq_binding *binding = &manager->bindings[index];
        if (binding->active == 0u || binding->enabled == 0u ||
            binding->vector != vector || binding->handler == NULL) continue;
        binding->handler(binding->handler_context);
        manager->ops.eoi(manager->ops.context, vector);
        return 1;
    }
    return 0;
}
