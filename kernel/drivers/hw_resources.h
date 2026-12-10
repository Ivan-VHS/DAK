#ifndef DAK_KERNEL_HW_RESOURCES_H
#define DAK_KERNEL_HW_RESOURCES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MMIO_MAX_MAPPINGS 64u
#define DAK_DMA_MAX_ALLOCATIONS 64u
#define DAK_IRQ_MAX_ROUTES 128u
#define DAK_HW_PAGE_SIZE 4096u

enum {
    DAK_MMIO_READ = 1u << 0,
    DAK_MMIO_WRITE = 1u << 1,
    DAK_MMIO_UNCACHED = 1u << 2,
    DAK_MMIO_WRITE_COMBINING = 1u << 3,
    DAK_MMIO_DEVICE = 1u << 4
};

enum {
    DAK_DMA_TO_DEVICE = 1u << 0,
    DAK_DMA_FROM_DEVICE = 1u << 1,
    DAK_DMA_BIDIRECTIONAL = DAK_DMA_TO_DEVICE | DAK_DMA_FROM_DEVICE
};

enum {
    DAK_IRQ_LEVEL_TRIGGERED = 1u << 0,
    DAK_IRQ_ACTIVE_LOW = 1u << 1
};

typedef enum dak_hw_resource_status {
    DAK_HW_RESOURCE_OK = 0,
    DAK_HW_RESOURCE_INVALID_ARGUMENT = -1,
    DAK_HW_RESOURCE_CAPACITY = -2,
    DAK_HW_RESOURCE_CONFLICT = -3,
    DAK_HW_RESOURCE_BACKEND_FAILURE = -4,
    DAK_HW_RESOURCE_NOT_FOUND = -5,
    DAK_HW_RESOURCE_UNSAFE = -6
} dak_hw_resource_status;

typedef void *(*dak_mmio_map_fn)(
    void *context, uint64_t physical, size_t length, uint32_t attributes);
typedef int (*dak_mmio_unmap_fn)(
    void *context, void *virtual_address, size_t length);

typedef struct dak_mmio_ops {
    void *context;
    dak_mmio_map_fn map;
    dak_mmio_unmap_fn unmap;
} dak_mmio_ops;

typedef struct dak_mmio_lease {
    uint64_t lease_id;
    uint64_t owner_id;
    uint64_t physical;
    size_t length;
    uint32_t attributes;
    void *virtual_address;
    uint8_t active;
} dak_mmio_lease;

typedef struct dak_mmio_manager {
    dak_mmio_ops ops;
    uint64_t next_lease_id;
    size_t count;
    dak_mmio_lease leases[DAK_MMIO_MAX_MAPPINGS];
} dak_mmio_manager;

void dak_mmio_manager_init(dak_mmio_manager *manager, const dak_mmio_ops *ops);
dak_hw_resource_status dak_mmio_map(
    dak_mmio_manager *manager,
    uint64_t owner_id,
    uint64_t physical,
    size_t length,
    uint32_t attributes,
    uint64_t *out_lease_id,
    volatile void **out_virtual_address
);
dak_hw_resource_status dak_mmio_unmap(
    dak_mmio_manager *manager, uint64_t owner_id, uint64_t lease_id
);

typedef void *(*dak_dma_alloc_pages_fn)(
    void *context, size_t length, size_t alignment, uint64_t *physical_address);
typedef void (*dak_dma_free_pages_fn)(
    void *context, void *virtual_address, uint64_t physical_address, size_t length);
typedef int (*dak_dma_map_iova_fn)(
    void *context, uint64_t physical_address, size_t length,
    uint32_t direction, uint64_t *device_address);
typedef int (*dak_dma_unmap_iova_fn)(
    void *context, uint64_t device_address, size_t length, uint32_t direction);

typedef struct dak_dma_ops {
    void *context;
    dak_dma_alloc_pages_fn allocate;
    dak_dma_free_pages_fn release;
    dak_dma_map_iova_fn map_iova;
    dak_dma_unmap_iova_fn unmap_iova;
} dak_dma_ops;

typedef struct dak_dma_allocation {
    uint64_t allocation_id;
    uint64_t owner_id;
    uint64_t physical_address;
    uint64_t device_address;
    size_t length;
    uint32_t direction;
    void *virtual_address;
    uint8_t active;
    uint8_t iommu_mapped;
} dak_dma_allocation;

typedef struct dak_dma_manager {
    dak_dma_ops ops;
    uint64_t next_allocation_id;
    size_t count;
    uint8_t iommu_ready;
    uint8_t identity_dma_allowed;
    dak_dma_allocation allocations[DAK_DMA_MAX_ALLOCATIONS];
} dak_dma_manager;

/*
 * DMA is denied unless an IOMMU mapping backend is active or the platform has
 * explicitly authorized identity DMA for a bounded device/physical mask.
 */
void dak_dma_manager_init(
    dak_dma_manager *manager,
    const dak_dma_ops *ops,
    int iommu_ready,
    int identity_dma_allowed
);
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
);
dak_hw_resource_status dak_dma_release(
    dak_dma_manager *manager, uint64_t owner_id, uint64_t allocation_id
);

typedef void (*dak_irq_handler_fn)(void *context);
/*
 * The platform route callback must install the new GSI->vector mapping in a
 * masked state. dak_irq_bind() calls mask() again defensively, and only
 * dak_irq_enable() may unmask the route for device delivery.
 */
typedef int (*dak_irq_route_fn)(
    void *context, uint32_t gsi, uint32_t flags, uint8_t *out_vector);
typedef int (*dak_irq_mask_fn)(void *context, uint8_t vector);
typedef int (*dak_irq_unmask_fn)(void *context, uint8_t vector);
typedef void (*dak_irq_eoi_fn)(void *context, uint8_t vector);
typedef void (*dak_irq_release_fn)(void *context, uint8_t vector);

typedef struct dak_irq_ops {
    void *context;
    dak_irq_route_fn route;
    dak_irq_mask_fn mask;
    dak_irq_unmask_fn unmask;
    dak_irq_eoi_fn eoi;
    dak_irq_release_fn release;
} dak_irq_ops;

typedef struct dak_irq_binding {
    uint64_t owner_id;
    uint32_t gsi;
    uint32_t flags;
    uint8_t vector;
    uint8_t active;
    uint8_t enabled;
    dak_irq_handler_fn handler;
    void *handler_context;
} dak_irq_binding;

typedef struct dak_irq_manager {
    dak_irq_ops ops;
    size_t count;
    dak_irq_binding bindings[DAK_IRQ_MAX_ROUTES];
} dak_irq_manager;

void dak_irq_manager_init(dak_irq_manager *manager, const dak_irq_ops *ops);
dak_hw_resource_status dak_irq_bind(
    dak_irq_manager *manager,
    uint64_t owner_id,
    uint32_t gsi,
    uint32_t flags,
    dak_irq_handler_fn handler,
    void *handler_context,
    uint8_t *out_vector
);
dak_hw_resource_status dak_irq_enable(
    dak_irq_manager *manager, uint64_t owner_id, uint8_t vector);
dak_hw_resource_status dak_irq_disable(
    dak_irq_manager *manager, uint64_t owner_id, uint8_t vector);
dak_hw_resource_status dak_irq_unbind(
    dak_irq_manager *manager, uint64_t owner_id, uint8_t vector);
int dak_irq_dispatch(dak_irq_manager *manager, uint8_t vector);

#ifdef __cplusplus
}
#endif

#endif
