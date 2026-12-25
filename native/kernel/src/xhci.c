#include "xhci.h"

static uint32_t read_register32(const volatile uint8_t *base, size_t offset)
{
    const volatile uint32_t *register_address =
        (const volatile uint32_t *)(const volatile void *)(base + offset);
    return *register_address;
}

static void clear_controller(duck_xhci_controller *controller)
{
    unsigned char *bytes = (unsigned char *)controller;
    for (size_t i = 0u; i < sizeof(*controller); ++i) bytes[i] = 0u;
}

void duck_xhci_runtime_init(duck_xhci_runtime *runtime,
                            dak_mmio_manager *mmio_manager)
{
    if (runtime == NULL) return;
    for (size_t i = 0u; i < sizeof(*runtime); ++i)
        ((unsigned char *)runtime)[i] = 0u;
    runtime->mmio_manager = mmio_manager;
}

static dak_driver_status xhci_probe(
    dak_device *device,
    const dak_driver *driver)
{
    dak_pci_function *function;
    duck_native_pci_driver_platform *platform;
    duck_xhci_runtime *runtime;
    const dak_device_resource *bar = NULL;
    uint64_t page_base, lease_id = 0u;
    size_t page_offset, mapped_length;
    volatile void *mapped = NULL;
    volatile uint8_t *registers;
    uint32_t capability_header, structural, doorbell, runtime_registers;
    uint8_t capability_length, max_ports, max_slots;
    uint16_t version, max_interrupters;
    uint32_t operational_offset;
    uint64_t operation_end, doorbell_end, runtime_end;
    duck_xhci_controller *controller = NULL;

    (void)driver;
    if (device == NULL || device->driver_data == NULL)
        return DAK_DRIVER_INVALID_ARGUMENT;
    function = (dak_pci_function *)device->driver_data;
    platform = (duck_native_pci_driver_platform *)function->platform_context;
    runtime = platform != NULL ? platform->xhci_runtime : NULL;
    if (platform == NULL || platform->mmio_manager == NULL ||
        runtime == NULL || runtime->count >= DUCK_XHCI_MAX_CONTROLLERS ||
        (device->capabilities & DAK_DEVICE_CAP_MMIO) == 0u)
        return DAK_DRIVER_INVALID_RESOURCE;

    for (uint32_t i = 0u; i < device->resource_count; ++i) {
        if (device->resources[i].type == DAK_RESOURCE_MMIO &&
            device->resources[i].length >= 0x100u) {
            bar = &device->resources[i];
            break;
        }
    }
    if (bar == NULL || bar->length > (16u * 1024u * 1024u) ||
        bar->start > UINT64_MAX - bar->length)
        return DAK_DRIVER_INVALID_RESOURCE;

    page_base = bar->start & ~(uint64_t)(DAK_HW_PAGE_SIZE - 1u);
    page_offset = (size_t)(bar->start - page_base);
    if (bar->length > SIZE_MAX - page_offset)
        return DAK_DRIVER_INVALID_RESOURCE;
    mapped_length = page_offset + (size_t)bar->length;
    if (mapped_length > SIZE_MAX - (DAK_HW_PAGE_SIZE - 1u))
        return DAK_DRIVER_INVALID_RESOURCE;
    mapped_length = (mapped_length + DAK_HW_PAGE_SIZE - 1u) &
        ~(size_t)(DAK_HW_PAGE_SIZE - 1u);

    if (dak_mmio_map(platform->mmio_manager, device->instance_id,
            page_base, mapped_length,
            DAK_MMIO_READ | DAK_MMIO_WRITE |
                DAK_MMIO_UNCACHED | DAK_MMIO_DEVICE,
            &lease_id, &mapped) != DAK_HW_RESOURCE_OK)
        return DAK_DRIVER_PROBE_FAILED;

    registers = (volatile uint8_t *)mapped + page_offset;
    if ((size_t)bar->length < 0x20u) {
        (void)dak_mmio_unmap(platform->mmio_manager, device->instance_id, lease_id);
        return DAK_DRIVER_INVALID_RESOURCE;
    }

    capability_header = read_register32(registers, 0u);
    capability_length = (uint8_t)(capability_header & 0xffu);
    version = (uint16_t)(capability_header >> 16u);
    structural = read_register32(registers, 4u);
    doorbell = read_register32(registers, 0x14u);
    runtime_registers = read_register32(registers, 0x18u);

    max_slots = (uint8_t)(structural & 0xffu);
    max_interrupters = (uint16_t)((structural >> 8u) & 0x7ffu);
    max_ports = (uint8_t)(structural >> 24u);
    operational_offset = (uint32_t)capability_length;
    doorbell &= ~UINT32_C(0x3);
    runtime_registers &= ~UINT32_C(0x1f);

    /* PORTSC blocks start at operational base + 0x400 (xHCI spec). */
    operation_end = (uint64_t)operational_offset + UINT64_C(0x400) +
        (uint64_t)max_ports * UINT64_C(0x10);
    doorbell_end = (uint64_t)doorbell +
        ((uint64_t)max_slots + 1u) * UINT64_C(4);
    runtime_end = (uint64_t)runtime_registers + UINT64_C(0x20) +
        (uint64_t)max_interrupters * UINT64_C(0x20);

    if (capability_length < 0x20u || version < 0x0100u ||
        max_slots == 0u || max_interrupters == 0u || max_ports == 0u ||
        operation_end > bar->length || doorbell_end > bar->length ||
        runtime_end > bar->length) {
        (void)dak_mmio_unmap(platform->mmio_manager, device->instance_id, lease_id);
        return DAK_DRIVER_PROBE_FAILED;
    }

    for (size_t i = 0u; i < DUCK_XHCI_MAX_CONTROLLERS; ++i) {
        if (runtime->controllers[i].state == DUCK_XHCI_INVALID) {
            controller = &runtime->controllers[i];
            break;
        }
    }
    if (controller == NULL) {
        (void)dak_mmio_unmap(runtime->mmio_manager, device->instance_id, lease_id);
        return DAK_DRIVER_CAPACITY;
    }

    clear_controller(controller);
    controller->owner_id = device->instance_id;
    controller->mmio_lease_id = lease_id;
    controller->bar_physical = bar->start;
    controller->bar_length = (size_t)bar->length;
    controller->registers = registers;
    controller->interface_version = version;
    controller->capability_length = capability_length;
    controller->max_slots = max_slots;
    controller->max_interrupters = max_interrupters;
    controller->max_ports = max_ports;
    controller->doorbell_offset = doorbell;
    controller->runtime_offset = runtime_registers;
    controller->operational_offset = operational_offset;
    controller->usb_status = read_register32(
        registers, (size_t)operational_offset + 0x04u);
    controller->state = (controller->usb_status & 1u) != 0u
        ? DUCK_XHCI_HALTED : DUCK_XHCI_RUNNING_UNMANAGED;
    ++runtime->count;

    /*
     * Probe is intentionally read-only: no Run/Stop, reset, doorbell or DMA
     * programming occurs until coherent DMA and interrupt backends exist.
     */
    return DAK_DRIVER_OK;
}

static void xhci_remove(dak_device *device, const dak_driver *driver)
{
    dak_pci_function *function;
    duck_native_pci_driver_platform *platform;
    duck_xhci_runtime *runtime;
    (void)driver;
    if (device == NULL || device->driver_data == NULL) return;
    function = (dak_pci_function *)device->driver_data;
    platform = (duck_native_pci_driver_platform *)function->platform_context;
    runtime = platform != NULL ? platform->xhci_runtime : NULL;
    if (runtime == NULL || platform->mmio_manager == NULL) return;

    for (size_t i = 0u; i < DUCK_XHCI_MAX_CONTROLLERS; ++i) {
        duck_xhci_controller *controller = &runtime->controllers[i];
        if (controller->state == DUCK_XHCI_INVALID ||
            controller->owner_id != device->instance_id) continue;
        if (dak_mmio_unmap(runtime->mmio_manager, controller->owner_id,
                           controller->mmio_lease_id) != DAK_HW_RESOURCE_OK)
            return;
        clear_controller(controller);
        if (runtime->count != 0u) --runtime->count;
        return;
    }
}

static const dak_driver_match xhci_matches[] = {
    { .id = {
        .bus = DAK_BUS_PCI,
        .vendor = DAK_ID_ANY_U16,
        .device = DAK_ID_ANY_U16,
        .subvendor = DAK_ID_ANY_U16,
        .subdevice = DAK_ID_ANY_U16,
        .class_code = 0x0cu,
        .subclass = 0x03u,
        .programming_interface = 0x30u
    }}
};

static const dak_driver xhci_driver = {
    DAK_DRIVER_ABI_VERSION,
    sizeof(dak_driver),
    "dak-xhci-capability",
    xhci_matches,
    sizeof(xhci_matches) / sizeof(xhci_matches[0]),
    DAK_DEVICE_CAP_MMIO,
    xhci_probe,
    xhci_remove
};

dak_driver_status duck_xhci_register_driver(dak_driver_registry *registry)
{
    if (registry == NULL) return DAK_DRIVER_INVALID_ARGUMENT;
    return dak_driver_register(registry, &xhci_driver);
}
