#define _POSIX_C_SOURCE 200112L
#include "hw_resources.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _MSC_VER
#include <malloc.h>
#endif

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

typedef struct fake_platform {
    unsigned maps;
    unsigned unmaps;
    unsigned dma_allocs;
    unsigned dma_frees;
    unsigned iommu_maps;
    unsigned iommu_unmaps;
    unsigned irq_routes;
    unsigned irq_masks;
    unsigned irq_unmasks;
    unsigned irq_eois;
    unsigned irq_releases;
    uint8_t next_vector;
} fake_platform;

static void *fake_mmio_map(void *context, uint64_t physical, size_t length,
                           uint32_t attributes) {
    fake_platform *fake = (fake_platform *)context;
    (void)physical; (void)length; (void)attributes;
    ++fake->maps;
    return malloc(length);
}
static int fake_mmio_unmap(void *context, void *address, size_t length) {
    fake_platform *fake = (fake_platform *)context;
    (void)length;
    ++fake->unmaps;
    free(address);
    return 1;
}
static void *fake_dma_allocate(void *context, size_t length, size_t alignment,
                               uint64_t *physical) {
    fake_platform *fake = (fake_platform *)context;
    void *memory = NULL;
    ++fake->dma_allocs;
#ifdef _MSC_VER
    memory = _aligned_malloc(length, alignment);
    if (memory == NULL) return NULL;
#else
    if (posix_memalign(&memory, alignment, length) != 0) return NULL;
#endif
    *physical = UINT64_C(0x200000);
    return memory;
}
static void fake_dma_release(void *context, void *memory, uint64_t physical,
                             size_t length) {
    fake_platform *fake = (fake_platform *)context;
    (void)physical; (void)length;
    ++fake->dma_frees;
#ifdef _MSC_VER
    _aligned_free(memory);
#else
    free(memory);
#endif
}
static int fake_iommu_map(void *context, uint64_t physical, size_t length,
                          uint32_t direction, uint64_t *device_address) {
    fake_platform *fake = (fake_platform *)context;
    (void)length; (void)direction;
    ++fake->iommu_maps;
    *device_address = physical + UINT64_C(0x10000000);
    return 1;
}
static int fake_iommu_unmap(void *context, uint64_t address, size_t length,
                            uint32_t direction) {
    fake_platform *fake = (fake_platform *)context;
    (void)address; (void)length; (void)direction;
    ++fake->iommu_unmaps;
    return 1;
}
static int fake_irq_route(void *context, uint32_t gsi, uint32_t flags,
                          uint8_t *vector) {
    fake_platform *fake = (fake_platform *)context;
    (void)gsi; (void)flags;
    ++fake->irq_routes;
    *vector = ++fake->next_vector;
    return 1;
}
static int fake_irq_mask(void *context, uint8_t vector) {
    fake_platform *fake = (fake_platform *)context;
    (void)vector; ++fake->irq_masks; return 1;
}
static int fake_irq_unmask(void *context, uint8_t vector) {
    fake_platform *fake = (fake_platform *)context;
    (void)vector; ++fake->irq_unmasks; return 1;
}
static void fake_irq_eoi(void *context, uint8_t vector) {
    fake_platform *fake = (fake_platform *)context;
    (void)vector; ++fake->irq_eois;
}
static void fake_irq_release(void *context, uint8_t vector) {
    fake_platform *fake = (fake_platform *)context;
    (void)vector; ++fake->irq_releases;
}
static void fake_handler(void *context) { ++*(unsigned *)context; }

static int test_mmio_leases(void) {
    fake_platform fake = {0};
    dak_mmio_ops ops = {&fake, fake_mmio_map, fake_mmio_unmap};
    dak_mmio_manager manager;
    uint64_t lease = 0u;
    volatile void *address = NULL;
    dak_mmio_manager_init(&manager, &ops);

    CHECK(dak_mmio_map(&manager, 7u, 0xf0000000u, 0x2000u,
        DAK_MMIO_READ | DAK_MMIO_WRITE | DAK_MMIO_UNCACHED | DAK_MMIO_DEVICE,
        &lease, &address) == DAK_HW_RESOURCE_OK);
    CHECK(address != NULL && lease != 0u && fake.maps == 1u);
    CHECK(dak_mmio_map(&manager, 8u, 0xf0001000u, 0x1000u,
        DAK_MMIO_READ | DAK_MMIO_UNCACHED, &lease, &address) ==
        DAK_HW_RESOURCE_CONFLICT);
    CHECK(dak_mmio_unmap(&manager, 8u, lease) == DAK_HW_RESOURCE_UNSAFE);
    CHECK(dak_mmio_unmap(&manager, 7u, lease) == DAK_HW_RESOURCE_OK);
    CHECK(fake.unmaps == 1u && manager.count == 0u);
    return 1;
}

static int test_dma_policy_and_lifecycle(void) {
    fake_platform fake = {0};
    dak_dma_ops ops = {&fake, fake_dma_allocate, fake_dma_release,
                       fake_iommu_map, fake_iommu_unmap};
    dak_dma_manager manager;
    uint64_t id = 0u, device_address = 0u;
    void *buffer = NULL;

    dak_dma_manager_init(&manager, &ops, 0, 0);
    CHECK(dak_dma_allocate(&manager, 1u, 4096u, 4096u, 32u,
        DAK_DMA_BIDIRECTIONAL, &id, &buffer, &device_address) ==
        DAK_HW_RESOURCE_UNSAFE);
    CHECK(fake.dma_allocs == 0u);

    dak_dma_manager_init(&manager, &ops, 1, 0);
    CHECK(dak_dma_allocate(&manager, 1u, 4096u, 4096u, 32u,
        DAK_DMA_BIDIRECTIONAL, &id, &buffer, &device_address) ==
        DAK_HW_RESOURCE_OK);
    CHECK(buffer != NULL && device_address == UINT64_C(0x10200000));
    for (size_t i = 0u; i < 4096u; ++i) CHECK(((unsigned char *)buffer)[i] == 0u);
    CHECK(dak_dma_release(&manager, 2u, id) == DAK_HW_RESOURCE_UNSAFE);
    CHECK(dak_dma_release(&manager, 1u, id) == DAK_HW_RESOURCE_OK);
    CHECK(fake.iommu_maps == 1u && fake.iommu_unmaps == 1u);
    CHECK(fake.dma_allocs == 1u && fake.dma_frees == 1u);
    return 1;
}

static int test_irq_binding_and_dispatch(void) {
    fake_platform fake = {.next_vector = 31u};
    dak_irq_ops ops = {&fake, fake_irq_route, fake_irq_mask,
                       fake_irq_unmask, fake_irq_eoi, fake_irq_release};
    dak_irq_manager manager;
    unsigned calls = 0u;
    uint8_t vector = 0u;
    dak_irq_manager_init(&manager, &ops);

    CHECK(dak_irq_bind(&manager, 10u, 42u, DAK_IRQ_LEVEL_TRIGGERED,
        fake_handler, &calls, &vector) == DAK_HW_RESOURCE_OK);
    CHECK(vector == 32u && fake.irq_masks == 1u);
    CHECK(dak_irq_dispatch(&manager, vector) == 0);
    CHECK(dak_irq_enable(&manager, 10u, vector) == DAK_HW_RESOURCE_OK);
    CHECK(dak_irq_dispatch(&manager, vector) == 1);
    CHECK(calls == 1u && fake.irq_eois == 1u);
    CHECK(dak_irq_disable(&manager, 10u, vector) == DAK_HW_RESOURCE_OK);
    CHECK(dak_irq_unbind(&manager, 10u, vector) == DAK_HW_RESOURCE_OK);
    CHECK(fake.irq_releases == 1u && manager.count == 0u);
    return 1;
}

int main(void) {
    if (!test_mmio_leases() || !test_dma_policy_and_lifecycle() ||
        !test_irq_binding_and_dispatch()) return 1;
    puts("DAK hardware resource service tests passed");
    return 0;
}
