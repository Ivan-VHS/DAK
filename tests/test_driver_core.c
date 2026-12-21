#include "device.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

static unsigned probe_calls;
static unsigned remove_calls;
static dak_driver_status probe_ok(dak_device *device, const dak_driver *driver) {
    (void)driver;
    ++probe_calls;
    device->driver_data = (void *)1;
    return DAK_DRIVER_OK;
}
static dak_driver_status probe_fail(dak_device *device, const dak_driver *driver) {
    (void)device; (void)driver;
    ++probe_calls;
    return DAK_DRIVER_PROBE_FAILED;
}
static void remove_ok(dak_device *device, const dak_driver *driver) {
    (void)device; (void)driver;
    ++remove_calls;
}

static const dak_driver_match generic_matches[] = {{
    { DAK_BUS_PCI, DAK_ID_ANY_U16, DAK_ID_ANY_U16, DAK_ID_ANY_U16,
      DAK_ID_ANY_U16, 0x02u, DAK_ID_ANY_U8, DAK_ID_ANY_U8 }
}};
static const dak_driver_match exact_matches[] = {{
    { DAK_BUS_PCI, 0x1234u, 0x5678u, DAK_ID_ANY_U16, DAK_ID_ANY_U16,
      0x02u, 0x00u, DAK_ID_ANY_U8 }
}};

static int test_match_priority_and_lifecycle(void) {
    dak_driver_registry registry;
    dak_device device;
    dak_driver generic = {
        DAK_DRIVER_ABI_VERSION, sizeof(dak_driver), "generic-net",
        generic_matches, 1u, 0u, probe_ok, remove_ok
    };
    dak_driver exact = {
        DAK_DRIVER_ABI_VERSION, sizeof(dak_driver), "exact-net",
        exact_matches, 1u, 0u, probe_ok, remove_ok
    };
    memset(&device, 0, sizeof(device));
    device.struct_size = sizeof(device);
    device.state = DAK_DEVICE_DISCOVERED;
    device.instance_id = 7u;
    device.id = (dak_device_id){ DAK_BUS_PCI, 0x1234u, 0x5678u,
        0u, 0u, 0x02u, 0x00u, 0u };

    dak_driver_registry_init(&registry);
    CHECK(dak_driver_register(&registry, &generic) == DAK_DRIVER_OK);
    CHECK(dak_driver_register(&registry, &exact) == DAK_DRIVER_OK);
    CHECK(dak_driver_register(&registry, &exact) == DAK_DRIVER_DUPLICATE);
    CHECK(dak_driver_bind(&registry, &device) == DAK_DRIVER_OK);
    CHECK(device.bound_driver == &exact);
    CHECK(device.state == DAK_DEVICE_BOUND);
    CHECK(probe_calls == 1u);
    CHECK(dak_driver_bind(&registry, &device) == DAK_DRIVER_ALREADY_BOUND);
    dak_device_unbind(&device);
    CHECK(device.state == DAK_DEVICE_REMOVED);
    CHECK(device.bound_driver == NULL);
    CHECK(remove_calls == 1u);
    CHECK(dak_driver_unregister(&registry, &exact) == DAK_DRIVER_OK);
    CHECK(registry.count == 1u);
    return 1;
}

static int test_validation_and_capability_gate(void) {
    dak_driver_registry registry;
    dak_device device;
    dak_driver driver = {
        DAK_DRIVER_ABI_VERSION, sizeof(dak_driver), "dma-required",
        exact_matches, 1u, DAK_DEVICE_CAP_DMA, probe_ok, remove_ok
    };
    memset(&device, 0, sizeof(device));
    device.struct_size = sizeof(device);
    device.state = DAK_DEVICE_DISCOVERED;
    device.instance_id = 8u;
    device.id = (dak_device_id){ DAK_BUS_PCI, 0x1234u, 0x5678u,
        0u, 0u, 0x02u, 0x00u, 0u };
    dak_driver_registry_init(&registry);
    CHECK(dak_driver_register(&registry, &driver) == DAK_DRIVER_OK);
    CHECK(dak_driver_bind(&registry, &device) == DAK_DRIVER_NO_MATCH);
    device.capabilities = DAK_DEVICE_CAP_DMA;
    device.resource_count = 1u;
    device.resources[0] = (dak_device_resource){ UINT64_MAX - 3u, 8u,
        DAK_RESOURCE_MMIO, 0u };
    CHECK(dak_driver_bind(&registry, &device) == DAK_DRIVER_INVALID_RESOURCE);
    device.resources[0] = (dak_device_resource){ 0x1000u, 0x100u,
        DAK_RESOURCE_MMIO, 0u };
    CHECK(dak_driver_bind(&registry, &device) == DAK_DRIVER_OK);
    dak_device_unbind(&device);
    return 1;
}

static int test_ambiguous_and_probe_failure(void) {
    dak_driver_registry registry;
    dak_device device;
    dak_driver a = {
        DAK_DRIVER_ABI_VERSION, sizeof(dak_driver), "net-a",
        exact_matches, 1u, 0u, probe_ok, NULL
    };
    dak_driver b = {
        DAK_DRIVER_ABI_VERSION, sizeof(dak_driver), "net-b",
        exact_matches, 1u, 0u, probe_ok, NULL
    };
    dak_driver broken = {
        DAK_DRIVER_ABI_VERSION, sizeof(dak_driver), "net-broken",
        exact_matches, 1u, 0u, probe_fail, NULL
    };
    memset(&device, 0, sizeof(device));
    device.struct_size = sizeof(device);
    device.state = DAK_DEVICE_DISCOVERED;
    device.instance_id = 9u;
    device.id = (dak_device_id){ DAK_BUS_PCI, 0x1234u, 0x5678u,
        0u, 0u, 0x02u, 0x00u, 0u };
    dak_driver_registry_init(&registry);
    CHECK(dak_driver_register(&registry, &a) == DAK_DRIVER_OK);
    CHECK(dak_driver_register(&registry, &b) == DAK_DRIVER_OK);
    CHECK(dak_driver_bind(&registry, &device) == DAK_DRIVER_AMBIGUOUS);
    CHECK(dak_driver_unregister(&registry, &b) == DAK_DRIVER_OK);
    CHECK(dak_driver_unregister(&registry, &a) == DAK_DRIVER_OK);
    CHECK(dak_driver_register(&registry, &broken) == DAK_DRIVER_OK);
    CHECK(dak_driver_bind(&registry, &device) == DAK_DRIVER_PROBE_FAILED);
    CHECK(device.state == DAK_DEVICE_FAILED);
    CHECK(device.bound_driver == NULL);
    return 1;
}

int main(void) {
    if (!test_match_priority_and_lifecycle() ||
        !test_validation_and_capability_gate() ||
        !test_ambiguous_and_probe_failure()) return 1;
    puts("DAK universal driver core tests passed");
    return 0;
}
