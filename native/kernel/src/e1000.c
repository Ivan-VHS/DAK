#include "e1000.h"

#define E1000_REG_CTRL   0x0000u
#define E1000_REG_STATUS 0x0008u
#define E1000_REG_EERD   0x0014u
#define E1000_REG_IMC    0x00d8u
#define E1000_REG_RCTL   0x0100u
#define E1000_REG_TCTL   0x0400u
#define E1000_REG_RDBAL  0x2800u
#define E1000_REG_RDBAH  0x2804u
#define E1000_REG_RDLEN  0x2808u
#define E1000_REG_RDH    0x2810u
#define E1000_REG_RDT    0x2818u
#define E1000_REG_TDBAL  0x3800u
#define E1000_REG_TDBAH  0x3804u
#define E1000_REG_TDLEN  0x3808u
#define E1000_REG_TDH    0x3810u
#define E1000_REG_TDT    0x3818u
#define E1000_REG_RAL0   0x5400u
#define E1000_REG_RAH0   0x5404u
#define E1000_REG_ICR    0x00c0u

#define E1000_CTRL_RST       (1u << 26u)
#define E1000_CTRL_SLU       (1u << 6u)
#define E1000_RCTL_EN        (1u << 1u)
#define E1000_RCTL_BAM       (1u << 15u)
#define E1000_RCTL_SECRC     (1u << 26u)
#define E1000_TCTL_EN        (1u << 1u)
#define E1000_TCTL_PSP       (1u << 3u)
#define E1000_TCTL_CT        (15u << 4u)
#define E1000_TCTL_COLD      (64u << 12u)
#define E1000_RXD_STATUS_DD  (1u << 0u)
#define E1000_TXD_STATUS_DD  (1u << 0u)
#define E1000_TXD_CMD_EOP    (1u << 0u)
#define E1000_TXD_CMD_IFCS   (1u << 1u)
#define E1000_TXD_CMD_RS     (1u << 3u)

_Static_assert(sizeof(duck_e1000_rx_descriptor) == 16u,
               "E1000 RX descriptor size");
_Static_assert(sizeof(duck_e1000_tx_descriptor) == 16u,
               "E1000 TX descriptor size");

static uint32_t reg_read(const volatile uint8_t *registers, uint32_t offset)
{
    const volatile uint32_t *address =
        (const volatile uint32_t *)(const volatile void *)(registers + offset);
    return *address;
}

static void reg_write(volatile uint8_t *registers, uint32_t offset, uint32_t value)
{
    volatile uint32_t *address =
        (volatile uint32_t *)(volatile void *)(registers + offset);
    *address = value;
    __asm__ volatile ("" : : : "memory");
}

static void zero_bytes(void *object, size_t length)
{
    uint8_t *bytes = (uint8_t *)object;
    for (size_t i = 0u; i < length; ++i) bytes[i] = 0u;
}

static void copy_bytes(void *destination, const void *source, size_t length)
{
    uint8_t *out = (uint8_t *)destination;
    const uint8_t *in = (const uint8_t *)source;
    for (size_t i = 0u; i < length; ++i) out[i] = in[i];
}

static void set_mac_from_registers(
    duck_e1000_controller *controller,
    uint32_t low, uint32_t high)
{
    controller->mac_address[0] = (uint8_t)low;
    controller->mac_address[1] = (uint8_t)(low >> 8u);
    controller->mac_address[2] = (uint8_t)(low >> 16u);
    controller->mac_address[3] = (uint8_t)(low >> 24u);
    controller->mac_address[4] = (uint8_t)high;
    controller->mac_address[5] = (uint8_t)(high >> 8u);
}

static int mac_is_valid(const uint8_t mac[6])
{
    uint8_t all_zero = 0u, all_ff = 0xffu;
    for (size_t i = 0u; i < 6u; ++i) {
        all_zero |= mac[i];
        all_ff &= mac[i];
    }
    return all_zero != 0u && all_ff != 0xffu && (mac[0] & 1u) == 0u;
}

static const dak_device_resource *find_mmio_resource(const dak_device *device)
{
    for (uint32_t i = 0u; i < device->resource_count; ++i) {
        const dak_device_resource *resource = &device->resources[i];
        if (resource->type == DAK_RESOURCE_MMIO &&
            resource->length >= 0x6000u &&
            resource->length <= 16u * 1024u * 1024u)
            return resource;
    }
    return NULL;
}

static void release_all_dma(
    dak_dma_manager *dma,
    duck_e1000_controller *controller)
{
    if (controller->tx_buffer_allocation_id != 0u)
        (void)dak_dma_release(dma, controller->owner_id,
                              controller->tx_buffer_allocation_id);
    if (controller->rx_buffer_allocation_id != 0u)
        (void)dak_dma_release(dma, controller->owner_id,
                              controller->rx_buffer_allocation_id);
    if (controller->tx_ring_allocation_id != 0u)
        (void)dak_dma_release(dma, controller->owner_id,
                              controller->tx_ring_allocation_id);
    if (controller->rx_ring_allocation_id != 0u)
        (void)dak_dma_release(dma, controller->owner_id,
                              controller->rx_ring_allocation_id);
    controller->rx_ring_allocation_id = 0u;
    controller->tx_ring_allocation_id = 0u;
    controller->rx_buffer_allocation_id = 0u;
    controller->tx_buffer_allocation_id = 0u;
    controller->rx_ring = NULL;
    controller->tx_ring = NULL;
    controller->rx_buffers = NULL;
    controller->tx_buffers = NULL;
}

static void unmap_mmio(
    dak_mmio_manager *manager,
    uint64_t owner_id,
    duck_e1000_controller *controller)
{
    if (controller->mmio_lease_id != 0u) {
        (void)dak_mmio_unmap(manager, owner_id, controller->mmio_lease_id);
        controller->mmio_lease_id = 0u;
        controller->registers = NULL;
    }
}

static void disable_bus_master(
    const dak_pci_config_ops *config_ops,
    const dak_pci_function *function)
{
    uint32_t command_status;
    if (config_ops == NULL || config_ops->read32 == NULL ||
        config_ops->write32 == NULL) return;
    if (!config_ops->read32(config_ops->context, function->bus,
            function->device_number, function->function, 0x04u,
            &command_status)) return;
    (void)config_ops->write32(config_ops->context, function->bus,
        function->device_number, function->function, 0x04u,
        (command_status & UINT32_C(0x0000ffff)) & ~UINT32_C(0x0004));
}

void duck_e1000_runtime_init(
    duck_e1000_runtime *runtime,
    duck_native_pci_driver_platform *platform)
{
    if (runtime == NULL) return;
    zero_bytes(runtime, sizeof(*runtime));
    runtime->platform = platform;
}

int duck_e1000_runtime_attach_firewall(
    duck_e1000_runtime *runtime, dak_net_firewall *firewall)
{
    if (runtime == NULL || firewall == NULL ||
        dak_net_firewall_validate(firewall) != DAK_NET_FIREWALL_OK)
        return 0;
    runtime->firewall = firewall;
    return 1;
}

static dak_driver_status e1000_probe(
    dak_device *device, const dak_driver *driver)
{
    dak_pci_function *function;
    duck_native_pci_driver_platform *platform;
    duck_e1000_runtime *runtime;
    const dak_device_resource *bar;
    duck_e1000_controller *controller = NULL;
    volatile void *mapped = NULL;
    size_t mapped_length;
    uint64_t mapped_physical;
    uint64_t dma_ring_length =
        DUCK_E1000_RX_DESCRIPTORS * sizeof(duck_e1000_rx_descriptor);
    uint64_t dma_tx_ring_length =
        DUCK_E1000_TX_DESCRIPTORS * sizeof(duck_e1000_tx_descriptor);
    uint64_t dma_buffer_length =
        DUCK_E1000_RX_DESCRIPTORS * DUCK_E1000_BUFFER_BYTES;
    uint32_t command_status, ral, rah, ctrl;
    uint8_t bus_master_enabled = 0u;

    (void)driver;
    if (device == NULL || device->driver_data == NULL)
        return DAK_DRIVER_INVALID_ARGUMENT;
    function = (dak_pci_function *)device->driver_data;
    platform = (duck_native_pci_driver_platform *)function->platform_context;
    if (platform == NULL || platform->mmio_manager == NULL ||
        platform->dma_manager == NULL || platform->config_ops == NULL ||
        platform->config_ops->read32 == NULL ||
        platform->config_ops->write32 == NULL)
        return DAK_DRIVER_INVALID_RESOURCE;
    runtime = platform->e1000_runtime;
    if (platform->dma_manager->ops.allocate == NULL ||
        platform->dma_manager->ops.release == NULL ||
        (platform->dma_manager->iommu_ready == 0u &&
         platform->dma_manager->identity_dma_allowed == 0u) ||
        (platform->dma_manager->iommu_ready != 0u &&
         (platform->dma_manager->ops.map_iova == NULL ||
          platform->dma_manager->ops.unmap_iova == NULL)))
        return DAK_DRIVER_INVALID_RESOURCE;
    if (runtime == NULL || runtime->count >= DUCK_E1000_MAX_CONTROLLERS ||
        (device->capabilities & DAK_DEVICE_CAP_MMIO) == 0u)
        return DAK_DRIVER_INVALID_RESOURCE;
    bar = find_mmio_resource(device);
    if (bar == NULL || bar->start > UINT64_MAX - bar->length)
        return DAK_DRIVER_INVALID_RESOURCE;

    if (((uintptr_t)bar->start & (DAK_HW_PAGE_SIZE - 1u)) != 0u ||
        (bar->length & (DAK_HW_PAGE_SIZE - 1u)) != 0u)
        return DAK_DRIVER_INVALID_RESOURCE;
    mapped_physical = bar->start;
    mapped_length = (size_t)bar->length;
    uint64_t lease_id = 0u;
    if (dak_mmio_map(platform->mmio_manager, device->instance_id,
            mapped_physical, mapped_length,
            DAK_MMIO_READ | DAK_MMIO_WRITE | DAK_MMIO_UNCACHED | DAK_MMIO_DEVICE,
            &lease_id, &mapped) != DAK_HW_RESOURCE_OK)
        return DAK_DRIVER_PROBE_FAILED;

    volatile uint8_t *registers = (volatile uint8_t *)mapped;
    if (reg_read(registers, E1000_REG_STATUS) == UINT32_MAX) {
        (void)dak_mmio_unmap(platform->mmio_manager, device->instance_id, lease_id);
        return DAK_DRIVER_PROBE_FAILED;
    }

    reg_write((volatile uint8_t *)registers, E1000_REG_IMC, UINT32_MAX);
    (void)reg_read(registers, E1000_REG_ICR);
    reg_write((volatile uint8_t *)registers, E1000_REG_RCTL, 0u);
    reg_write((volatile uint8_t *)registers, E1000_REG_TCTL, 0u);
    ctrl = reg_read(registers, E1000_REG_CTRL);
    reg_write((volatile uint8_t *)registers, E1000_REG_CTRL,
              ctrl | E1000_CTRL_RST);
    for (uint32_t spin = 0u; spin < 1000000u; ++spin) {
        if ((reg_read(registers, E1000_REG_CTRL) & E1000_CTRL_RST) == 0u)
            break;
        if (spin == 999999u) {
            (void)dak_mmio_unmap(platform->mmio_manager, device->instance_id, lease_id);
            return DAK_DRIVER_PROBE_FAILED;
        }
    }

    ral = reg_read(registers, E1000_REG_RAL0);
    rah = reg_read(registers, E1000_REG_RAH0);
    for (size_t i = 0u; i < DUCK_E1000_MAX_CONTROLLERS; ++i) {
        if (runtime->controllers[i].state == DUCK_E1000_INVALID) {
            controller = &runtime->controllers[i];
            break;
        }
    }
    if (controller == NULL) {
        (void)dak_mmio_unmap(platform->mmio_manager, device->instance_id, lease_id);
        return DAK_DRIVER_CAPACITY;
    }
    zero_bytes(controller, sizeof(*controller));
    controller->owner_id = device->instance_id;
    controller->mmio_lease_id = lease_id;
    controller->registers = registers;
    controller->mmio_length = mapped_length;
    set_mac_from_registers(controller, ral, rah);
    if (!mac_is_valid(controller->mac_address)) {
        unmap_mmio(platform->mmio_manager, device->instance_id, controller);
        return DAK_DRIVER_PROBE_FAILED;
    }

    if (dak_dma_allocate(platform->dma_manager, device->instance_id,
            (size_t)dma_ring_length, DAK_HW_PAGE_SIZE, 32u,
            DAK_DMA_BIDIRECTIONAL, &controller->rx_ring_allocation_id,
            (void **)&controller->rx_ring,
            &controller->rx_ring_device_address) != DAK_HW_RESOURCE_OK)
        goto dma_failure;

    if (dak_dma_allocate(platform->dma_manager, device->instance_id,
            (size_t)dma_tx_ring_length, DAK_HW_PAGE_SIZE, 32u,
            DAK_DMA_BIDIRECTIONAL, &controller->tx_ring_allocation_id,
            (void **)&controller->tx_ring,
            &controller->tx_ring_device_address) != DAK_HW_RESOURCE_OK)
        goto dma_failure;

    if (dak_dma_allocate(platform->dma_manager, device->instance_id,
            (size_t)dma_buffer_length, DAK_HW_PAGE_SIZE, 32u,
            DAK_DMA_FROM_DEVICE, &controller->rx_buffer_allocation_id,
            (void **)&controller->rx_buffers,
            &controller->rx_buffer_device_address) != DAK_HW_RESOURCE_OK)
        goto dma_failure;

    if (dak_dma_allocate(platform->dma_manager, device->instance_id,
            (size_t)dma_buffer_length, DAK_HW_PAGE_SIZE, 32u,
            DAK_DMA_TO_DEVICE, &controller->tx_buffer_allocation_id,
            (void **)&controller->tx_buffers,
            &controller->tx_buffer_device_address) != DAK_HW_RESOURCE_OK)
        goto dma_failure;

    for (size_t i = 0u; i < DUCK_E1000_RX_DESCRIPTORS; ++i) {
        controller->rx_ring[i].address =
            controller->rx_buffer_device_address +
            (uint64_t)i * DUCK_E1000_BUFFER_BYTES;
        controller->rx_ring[i].status = 0u;
        controller->tx_ring[i].status = E1000_TXD_STATUS_DD;
    }
    for (size_t i = 0u; i < DUCK_E1000_TX_DESCRIPTORS; ++i) {
        controller->tx_ring[i].address =
            controller->tx_buffer_device_address +
            (uint64_t)i * DUCK_E1000_BUFFER_BYTES;
    }

    if (!platform->config_ops->read32(platform->config_ops->context,
            function->bus, function->device_number, function->function,
            0x04u, &command_status))
        goto dma_failure;
    if (!platform->config_ops->write32(platform->config_ops->context,
            function->bus, function->device_number, function->function,
            0x04u, (command_status & UINT32_C(0x0000ffff)) |
                  UINT32_C(0x0004)))
        goto dma_failure;
    bus_master_enabled = 1u;

    reg_write((volatile uint8_t *)registers, E1000_REG_RDBAL,
              (uint32_t)controller->rx_ring_device_address);
    reg_write((volatile uint8_t *)registers, E1000_REG_RDBAH,
              (uint32_t)(controller->rx_ring_device_address >> 32u));
    reg_write((volatile uint8_t *)registers, E1000_REG_RDLEN,
              (uint32_t)dma_ring_length);
    reg_write((volatile uint8_t *)registers, E1000_REG_RDH, 0u);
    reg_write((volatile uint8_t *)registers, E1000_REG_RDT,
              DUCK_E1000_RX_DESCRIPTORS - 1u);

    reg_write((volatile uint8_t *)registers, E1000_REG_TDBAL,
              (uint32_t)controller->tx_ring_device_address);
    reg_write((volatile uint8_t *)registers, E1000_REG_TDBAH,
              (uint32_t)(controller->tx_ring_device_address >> 32u));
    reg_write((volatile uint8_t *)registers, E1000_REG_TDLEN,
              (uint32_t)dma_tx_ring_length);
    reg_write((volatile uint8_t *)registers, E1000_REG_TDH, 0u);
    reg_write((volatile uint8_t *)registers, E1000_REG_TDT, 0u);
    reg_write((volatile uint8_t *)registers, E1000_REG_CTRL,
              reg_read(registers, E1000_REG_CTRL) | E1000_CTRL_SLU);
    reg_write((volatile uint8_t *)registers, E1000_REG_RCTL,
              E1000_RCTL_EN | E1000_RCTL_BAM | E1000_RCTL_SECRC);
    reg_write((volatile uint8_t *)registers, E1000_REG_TCTL,
              E1000_TCTL_EN | E1000_TCTL_PSP | E1000_TCTL_CT | E1000_TCTL_COLD);

    controller->state = DUCK_E1000_READY;
    ++runtime->count;
    return DAK_DRIVER_OK;

dma_failure:
    if (bus_master_enabled != 0u)
        disable_bus_master(platform->config_ops, function);
    release_all_dma(platform->dma_manager, controller);
    unmap_mmio(platform->mmio_manager, device->instance_id, controller);
    zero_bytes(controller, sizeof(*controller));
    return DAK_DRIVER_PROBE_FAILED;
}

static void e1000_remove(dak_device *device, const dak_driver *driver)
{
    dak_pci_function *function;
    duck_native_pci_driver_platform *platform;
    duck_e1000_runtime *runtime;
    (void)driver;
    if (device == NULL || device->driver_data == NULL) return;
    function = (dak_pci_function *)device->driver_data;
    platform = (duck_native_pci_driver_platform *)function->platform_context;
    if (platform == NULL || platform->e1000_runtime == NULL ||
        platform->dma_manager == NULL || platform->mmio_manager == NULL) return;
    runtime = platform->e1000_runtime;

    for (size_t i = 0u; i < DUCK_E1000_MAX_CONTROLLERS; ++i) {
        duck_e1000_controller *controller = &runtime->controllers[i];
        if (controller->state != DUCK_E1000_READY ||
            controller->owner_id != device->instance_id) continue;
        reg_write((volatile uint8_t *)controller->registers, E1000_REG_RCTL, 0u);
        reg_write((volatile uint8_t *)controller->registers, E1000_REG_TCTL, 0u);
        disable_bus_master(platform->config_ops, function);
        release_all_dma(platform->dma_manager, controller);
        unmap_mmio(platform->mmio_manager, device->instance_id, controller);
        zero_bytes(controller, sizeof(*controller));
        if (runtime->count != 0u) --runtime->count;
        return;
    }
}

static const dak_driver_match e1000_matches[] = {
    { .id = {
        .bus = DAK_BUS_PCI,
        .vendor = 0x8086u,
        .device = 0x100eu,
        .subvendor = DAK_ID_ANY_U16,
        .subdevice = DAK_ID_ANY_U16,
        .class_code = 0x02u,
        .subclass = 0x00u,
        .programming_interface = DAK_ID_ANY_U8
    }}
};

static const dak_driver e1000_driver = {
    DAK_DRIVER_ABI_VERSION,
    sizeof(dak_driver),
    "dak-e1000-82540em",
    e1000_matches,
    sizeof(e1000_matches) / sizeof(e1000_matches[0]),
    DAK_DEVICE_CAP_MMIO,
    e1000_probe,
    e1000_remove
};

dak_driver_status duck_e1000_register_driver(dak_driver_registry *registry)
{
    if (registry == NULL) return DAK_DRIVER_INVALID_ARGUMENT;
    return dak_driver_register(registry, &e1000_driver);
}

int duck_e1000_send(
    duck_e1000_runtime *runtime, size_t controller_index,
    const void *frame, size_t frame_length)
{
    duck_e1000_controller *controller;
    duck_e1000_tx_descriptor *descriptor;
    uint8_t *buffer;
    if (runtime == NULL || controller_index >= DUCK_E1000_MAX_CONTROLLERS ||
        frame == NULL || frame_length < 14u ||
        frame_length > DUCK_E1000_BUFFER_BYTES) return 0;
    controller = &runtime->controllers[controller_index];
    if (controller->state != DUCK_E1000_READY || runtime->firewall == NULL)
        return 0;
    if (dak_net_firewall_filter_frame(runtime->firewall,
            DAK_NET_FIREWALL_EGRESS, frame, frame_length, NULL, NULL) !=
        DAK_NET_FIREWALL_ALLOW)
        return 0;
    descriptor = &controller->tx_ring[controller->tx_index];
    if ((descriptor->status & E1000_TXD_STATUS_DD) == 0u) return 0;
    buffer = controller->tx_buffers +
        controller->tx_index * DUCK_E1000_BUFFER_BYTES;
    copy_bytes(buffer, frame, frame_length);
    descriptor->length = (uint16_t)frame_length;
    descriptor->checksum_offset = 0u;
    descriptor->checksum_start = 0u;
    descriptor->special = 0u;
    descriptor->command = E1000_TXD_CMD_EOP | E1000_TXD_CMD_IFCS |
        E1000_TXD_CMD_RS;
    descriptor->status = 0u;
    __asm__ volatile ("" : : : "memory");
    controller->tx_index =
        (controller->tx_index + 1u) % DUCK_E1000_TX_DESCRIPTORS;
    reg_write((volatile uint8_t *)controller->registers, E1000_REG_TDT,
              (uint32_t)controller->tx_index);
    return 1;
}

size_t duck_e1000_poll_receive(
    duck_e1000_runtime *runtime, size_t controller_index,
    duck_e1000_receive_fn receive, void *context, size_t budget)
{
    duck_e1000_controller *controller;
    size_t processed = 0u;
    if (runtime == NULL || controller_index >= runtime->count || receive == NULL)
        return 0u;
    controller = &runtime->controllers[controller_index];
    if (controller->state != DUCK_E1000_READY || runtime->firewall == NULL)
        return 0u;

    while (processed < budget) {
        duck_e1000_rx_descriptor *descriptor =
            &controller->rx_ring[controller->rx_index];
        if ((descriptor->status & E1000_RXD_STATUS_DD) == 0u) break;
        const uint16_t length = descriptor->length;
        if (descriptor->errors == 0u && length >= 14u &&
            length <= DUCK_E1000_BUFFER_BYTES) {
            const uint8_t *buffer = controller->rx_buffers +
                controller->rx_index * DUCK_E1000_BUFFER_BYTES;
            /* Filter raw frames before the first upper-layer callback. */
            if (dak_net_firewall_filter_frame(runtime->firewall,
                    DAK_NET_FIREWALL_INGRESS, buffer, length, NULL, NULL) ==
                DAK_NET_FIREWALL_ALLOW)
                (void)receive(context, buffer, length);
        }
        descriptor->length = 0u;
        descriptor->checksum = 0u;
        descriptor->errors = 0u;
        descriptor->status = 0u;
        descriptor->special = 0u;
        __asm__ volatile ("" : : : "memory");
        controller->rx_index =
            (controller->rx_index + 1u) % DUCK_E1000_RX_DESCRIPTORS;
        reg_write((volatile uint8_t *)controller->registers, E1000_REG_RDT,
                  (uint32_t)controller->rx_index);
        ++processed;
    }
    return processed;
}
