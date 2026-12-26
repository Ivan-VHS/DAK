#include "duck_dma.h"

static int add_u64(uint64_t left, uint64_t right, uint64_t *out)
{
    if (out == NULL || left > UINT64_MAX - right) return 0;
    *out = left + right;
    return 1;
}

static int aligned(uint64_t value)
{
    return (value & (DUCK_DMA_PAGE_SIZE - 1u)) == 0u;
}

static duck_dma_mapping *find_mapping(duck_dma_domain *domain, uint64_t device_address)
{
    uint32_t index;
    for (index = 0u; index < domain->mapping_count; ++index) {
        duck_dma_mapping *mapping = &domain->mappings[index];
        if (mapping->active != 0u && mapping->iova == device_address) return mapping;
    }
    return NULL;
}

duck_dma_status duck_dma_domain_init(
    duck_dma_domain *domain, const duck_dma_ops *ops,
    uint64_t iova_base, uint64_t iova_length, int require_iommu
)
{
    uint8_t *bytes;
    size_t index;
    if (domain == NULL || iova_base == 0u || iova_length == 0u || !aligned(iova_base) ||
        !aligned(iova_length) || iova_base > UINT64_MAX - iova_length ||
        (require_iommu != 0 && require_iommu != 1)) return DUCK_DMA_INVALID_ARGUMENT;
    bytes = (uint8_t *)domain;
    for (index = 0u; index < sizeof(*domain); ++index) bytes[index] = 0u;
    if (ops != NULL) domain->ops = *ops;
    domain->iova_base = iova_base;
    domain->iova_length = iova_length;
    domain->next_iova = iova_base;
    domain->require_iommu = (uint8_t)require_iommu;
    domain->iommu_enabled = (uint8_t)(
        ops != NULL && ops->map != NULL && ops->unmap != NULL
    );
    return DUCK_DMA_OK;
}

duck_dma_status duck_dma_map(
    duck_dma_domain *domain, uint32_t device_id,
    uint64_t physical, uint64_t length, duck_dma_direction direction,
    uint64_t *device_address
)
{
    uint64_t adjusted, iova, end, aperture_end, physical_end;
    duck_dma_mapping *mapping;
    uint32_t slot_index;
    if (device_address != NULL) *device_address = 0u;
    if (domain == NULL || device_address == NULL || device_id == 0u ||
        physical == 0u || length == 0u || !aligned(physical) || !aligned(length) ||
        direction < DUCK_DMA_TO_DEVICE || direction > DUCK_DMA_BIDIRECTIONAL)
        return DUCK_DMA_INVALID_ARGUMENT;
    if (domain->require_iommu != 0u && domain->iommu_enabled == 0u)
        return DUCK_DMA_IOMMU_REQUIRED;
    for (slot_index = 0u; slot_index < domain->mapping_count; ++slot_index)
        if (domain->mappings[slot_index].active == 0u) break;
    if (slot_index == domain->mapping_count &&
        domain->mapping_count >= DUCK_DMA_MAX_MAPPINGS) return DUCK_DMA_CAPACITY;
    if (!add_u64(domain->iova_base, domain->iova_length, &aperture_end) ||
        !add_u64(physical, length, &physical_end))
        return DUCK_DMA_ADDRESS_EXHAUSTED;
    (void)physical_end;

    if (domain->iommu_enabled != 0u) {
        if (!add_u64(domain->next_iova, DUCK_DMA_PAGE_SIZE - 1u, &adjusted))
            return DUCK_DMA_ADDRESS_EXHAUSTED;
        iova = adjusted & ~(DUCK_DMA_PAGE_SIZE - 1u);
        if (!add_u64(iova, length, &end) || end > aperture_end)
            return DUCK_DMA_ADDRESS_EXHAUSTED;
        if (!domain->ops.map(domain->ops.context, physical, iova, length, direction))
            return DUCK_DMA_PROVIDER_ERROR;
    } else if (domain->require_iommu == 0u) {
        /* Identity DMA is permitted only when firmware policy provides a safe aperture. */
        iova = physical;
        if (!add_u64(iova, length, &end) ||
            iova < domain->iova_base || end > aperture_end) return DUCK_DMA_NO_PROVIDER;
    } else {
        return DUCK_DMA_NO_PROVIDER;
    }

    {
        uint32_t other;
        for (other = 0u; other < domain->mapping_count; ++other) {
            const duck_dma_mapping *existing = &domain->mappings[other];
            uint64_t existing_end;
            if (existing->active == 0u) continue;
            if (!add_u64(existing->iova, existing->length, &existing_end) ||
                (iova < existing_end && existing->iova < end)) {
                if (domain->iommu_enabled != 0u)
                    (void)domain->ops.unmap(domain->ops.context, iova, length);
                return DUCK_DMA_NO_PROVIDER;
            }
        }
    }

    mapping = &domain->mappings[slot_index];
    if (slot_index == domain->mapping_count) ++domain->mapping_count;
    mapping->physical = physical;
    mapping->iova = iova;
    mapping->length = length;
    mapping->device_id = device_id;
    mapping->direction = (uint8_t)direction;
    mapping->active = 1u;
    if (domain->iommu_enabled != 0u) domain->next_iova = end;
    *device_address = iova;
    return DUCK_DMA_OK;
}

duck_dma_status duck_dma_sync_for_device(duck_dma_domain *domain, uint64_t device_address)
{
    duck_dma_mapping *mapping;
    if (domain == NULL || device_address == 0u) return DUCK_DMA_INVALID_ARGUMENT;
    mapping = find_mapping(domain, device_address);
    if (mapping == NULL) return DUCK_DMA_NOT_FOUND;
    if (mapping->direction == DUCK_DMA_FROM_DEVICE) return DUCK_DMA_INVALID_ARGUMENT;
    if (domain->ops.sync_for_device == NULL) return DUCK_DMA_NO_PROVIDER;
    return domain->ops.sync_for_device(domain->ops.context, mapping->physical,
        mapping->length, (duck_dma_direction)mapping->direction) ? DUCK_DMA_OK : DUCK_DMA_PROVIDER_ERROR;
}

duck_dma_status duck_dma_sync_for_cpu(duck_dma_domain *domain, uint64_t device_address)
{
    duck_dma_mapping *mapping;
    if (domain == NULL || device_address == 0u) return DUCK_DMA_INVALID_ARGUMENT;
    mapping = find_mapping(domain, device_address);
    if (mapping == NULL) return DUCK_DMA_NOT_FOUND;
    if (mapping->direction == DUCK_DMA_TO_DEVICE) return DUCK_DMA_INVALID_ARGUMENT;
    if (domain->ops.sync_for_cpu == NULL) return DUCK_DMA_NO_PROVIDER;
    return domain->ops.sync_for_cpu(domain->ops.context, mapping->physical,
        mapping->length, (duck_dma_direction)mapping->direction) ? DUCK_DMA_OK : DUCK_DMA_PROVIDER_ERROR;
}

duck_dma_status duck_dma_unmap(duck_dma_domain *domain, uint64_t device_address)
{
    duck_dma_mapping *mapping;
    if (domain == NULL || device_address == 0u) return DUCK_DMA_INVALID_ARGUMENT;
    mapping = find_mapping(domain, device_address);
    if (mapping == NULL) return DUCK_DMA_NOT_FOUND;
    if (domain->iommu_enabled != 0u &&
        !domain->ops.unmap(domain->ops.context, mapping->iova, mapping->length))
        return DUCK_DMA_PROVIDER_ERROR;
    mapping->active = 0u;
    return DUCK_DMA_OK;
}
