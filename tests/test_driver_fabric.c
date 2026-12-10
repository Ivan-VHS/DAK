#include "driver_fabric.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    const char *core_caps[] = {"driver-core"};
    const dak_driver_component core = {
        "pci-core", "dak-driver-v1", "x86_64", "pci",
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
        { "driver-core" }, 1u, { NULL }, 0u,
        DAK_DRIVER_ROLE_CORE, DAK_DRIVER_TRUST_VERIFIED
    };
    const dak_driver_target pci = {"dak-driver-v1", "x86_64", "pci"};
    assert(dak_driver_component_check(&core, &pci, NULL, 0u) == DAK_DRIVER_CHECK_ACCEPT);

    dak_driver_component device = {
        "nvme-device", "dak-driver-v1", "x86_64", "pci",
        "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
        { NULL }, 0u, { "driver-core" }, 1u,
        DAK_DRIVER_ROLE_DEVICE, DAK_DRIVER_TRUST_VERIFIED
    };
    (void)core_caps;
    assert(dak_driver_component_check(&device, &pci, &core, 1u) == DAK_DRIVER_CHECK_ACCEPT);

    dak_driver_target usb = {"dak-driver-v1", "x86_64", "usb"};
    assert(dak_driver_component_check(&core, &usb, NULL, 0u) == DAK_DRIVER_CHECK_BUS_MISMATCH);
    dak_driver_target old_abi = {"old-abi", "x86_64", "pci"};
    assert(dak_driver_component_check(&core, &old_abi, NULL, 0u) == DAK_DRIVER_CHECK_ABI_MISMATCH);

    device.trust = DAK_DRIVER_TRUST_UNKNOWN;
    assert(dak_driver_component_check(&device, &pci, &core, 1u) == DAK_DRIVER_CHECK_UNTRUSTED);
    assert(dak_driver_component_check(NULL, &pci, NULL, 0u) == DAK_DRIVER_CHECK_INVALID);
    puts("DAK driver fabric tests passed");
    return 0;
}
