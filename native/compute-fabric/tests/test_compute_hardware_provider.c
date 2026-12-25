#include "dak_compute_hardware_provider.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_hardware_registry_discovery_contract(void)
{
    DakCfRegistry registry;
    DakCfHardwareDeviceContext contexts[DAK_CF_MAX_DEVICES];
    size_t registered_count = 0U;
    DakCfStatus status;

    dak_cf_registry_init(&registry);
    status = dak_cf_register_hardware_devices(
        &registry, contexts, DAK_CF_MAX_DEVICES, &registered_count);
    assert(status == DAK_CF_OK || status == DAK_CF_NOT_FOUND ||
           status == DAK_CF_CAPACITY || status == DAK_CF_UNSUPPORTED);
    if (status == DAK_CF_OK) {
        assert(registered_count > 0U);
        assert(registry.count == registered_count);
        for (size_t i = 0U; i < registered_count; ++i) {
            const DakCfDeviceDescriptor *device = &registry.devices[i];
            const uint64_t required =
                DAK_CF_CAP_GPU | DAK_CF_CAP_COMPUTE |
                DAK_CF_CAP_TENSOR | DAK_CF_CAP_FP32;
            assert(device->device_id != 0U);
            assert((device->capabilities & required) == required);
            assert(device->bus == DAK_CF_BUS_PCIE ||
                   device->bus == DAK_CF_BUS_GRAPHICS_API);
            assert(device->memory_bytes > 0U);
            assert(device->ops.submit != NULL);
            assert(contexts[i].device.queue_capabilities & DAK_HW_QUEUE_COMPUTE);
            assert((contexts[i].device.flags & DAK_HW_DEVICE_SOFTWARE) == 0U);
        }
    } else {
        assert(registered_count == 0U);
        assert(registry.count == 0U);
    }
}

int main(void)
{
    test_hardware_registry_discovery_contract();
    (void)puts("DAK hardware provider registration contracts passed.");
    return 0;
}
