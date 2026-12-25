#include "pci_runtime.h"

static void zero_bytes(void *object, size_t length)
{
    unsigned char *bytes = (unsigned char *)object;
    for (size_t i = 0u; i < length; ++i) bytes[i] = 0u;
}

static void append_text(char *output, size_t capacity, size_t *used,
                         const char *text)
{
    size_t i = 0u;
    if (output == NULL || capacity == 0u || used == NULL || *used >= capacity) return;
    while (text[i] != '\0' && *used + 1u < capacity) {
        output[(*used)++] = text[i++];
    }
    output[*used] = '\0';
}

static void append_hex(char *output, size_t capacity, size_t *used,
                       uint32_t value, unsigned digits)
{
    static const char alphabet[] = "0123456789abcdef";
    if (output == NULL || capacity == 0u || used == NULL || *used >= capacity) return;
    for (unsigned digit = digits; digit > 0u && *used + 1u < capacity; --digit) {
        const unsigned shift = (digit - 1u) * 4u;
        output[(*used)++] = alphabet[(value >> shift) & 0x0fu];
    }
    output[*used] = '\0';
}

static void make_instance_id(char *output, size_t capacity,
                             const dak_pci_function *function)
{
    size_t used = 0u;
    if (capacity == 0u) return;
    output[0] = '\0';
    append_text(output, capacity, &used, "pci-");
    append_hex(output, capacity, &used, function->bus, 2u);
    append_text(output, capacity, &used, ":");
    append_hex(output, capacity, &used, function->device_number, 2u);
    append_text(output, capacity, &used, ".");
    append_hex(output, capacity, &used, function->function, 1u);
}

static void make_hardware_id(char *output, size_t capacity,
                             uint16_t vendor, uint16_t device)
{
    size_t used = 0u;
    if (capacity == 0u) return;
    output[0] = '\0';
    append_text(output, capacity, &used, "PCI\\VEN_");
    append_hex(output, capacity, &used, vendor, 4u);
    append_text(output, capacity, &used, "&DEV_");
    append_hex(output, capacity, &used, device, 4u);
}

static void make_friendly_name(char *output, size_t capacity,
                               const dak_pci_function *function)
{
    size_t used = 0u;
    if (capacity == 0u) return;
    output[0] = '\0';
    append_text(output, capacity, &used, "PCI class ");
    append_hex(output, capacity, &used, function->device.id.class_code, 2u);
    append_text(output, capacity, &used, ":");
    append_hex(output, capacity, &used, function->device.id.subclass, 2u);
}

static const char *bound_driver_name(const dak_pci_function *function)
{
    if (function->device.bound_driver == NULL) return "";
    return ((const dak_driver *)function->device.bound_driver)->name;
}

static const dak_pci_function *find_parent_bridge(
    const duck_native_pci_runtime *runtime,
    size_t child_index)
{
    const dak_pci_function *child = &runtime->functions[child_index];
    for (size_t i = 0u; i < runtime->function_count; ++i) {
        const dak_pci_function *candidate = &runtime->functions[i];
        if (i == child_index) continue;
        if ((candidate->header_type & 0x7fu) == 1u &&
            candidate->secondary_bus == child->bus &&
            candidate->subordinate_bus >= child->bus) return candidate;
    }
    return NULL;
}

static int publish_one(
    const duck_native_pci_runtime *runtime,
    duck_device_registry *devices,
    size_t index)
{
    const dak_pci_function *function = &runtime->functions[index];
    const dak_pci_function *parent = find_parent_bridge(runtime, index);
    duck_device_record record;

    zero_bytes(&record, sizeof(record));
    make_instance_id(record.instance_id, sizeof(record.instance_id), function);
    make_hardware_id(record.hardware_id, sizeof(record.hardware_id),
                     function->device.id.vendor, function->device.id.device);
    make_friendly_name(record.friendly_name, sizeof(record.friendly_name), function);
    append_text(record.driver_id, sizeof(record.driver_id), bound_driver_name(function));
    if (parent != NULL)
        make_instance_id(record.parent_id, sizeof(record.parent_id), parent);

    record.bus = DUCK_DEVICE_BUS_PCI;
    record.state = function->device.state == DAK_DEVICE_BOUND
        ? DUCK_DEVICE_BOUND :
        function->device.state == DAK_DEVICE_FAILED
            ? DUCK_DEVICE_DEGRADED : DUCK_DEVICE_ENUMERATED;
    record.removable = 0u;
    record.critical = function->device.id.class_code == 0x06u ? 1u : 0u;
    record.pci_vendor_id = function->device.id.vendor;
    record.pci_device_id = function->device.id.device;
    record.pci_class_code = function->device.id.class_code;
    record.pci_subclass = function->device.id.subclass;
    record.pci_programming_interface = function->device.id.programming_interface;
    record.pci_header_type = function->header_type;
    record.pci_interrupt_line = function->interrupt_line;
    record.pci_interrupt_pin = function->interrupt_pin;

    for (size_t bar = 0u; bar < DAK_PCI_MAX_BARS; ++bar) {
        const dak_pci_bar *source = &function->bars[bar];
        uint32_t raw = (uint32_t)source->base;
        if (source->type == DAK_PCI_BAR_IO) raw |= 1u;
        if (source->type == DAK_PCI_BAR_MEMORY64) raw |= 4u;
        if (source->prefetchable != 0u) raw |= 8u;
        record.pci_bars[bar] = raw;
        record.pci_bar_bases[bar] = source->base;
        record.pci_bar_sizes[bar] = source->size;
        record.pci_bar_types[bar] = (uint8_t)source->type;
        record.pci_bar_prefetchable[bar] = source->prefetchable;
        record.pci_bar_assigned[bar] = source->assigned;
    }

    return duck_device_registry_add(devices, &record, devices->revision) ==
        DUCK_DEVICE_OK;
}

duck_native_pci_status duck_native_pci_runtime_init(
    duck_native_pci_runtime *runtime,
    duck_device_registry *devices,
    const dak_pci_config_ops *config_ops,
    dak_mmio_manager *mmio_manager,
    dak_dma_manager *dma_manager)
{
    dak_pci_status enumerate_status;
    dak_driver_status register_status;

    if (runtime == NULL || devices == NULL ||
        config_ops == NULL || config_ops->read32 == NULL) {
        return DUCK_NATIVE_PCI_INVALID_ARGUMENT;
    }

    zero_bytes(runtime, sizeof(*runtime));
    dak_driver_registry_init(&runtime->driver_registry);
    runtime->driver_platform.mmio_manager = mmio_manager;
    runtime->driver_platform.dma_manager = dma_manager;
    runtime->driver_platform.config_ops = config_ops;
    runtime->driver_platform.xhci_runtime = &runtime->xhci;
    runtime->driver_platform.e1000_runtime = &runtime->e1000;
    dak_xhci_runtime_init(&runtime->xhci);
    duck_e1000_runtime_init(&runtime->e1000, &runtime->driver_platform);
    register_status = dak_pci_register_builtin_drivers(&runtime->driver_registry);
    if (register_status != DAK_DRIVER_OK) return DUCK_NATIVE_PCI_BINDING_FAILED;
    if (mmio_manager != NULL) {
        register_status = duck_xhci_register_driver(&runtime->driver_registry);
        if (register_status != DAK_DRIVER_OK)
            return DUCK_NATIVE_PCI_BINDING_FAILED;
    }
    if (mmio_manager != NULL && dma_manager != NULL) {
        register_status = duck_e1000_register_driver(&runtime->driver_registry);
        if (register_status != DAK_DRIVER_OK)
            return DUCK_NATIVE_PCI_BINDING_FAILED;
    }

    enumerate_status = dak_pci_enumerate(
        config_ops, runtime->functions,
        DUCK_NATIVE_PCI_FUNCTION_LIMIT, &runtime->function_count);
    if (enumerate_status == DAK_PCI_CAPACITY) {
        runtime->truncated = 1u;
    } else if (enumerate_status != DAK_PCI_OK) {
        return DUCK_NATIVE_PCI_ENUMERATION_FAILED;
    } else {
        runtime->scan_complete = 1u;
    }

    if (config_ops->write32 != NULL) {
        if (dak_pci_size_bars(config_ops, runtime->functions,
                              runtime->function_count) != DAK_PCI_OK) {
            return DUCK_NATIVE_PCI_ENUMERATION_FAILED;
        }
        runtime->bar_sizing_complete = 1u;
    }
    else {
        for (size_t i = 0u; i < runtime->function_count; ++i)
            runtime->functions[i].device.capabilities &= ~DAK_DEVICE_CAP_MMIO;
    }

    for (size_t i = 0u; i < runtime->function_count; ++i)
        runtime->functions[i].platform_context = &runtime->driver_platform;

    if (dak_pci_bind_all(
            &runtime->driver_registry, runtime->functions,
            runtime->function_count, &runtime->binding) != DAK_PCI_OK) {
        return DUCK_NATIVE_PCI_BINDING_FAILED;
    }

    for (size_t i = 0u; i < runtime->function_count; ++i) {
        if (!publish_one(runtime, devices, i)) {
            runtime->truncated = 1u;
            break;
        }
    }

    return runtime->truncated != 0u
        ? DUCK_NATIVE_PCI_TRUNCATED : DUCK_NATIVE_PCI_OK;
}
