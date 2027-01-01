#ifdef NDEBUG
#undef NDEBUG
#endif

#include "frame_allocator.h"
#include "dak/reaper/system.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned int calls;
} FakeSystemHost;

static int fake_dispatch(void *context, DakSystemOperation operation,
                         const void *input, size_t input_size, void *output,
                         size_t output_capacity, size_t *output_size) {
    FakeSystemHost *fake = (FakeSystemHost *)context;
    uint64_t timestamp = UINT64_C(0x0102030405060708);

    if (output_size == NULL) return -1;
    *output_size = 0u;
    if (input != NULL || input_size != 0u ||
        operation != DAK_SYSTEM_CLOCK_MONOTONIC_NS ||
        output == NULL || output_capacity < sizeof(timestamp)) {
        return -1;
    }

    memcpy(output, &timestamp, sizeof(timestamp));
    *output_size = sizeof(timestamp);
    fake->calls += 1u;
    return 0;
}

static void test_physical_frame_lifecycle(void) {
    const dakos_memory_region regions[] = {
        {UINT64_C(0x00400000), UINT64_C(0x00020000), DAK_MEMORY_USABLE, 0u}
    };
    dakos_frame_allocator allocator;
    uint64_t base = 0u;

    assert(dakos_frame_allocator_init(&allocator, regions, 1u, 0u) ==
           DAK_FRAME_ALLOCATOR_OK);
    assert(dakos_frame_allocator_accounting_valid(&allocator));

    assert(dakos_frame_allocator_allocate_contiguous(
        &allocator, 3u, 2u, &base) == DAK_FRAME_ALLOCATOR_OK);
    assert((base % (4u * DAK_FRAME_PAGE_SIZE)) == 0u);
    assert(allocator.allocated_pages == 3u);
    assert(dakos_frame_allocator_accounting_valid(&allocator));

    assert(dakos_frame_allocator_free(&allocator, base, 3u) ==
           DAK_FRAME_ALLOCATOR_OK);
    assert(allocator.allocated_pages == 0u);
    assert(allocator.free_pages == allocator.total_pages);
    assert(dakos_frame_allocator_accounting_valid(&allocator));
    assert(dakos_frame_allocator_free(&allocator, base, 3u) ==
           DAK_FRAME_ALLOCATOR_INVALID_FREE);
}

static void test_capability_gated_host_dispatch(void) {
    FakeSystemHost fake = {0u};
    DakSystemHost host = {0};
    DakSystemError error = {0};
    uint64_t timestamp = 0u;
    size_t output_size = 99u;
    const DakSystemOperationInfo *clock_operation;
    const DakSystemOperationInfo *gpu_operation;

    assert(dak_system_operation_count() > 0u);
    clock_operation = dak_system_operation_find(DAK_SYSTEM_CLOCK_MONOTONIC_NS);
    gpu_operation = dak_system_operation_find(DAK_SYSTEM_GPU_COMMAND_SUBMIT);
    assert(clock_operation != NULL);
    assert(gpu_operation != NULL);
    assert(clock_operation->required_capabilities == DAK_SYSTEM_CAP_CLOCK);
    assert(gpu_operation->required_capabilities == DAK_SYSTEM_CAP_GPU_SUBMIT);

    host.abi_version = DAK_SYSTEM_ABI_VERSION;
    host.struct_size = (uint32_t)sizeof(host);
    host.granted_capabilities = DAK_SYSTEM_CAP_CLOCK;
    host.context = &fake;
    host.dispatch = fake_dispatch;

    assert(dak_system_invoke(&host, DAK_SYSTEM_CLOCK_MONOTONIC_NS,
        NULL, 0u, &timestamp, sizeof(timestamp), &output_size, &error) ==
        DAK_SYSTEM_OK);
    assert(timestamp == UINT64_C(0x0102030405060708));
    assert(output_size == sizeof(timestamp));
    assert(fake.calls == 1u);

    output_size = 99u;
    assert(dak_system_invoke(&host, DAK_SYSTEM_GPU_COMMAND_SUBMIT,
        NULL, 0u, &timestamp, sizeof(timestamp), &output_size, &error) ==
        DAK_SYSTEM_ACCESS_DENIED);
    assert(output_size == 0u);
    assert(fake.calls == 1u);

    host.abi_version = 99u;
    assert(dak_system_invoke(&host, DAK_SYSTEM_CLOCK_MONOTONIC_NS,
        NULL, 0u, &timestamp, sizeof(timestamp), &output_size, &error) ==
        DAK_SYSTEM_UNSUPPORTED_ABI);
    assert(output_size == 0u);
    assert(fake.calls == 1u);
}

int main(void) {
    test_physical_frame_lifecycle();
    test_capability_gated_host_dispatch();
    puts("DAK sovereign native API bootstrap conformance passed");
    return 0;
}
