#include "device_classes.h"

static uint16_t read_le16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}
static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
        ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

dak_device_class dak_pci_classify(const dak_device_id *id) {
    if (id == NULL || id->bus != DAK_BUS_PCI) return DAK_DEVICE_CLASS_UNKNOWN;
    if (id->class_code == 0x0cu && id->subclass == 0x03u) {
        if (id->programming_interface == 0x30u) return DAK_DEVICE_CLASS_USB_XHCI;
        if (id->programming_interface == 0x20u) return DAK_DEVICE_CLASS_USB_EHCI;
    }
    if (id->class_code == 0x01u && id->subclass == 0x08u &&
        id->programming_interface == 0x02u) return DAK_DEVICE_CLASS_NVME;
    if (id->class_code == 0x01u && id->subclass == 0x06u &&
        id->programming_interface == 0x01u) return DAK_DEVICE_CLASS_AHCI_SATA;
    if (id->class_code == 0x02u) return DAK_DEVICE_CLASS_NETWORK;
    if (id->class_code == 0x03u) return DAK_DEVICE_CLASS_DISPLAY;
    if (id->class_code == 0x04u && id->subclass == 0x03u) {
        return id->programming_interface == 0x00u ||
            id->programming_interface == 0x01u
            ? DAK_DEVICE_CLASS_HDA : DAK_DEVICE_CLASS_OTHER_AUDIO;
    }
    if (id->class_code == 0x06u && id->subclass == 0x04u) {
        return DAK_DEVICE_CLASS_BRIDGE;
    }
    return DAK_DEVICE_CLASS_UNKNOWN;
}

int dak_usb_parse_configuration(
    const void *descriptor_bytes,
    size_t available_length,
    dak_usb_descriptor_summary *summary
) {
    const uint8_t *bytes = (const uint8_t *)descriptor_bytes;
    size_t offset = 0u;
    uint8_t current_class = 0xffu;
    int saw_configuration = 0;
    uint8_t expected_interfaces = 0u;

    if (bytes == NULL || summary == NULL || available_length < 9u) return 0;
    for (size_t index = 0u; index < sizeof(*summary); ++index) {
        ((uint8_t *)summary)[index] = 0u;
    }

    while (offset + 2u <= available_length) {
        const uint8_t descriptor_length = bytes[offset];
        const uint8_t descriptor_type = bytes[offset + 1u];
        if (descriptor_length < 2u ||
            (size_t)descriptor_length > available_length - offset) return 0;

        if (descriptor_type == 2u) {
            if (descriptor_length < 9u || saw_configuration != 0) return 0;
            summary->total_length = read_le16(bytes + offset + 2u);
            expected_interfaces = bytes[offset + 4u];
            if (summary->total_length < descriptor_length ||
                summary->total_length > available_length ||
                expected_interfaces == 0u) return 0;
            saw_configuration = 1;
        } else if (descriptor_type == 4u) {
            if (descriptor_length < 9u || saw_configuration == 0) return 0;
            current_class = bytes[offset + 5u];
            if (summary->interface_count == UINT8_MAX) return 0;
            ++summary->interface_count;
            if (current_class == 0x01u) {
                if (summary->audio_interfaces == UINT8_MAX) return 0;
                ++summary->audio_interfaces;
                summary->class_mask |= DAK_USB_CLASS_AUDIO;
            } else if (current_class == 0x02u || current_class == 0x0au) {
                if (summary->network_interfaces == UINT8_MAX) return 0;
                ++summary->network_interfaces;
                summary->class_mask |= DAK_USB_CLASS_NETWORK;
            } else if (current_class == 0x03u) {
                if (summary->hid_interfaces == UINT8_MAX) return 0;
                ++summary->hid_interfaces;
                summary->class_mask |= DAK_USB_CLASS_HID;
            } else if (current_class == 0x08u) {
                if (summary->mass_storage_interfaces == UINT8_MAX) return 0;
                ++summary->mass_storage_interfaces;
                summary->class_mask |= DAK_USB_CLASS_MASS_STORAGE;
            } else if (current_class == 0x09u) {
                if (summary->hub_interfaces == UINT8_MAX) return 0;
                ++summary->hub_interfaces;
                summary->class_mask |= DAK_USB_CLASS_HUB;
            }
        } else if (descriptor_type == 5u) {
            if (descriptor_length < 7u || saw_configuration == 0 ||
                current_class == 0xffu) return 0;
        }

        offset += descriptor_length;
        if (saw_configuration != 0 && offset > summary->total_length) return 0;
        if (saw_configuration != 0 && offset == summary->total_length) break;
    }

    return saw_configuration != 0 &&
        summary->total_length <= available_length &&
        offset == summary->total_length &&
        summary->interface_count == expected_interfaces;
}

int dak_xhci_validate_capabilities(
    const void *capability_registers,
    size_t mapped_mmio_length,
    dak_xhci_capabilities *capabilities
) {
    const uint8_t *registers = (const uint8_t *)capability_registers;
    uint8_t cap_length;
    uint32_t hcs_params1;
    uint32_t doorbell_offset;
    uint32_t runtime_offset;

    if (registers == NULL || capabilities == NULL ||
        mapped_mmio_length < 0x20u) return 0;

    cap_length = registers[0];
    hcs_params1 = read_le32(registers + 4u);
    doorbell_offset = read_le32(registers + 0x14u) & ~UINT32_C(3);
    runtime_offset = read_le32(registers + 0x18u) & ~UINT32_C(0x1f);

    if (cap_length < 0x20u || (size_t)cap_length > mapped_mmio_length ||
        doorbell_offset < cap_length ||
        doorbell_offset > mapped_mmio_length - 4u ||
        runtime_offset < cap_length ||
        runtime_offset > mapped_mmio_length - 0x20u) return 0;

    capabilities->capability_length = cap_length;
    capabilities->interface_version = read_le16(registers + 2u);
    capabilities->max_device_slots = (uint8_t)(hcs_params1 & 0xffu);
    capabilities->max_interrupters = (uint16_t)((hcs_params1 >> 8u) & 0x7ffu);
    capabilities->max_ports = (uint8_t)(hcs_params1 >> 24u);
    capabilities->context_size_64 =
        (uint8_t)((read_le32(registers + 0x10u) >> 2u) & 1u);
    capabilities->doorbell_offset = doorbell_offset;
    capabilities->runtime_register_offset = runtime_offset;

    return capabilities->max_device_slots != 0u &&
        capabilities->max_interrupters != 0u &&
        capabilities->max_ports != 0u;
}
