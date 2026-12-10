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
                if (bytes[offset + 6u] == 0x01u) {
                    if (summary->audio_control_interfaces == UINT8_MAX) return 0;
                    ++summary->audio_control_interfaces;
                } else if (bytes[offset + 6u] == 0x02u) {
                    if (summary->audio_streaming_interfaces == UINT8_MAX) return 0;
                    ++summary->audio_streaming_interfaces;
                }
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


typedef struct dak_hid_global_state {
    uint32_t usage_page;
    uint32_t report_size;
    uint32_t report_count;
    uint32_t report_id;
} dak_hid_global_state;

static uint32_t hid_item_value(const uint8_t *bytes, size_t length) {
    uint32_t value = 0u;
    for (size_t index = 0u; index < length; ++index) {
        value |= (uint32_t)bytes[index] << (uint32_t)(index * 8u);
    }
    return value;
}

static int hid_add_bits(uint32_t *total, uint32_t size, uint32_t count) {
    if (total == NULL || (count != 0u && size > UINT32_MAX / count)) return 0;
    const uint32_t bits = size * count;
    if (*total > UINT32_MAX - bits) return 0;
    *total += bits;
    return 1;
}

int dak_hid_parse_report_descriptor(
    const void *descriptor_pointer,
    size_t descriptor_length,
    dak_hid_report_summary *summary
) {
    const uint8_t *bytes = (const uint8_t *)descriptor_pointer;
    dak_hid_global_state global = {0u, 0u, 0u, 0u};
    dak_hid_global_state global_stack[8];
    size_t global_depth = 0u;
    size_t offset = 0u;
    uint32_t local_usage_page = 0u;
    uint32_t local_usage = 0u;
    uint8_t collection_depth = 0u;
    uint8_t saw_main_report = 0u;

    if (bytes == NULL || summary == NULL || descriptor_length == 0u ||
        descriptor_length > 65536u) return 0;
    for (size_t index = 0u; index < sizeof(*summary); ++index) {
        ((uint8_t *)summary)[index] = 0u;
    }

    while (offset < descriptor_length) {
        const uint8_t prefix = bytes[offset++];
        uint8_t item_size;
        uint8_t item_type;
        uint8_t item_tag;
        uint32_t value;

        if (prefix == 0xfeu) {
            uint8_t long_length;
            if (descriptor_length - offset < 2u) return 0;
            long_length = bytes[offset++];
            ++offset; /* long-item tag */
            if ((size_t)long_length > descriptor_length - offset) return 0;
            offset += long_length;
            continue;
        }

        switch (prefix & 3u) {
            case 0u: item_size = 0u; break;
            case 1u: item_size = 1u; break;
            case 2u: item_size = 2u; break;
            default: item_size = 4u; break;
        }
        item_type = (uint8_t)((prefix >> 2u) & 3u);
        item_tag = (uint8_t)(prefix >> 4u);
        if ((size_t)item_size > descriptor_length - offset) return 0;
        value = hid_item_value(bytes + offset, item_size);
        offset += item_size;

        if (item_type == 1u) { /* Global */
            if (item_tag == 0u) { /* Usage Page */
                if (value > UINT16_MAX) return 0;
                global.usage_page = value;
            } else if (item_tag == 7u) { /* Report Size */
                if (value > 32u) return 0;
                global.report_size = value;
            } else if (item_tag == 8u) { /* Report ID */
                if (value == 0u || value > UINT8_MAX) return 0;
                global.report_id = value;
                summary->has_report_ids = 1u;
                {
                    int seen = 0;
                    for (uint8_t index = 0u;
                         index < summary->report_id_count; ++index) {
                        if (summary->report_ids[index] == (uint8_t)value) seen = 1;
                    }
                    if (!seen) {
                        if (summary->report_id_count >= DAK_HID_MAX_REPORT_IDS) {
                            return 0;
                        }
                        summary->report_ids[summary->report_id_count++] =
                            (uint8_t)value;
                    }
                }
            } else if (item_tag == 9u) { /* Report Count */
                if (value > UINT16_MAX) return 0;
                global.report_count = value;
            } else if (item_tag == 10u) { /* Push */
                if (item_size != 0u || global_depth >= 8u) return 0;
                global_stack[global_depth++] = global;
            } else if (item_tag == 11u) { /* Pop */
                if (item_size != 0u || global_depth == 0u) return 0;
                global = global_stack[--global_depth];
            }
        } else if (item_type == 2u) { /* Local */
            if (item_tag == 0u) { /* Usage */
                local_usage_page = global.usage_page;
                local_usage = value & UINT32_C(0xffff);
                if (item_size == 4u && (value >> 16u) != 0u) {
                    local_usage_page = value >> 16u;
                }
            }
        } else if (item_type == 0u) { /* Main */
            if (item_tag == 10u) { /* Collection */
                if (collection_depth >= 32u) return 0;
                ++collection_depth;
                if ((value & UINT32_C(0xff)) == 1u) {
                    if (summary->collection_count == UINT8_MAX) return 0;
                    ++summary->collection_count;
                    if (summary->application_usage_page == 0u) {
                        summary->application_usage_page =
                            (uint16_t)local_usage_page;
                        summary->application_usage = (uint16_t)local_usage;
                    }
                }
            } else if (item_tag == 12u) { /* End Collection */
                if (item_size != 0u || collection_depth == 0u) return 0;
                --collection_depth;
            } else if (item_tag == 8u || item_tag == 9u || item_tag == 11u) {
                if (collection_depth == 0u ||
                    global.report_size == 0u || global.report_count == 0u) {
                    return 0;
                }
                if (item_tag == 8u) {
                    if (!hid_add_bits(&summary->input_report_bits,
                                      global.report_size, global.report_count)) {
                        return 0;
                    }
                } else if (item_tag == 9u) {
                    if (!hid_add_bits(&summary->output_report_bits,
                                      global.report_size, global.report_count)) {
                        return 0;
                    }
                } else {
                    if (!hid_add_bits(&summary->feature_report_bits,
                                      global.report_size, global.report_count)) {
                        return 0;
                    }
                }
                saw_main_report = 1u;
            }
            local_usage_page = 0u;
            local_usage = 0u;
        }
    }

    return collection_depth == 0u && global_depth == 0u &&
        saw_main_report != 0u;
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
