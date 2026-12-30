#ifndef DUCK_DMA_H
#define DUCK_DMA_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_DMA_PAGE_SIZE UINT64_C(4096)
#define DUCK_DMA_MAX_MAPPINGS 128u

typedef enum duck_dma_direction {
    DUCK_DMA_TO_DEVICE = 1,
    DUCK_DMA_FROM_DEVICE = 2,
    DUCK_DMA_BIDIRECTIONAL = 3
} duck_dma_direction;

typedef struct duck_dma_ops {
    void *context;
    int (*map)(void *context, uint64_t physical, uint64_t iova,
               uint64_t length, duck_dma_direction direction);
    int (*unmap)(void *context, uint64_t iova, uint64_t length);
    int (*sync_for_device)(void *context, uint64_t physical,
                           uint64_t length, duck_dma_direction direction);
    int (*sync_for_cpu)(void *context, uint64_t physical,
                        uint64_t length, duck_dma_direction direction);
} duck_dma_ops;

typedef struct duck_dma_mapping {
    uint64_t physical;
    uint64_t iova;
    uint64_t length;
    uint32_t device_id;
    uint8_t direction;
    uint8_t active;
    uint16_t reserved;
} duck_dma_mapping;

typedef struct duck_dma_domain {
    duck_dma_ops ops;
    uint64_t iova_base;
    uint64_t iova_length;
    uint64_t next_iova;
    uint32_t mapping_count;
    uint8_t iommu_enabled;
    uint8_t require_iommu;
    uint16_t reserved;
    duck_dma_mapping mappings[DUCK_DMA_MAX_MAPPINGS];
} duck_dma_domain;

typedef enum duck_dma_status {
    DUCK_DMA_OK = 0,
    DUCK_DMA_INVALID_ARGUMENT = 1,
    DUCK_DMA_IOMMU_REQUIRED = 2,
    DUCK_DMA_NO_PROVIDER = 3,
    DUCK_DMA_CAPACITY = 4,
    DUCK_DMA_ADDRESS_EXHAUSTED = 5,
    DUCK_DMA_PROVIDER_ERROR = 6,
    DUCK_DMA_NOT_FOUND = 7
} duck_dma_status;

/* IOMMU-required domains fail closed until a real translation provider is supplied. */
duck_dma_status duck_dma_domain_init(
    duck_dma_domain *domain, const duck_dma_ops *ops,
    uint64_t iova_base, uint64_t iova_length, int require_iommu
);
duck_dma_status duck_dma_map(
    duck_dma_domain *domain, uint32_t device_id,
    uint64_t physical, uint64_t length, duck_dma_direction direction,
    uint64_t *device_address
);
duck_dma_status duck_dma_sync_for_device(duck_dma_domain *domain, uint64_t device_address);
duck_dma_status duck_dma_sync_for_cpu(duck_dma_domain *domain, uint64_t device_address);
duck_dma_status duck_dma_unmap(duck_dma_domain *domain, uint64_t device_address);

#ifdef __cplusplus
}
#endif

#endif
