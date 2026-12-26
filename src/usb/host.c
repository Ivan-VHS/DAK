#include "dak/usb/host.h"

#include <string.h>

#define USB_REQ_GET_DESCRIPTOR 6U
#define USB_REQ_SET_IDLE 10U
#define USB_REQ_SET_PROTOCOL 11U
#define USB_DESCRIPTOR_DEVICE 1U
#define USB_DESCRIPTOR_CONFIGURATION 2U
#define USB_DESCRIPTOR_HID 0x21U
#define USB_DESCRIPTOR_REPORT 0x22U
#define USB_DESCRIPTOR_INTERFACE 4U
#define USB_DESCRIPTOR_ENDPOINT 5U
#define USB_CLASS_HID 3U
#define USB_ENDPOINT_INTERRUPT 3U

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8U));
}

static int control_read(dak_usb_host *host, uint8_t slot,
                        dak_usb_setup_packet setup, void *data,
                        size_t capacity, size_t *actual)
{
    if (host->ops.control_transfer == NULL) return 0;
    *actual = 0U;
    return host->ops.read_control(host->ops.context, slot, &setup,
                                  data, capacity, actual);
}

static dak_usb_device *find_slot(dak_usb_host *host, uint8_t slot)
{
    for (size_t i = 0U; i < DAK_USB_MAX_DEVICES; ++i) {
        if (host->devices[i].active != 0U && host->devices[i].slot_id == slot)
            return &host->devices[i];
    }
    return NULL;
}

static dak_usb_device *free_device(dak_usb_host *host)
{
    for (size_t i = 0U; i < DAK_USB_MAX_DEVICES; ++i)
        if (host->devices[i].active == 0U) return &host->devices[i];
    return NULL;
}

dak_usb_status dak_usb_host_init(dak_usb_host *host, const dak_usb_host_ops *ops)
{
    if (host == NULL || ops == NULL || ops->reset_port == NULL ||
        ops->control_transfer == NULL || ops->assign_address == NULL || ops->update_endpoint0 == NULL ||
        ops->set_configuration == NULL || ops->configure_interrupt_in == NULL ||
        ops->release_device == NULL)
        return DAK_USB_INVALID_ARGUMENT;
    memset(host, 0, sizeof(*host));
    host->ops = *ops;
    host->next_device_id = 1U;
    host->initialized = 1U;
    return DAK_USB_OK;
}

static int parse_configuration(dak_usb_host *host, dak_usb_device *device,
                               const uint8_t *bytes, size_t length)
{
    size_t offset = 0U;
    int current_hid = -1;
    uint8_t current_interface = 0U;
    uint8_t current_subclass = 0U;
    uint8_t current_protocol = 0U;
    uint8_t expected_interfaces = 0U;
    uint8_t interface_count = 0U;
    uint8_t hid_length = 0U;
    uint16_t report_length = 0U;
    uint8_t endpoint_address = 0U;
    uint16_t endpoint_packet = 0U;
    uint8_t endpoint_interval = 0U;
    uint8_t saw_configuration = 0U;

    while (offset + 2U <= length) {
        uint8_t descriptor_length = bytes[offset];
        uint8_t descriptor_type = bytes[offset + 1U];
        if (descriptor_length < 2U || (size_t)descriptor_length > length - offset)
            return 0;

        if (descriptor_type == USB_DESCRIPTOR_CONFIGURATION) {
            if (descriptor_length < 9U || saw_configuration != 0U) return 0;
            if (read_le16(bytes + offset + 2U) != length) return 0;
            expected_interfaces = bytes[offset + 4U];
            device->configuration_value = bytes[offset + 5U];
            if (device->configuration_value == 0U || expected_interfaces == 0U)
                return 0;
            saw_configuration = 1U;
        } else if (descriptor_type == USB_DESCRIPTOR_INTERFACE) {
            if (descriptor_length < 9U || saw_configuration == 0U) return 0;
            current_interface = bytes[offset + 2U];
            current_subclass = bytes[offset + 6U];
            current_protocol = bytes[offset + 7U];
            ++interface_count;
            current_hid = bytes[offset + 5U] == USB_CLASS_HID ? 1 : -1;
            hid_length = 0U;
            report_length = 0U;
            endpoint_address = 0U;
            endpoint_packet = 0U;
            endpoint_interval = 0U;
            if (current_hid == 1) {
                if (device->interface_count >= DAK_USB_MAX_INTERFACES) return 0;
                dak_usb_hid_interface *interface_info =
                    &device->interfaces[device->interface_count];
                memset(interface_info, 0, sizeof(*interface_info));
                interface_info->interface_number = current_interface;
                interface_info->subclass = current_subclass;
                interface_info->protocol = current_protocol;
            }
        } else if (descriptor_type == USB_DESCRIPTOR_HID && current_hid == 1) {
            if (descriptor_length < 9U) return 0;
            uint8_t subordinate_count = bytes[offset + 5U];
            if (descriptor_length < (uint8_t)(6U + 3U * subordinate_count))
                return 0;
            for (uint8_t i = 0U; i < subordinate_count; ++i) {
                const uint8_t *entry = bytes + offset + 6U + (size_t)i * 3U;
                if (entry[0] == USB_DESCRIPTOR_REPORT)
                    report_length = read_le16(entry + 1U);
            }
            hid_length = 1U;
        } else if (descriptor_type == USB_DESCRIPTOR_ENDPOINT && current_hid == 1) {
            if (descriptor_length < 7U) return 0;
            uint8_t address = bytes[offset + 2U];
            uint8_t attributes = bytes[offset + 3U];
            uint16_t packet = read_le16(bytes + offset + 4U) & 0x07ffU;
            if ((address & 0x80U) != 0U &&
                (attributes & 0x03U) == USB_ENDPOINT_INTERRUPT &&
                packet != 0U) {
                endpoint_address = address;
                endpoint_packet = packet;
                endpoint_interval = bytes[offset + 6U];
            }
        }

        offset += descriptor_length;
    }
    if (saw_configuration == 0U || offset != length ||
        interface_count != expected_interfaces) return 0;

    /* Resolve each HID interface by rescanning its descriptors and retaining its own IN endpoint. */
    offset = 0U;
    int active_hid = -1;
    size_t interface_index = 0U;
    uint8_t current_ep = 0U;
    uint16_t current_packet = 0U;
    uint8_t current_interval = 0U;
    uint8_t has_report = 0U;
    uint16_t descriptor_report_length = 0U;
    uint8_t active_interface = 0U;
    while (offset < length) {
        uint8_t descriptor_length = bytes[offset];
        uint8_t descriptor_type = bytes[offset + 1U];
        if (descriptor_type == USB_DESCRIPTOR_INTERFACE && descriptor_length >= 9U) {
            if (active_hid == 1) {
                dak_usb_hid_interface *info = &device->interfaces[interface_index];
                if (has_report != 0U && current_ep != 0U) {
                    info->endpoint_address = current_ep;
                    info->max_packet_size = current_packet;
                    info->interval = current_interval;
                    info->report_descriptor_length = descriptor_report_length;
                    ++device->interface_count;
                }
            }
            active_hid = bytes[offset + 5U] == USB_CLASS_HID ? 1 : -1;
            active_interface = bytes[offset + 2U];
            if (active_hid == 1) {
                while (interface_index < DAK_USB_MAX_INTERFACES &&
                       device->interfaces[interface_index].interface_number != active_interface)
                    ++interface_index;
                if (interface_index >= DAK_USB_MAX_INTERFACES) return 0;
            }
            current_ep = 0U;
            current_packet = 0U;
            current_interval = 0U;
            has_report = 0U;
            descriptor_report_length = 0U;
        } else if (descriptor_type == USB_DESCRIPTOR_HID && active_hid == 1 &&
                   descriptor_length >= 9U) {
            uint8_t count = bytes[offset + 5U];
            for (uint8_t i = 0U; i < count; ++i) {
                const uint8_t *entry = bytes + offset + 6U + (size_t)i * 3U;
                if (entry[0] == USB_DESCRIPTOR_REPORT) {
                    descriptor_report_length = read_le16(entry + 1U);
                    has_report = 1U;
                }
            }
        } else if (descriptor_type == USB_DESCRIPTOR_ENDPOINT && active_hid == 1 &&
                   descriptor_length >= 7U) {
            uint8_t address = bytes[offset + 2U];
            uint8_t attributes = bytes[offset + 3U];
            uint16_t packet = read_le16(bytes + offset + 4U) & 0x07ffU;
            if ((address & 0x80U) != 0U && (attributes & 0x03U) == USB_ENDPOINT_INTERRUPT) {
                current_ep = address;
                current_packet = packet;
                current_interval = bytes[offset + 6U];
            }
        }
        offset += descriptor_length;
    }
    if (active_hid == 1) {
        if (has_report != 0U && current_ep != 0U) {
            dak_usb_hid_interface *info = &device->interfaces[interface_index];
            info->endpoint_address = current_ep;
            info->max_packet_size = current_packet;
            info->interval = current_interval;
            info->report_descriptor_length = descriptor_report_length;
            ++device->interface_count;
        }
    }
    (void)host;
    (void)current_subclass;
    (void)current_protocol;
    (void)hid_length;
    (void)report_length;
    (void)endpoint_address;
    (void)endpoint_packet;
    (void)endpoint_interval;
    return 1;
}

dak_usb_status dak_usb_enumerate_port(
    dak_usb_host *host, uint8_t port, dak_usb_device **device_out)
{
    uint8_t speed = 0U, slot = 0U, address = 0U;
    uint8_t descriptor[18];
    uint8_t configuration_header[9];
    uint8_t configuration[DAK_USB_MAX_CONFIGURATION];
    size_t actual = 0U;
    dak_usb_setup_packet setup;
    dak_usb_device *device;
    uint16_t total_length;

    if (host == NULL || host->initialized != 1U || port == 0U)
        return DAK_USB_INVALID_ARGUMENT;
    if (device_out != NULL) *device_out = NULL;
    if (!host->ops.reset_port(host->ops.context, port, &speed))
        return DAK_USB_PORT_FAILURE;
    device = free_device(host);
    if (device == NULL) return DAK_USB_CAPACITY;
    if (!host->ops.assign_address(host->ops.context, port, speed, 8U, &slot, &address) ||
        slot == 0U || address == 0U) return DAK_USB_ENDPOINT_FAILURE;

    memset(&setup, 0, sizeof(setup));
    setup.request_type = 0x80U;
    setup.request = USB_REQ_GET_DESCRIPTOR;
    setup.value = (uint16_t)(USB_DESCRIPTOR_DEVICE << 8U);
    setup.length = 8U;
    if (!control_read(host, slot, setup, descriptor, sizeof(descriptor), &actual) ||
        actual != 8U || descriptor[0] < 8U || descriptor[1] != USB_DESCRIPTOR_DEVICE) {
        host->ops.release_device(host->ops.context, slot);
        return DAK_USB_TRANSFER_FAILURE;
    }

    /* Re-evaluate endpoint zero with the real wMaxPacketSize0 from the device descriptor. */
    if (!host->ops.assign_address(host->ops.context, port, speed, descriptor[7],
                                  &slot, &address)) {
        host->ops.release_device(host->ops.context, slot);
        return DAK_USB_ENDPOINT_FAILURE;
    }

    setup.length = sizeof(descriptor);
    if (!control_read(host, slot, setup, descriptor, sizeof(descriptor), &actual) ||
        actual != sizeof(descriptor) || descriptor[0] < sizeof(descriptor) ||
        descriptor[1] != USB_DESCRIPTOR_DEVICE) {
        host->ops.release_device(host->ops.context, slot);
        return DAK_USB_TRANSFER_FAILURE;
    }

    setup.value = (uint16_t)(USB_DESCRIPTOR_CONFIGURATION << 8U);
    setup.length = sizeof(configuration_header);
    if (!control_read(host, slot, setup, configuration_header,
                      sizeof(configuration_header), &actual) ||
        actual != sizeof(configuration_header) ||
        configuration_header[1] != USB_DESCRIPTOR_CONFIGURATION) {
        host->ops.release_device(host->ops.context, slot);
        return DAK_USB_TRANSFER_FAILURE;
    }
    total_length = read_le16(configuration_header + 2U);
    if (total_length < sizeof(configuration_header) ||
        total_length > DAK_USB_MAX_CONFIGURATION) {
        host->ops.release_device(host->ops.context, slot);
        return DAK_USB_MALFORMED_DESCRIPTOR;
    }
    setup.length = total_length;
    if (!control_read(host, slot, setup, configuration, sizeof(configuration), &actual) ||
        actual != total_length) {
        host->ops.release_device(host->ops.context, slot);
        return DAK_USB_TRANSFER_FAILURE;
    }

    memset(device, 0, sizeof(*device));
    device->device_id = host->next_device_id++;
    if (device->device_id == 0U) {
        device->device_id = host->next_device_id++;
        if (device->device_id == 0U) {
            host->ops.release_device(host->ops.context, slot);
            return DAK_USB_CAPACITY;
        }
    }
    device->port_number = port;
    device->slot_id = slot;
    device->usb_address = address;
    device->vendor_id = read_le16(descriptor + 8U);
    device->product_id = read_le16(descriptor + 10U);
    device->device_class = descriptor[4];
    device->device_subclass = descriptor[5];
    device->device_protocol = descriptor[6];

    if (!parse_configuration(host, device, configuration, total_length)) {
        host->ops.release_device(host->ops.context, slot);
        memset(device, 0, sizeof(*device));
        return DAK_USB_MALFORMED_DESCRIPTOR;
    }
    if (!host->ops.set_configuration(host->ops.context, slot,
                                     device->configuration_value)) {
        host->ops.release_device(host->ops.context, slot);
        memset(device, 0, sizeof(*device));
        return DAK_USB_ENDPOINT_FAILURE;
    }

    for (uint8_t i = 0U; i < device->interface_count; ++i) {
        dak_usb_hid_interface *interface_info = &device->interfaces[i];
        size_t report_actual = 0U;
        if (interface_info->report_descriptor_length == 0U ||
            interface_info->report_descriptor_length > DAK_USB_MAX_REPORT_DESCRIPTOR) {
            host->ops.release_device(host->ops.context, slot);
            memset(device, 0, sizeof(*device));
            return DAK_USB_UNSUPPORTED_DEVICE;
        }
        memset(&setup, 0, sizeof(setup));
        setup.request_type = 0x81U;
        setup.request = USB_REQ_GET_DESCRIPTOR;
        setup.value = (uint16_t)((USB_DESCRIPTOR_REPORT << 8U));
        setup.index = interface_info->interface_number;
        setup.length = interface_info->report_descriptor_length;
        if (!control_read(host, slot, setup, interface_info->report_descriptor,
                          sizeof(interface_info->report_descriptor), &report_actual) ||
            report_actual != interface_info->report_descriptor_length) {
            host->ops.release_device(host->ops.context, slot);
            memset(device, 0, sizeof(*device));
            return DAK_USB_TRANSFER_FAILURE;
        }
        if (interface_info->subclass == 1U &&
            (interface_info->protocol == 1U || interface_info->protocol == 2U)) {
            memset(&setup, 0, sizeof(setup));
            setup.request_type = 0x21U;
            setup.request = USB_REQ_SET_PROTOCOL;
            setup.index = interface_info->interface_number;
            setup.value = 0U; /* boot protocol */
            setup.length = 0U;
            if (!control_read(host, slot, setup, NULL, 0U, &actual)) {
                host->ops.release_device(host->ops.context, slot);
                memset(device, 0, sizeof(*device));
                return DAK_USB_ENDPOINT_FAILURE;
            }
            setup.request = USB_REQ_SET_IDLE;
            setup.value = 0U;
            if (!control_read(host, slot, setup, NULL, 0U, &actual)) {
                host->ops.release_device(host->ops.context, slot);
                memset(device, 0, sizeof(*device));
                return DAK_USB_ENDPOINT_FAILURE;
            }
        }
        if (!host->ops.configure_interrupt_in(host->ops.context, slot,
                interface_info->endpoint_address, interface_info->max_packet_size,
                interface_info->interval)) {
            host->ops.release_device(host->ops.context, slot);
            memset(device, 0, sizeof(*device));
            return DAK_USB_ENDPOINT_FAILURE;
        }
    }

    device->active = 1U;
    if (host->ops.hid_interface_ready != NULL) {
        for (uint8_t i = 0U; i < device->interface_count; ++i)
            host->ops.hid_interface_ready(host->ops.context, device, &device->interfaces[i]);
    }
    if (device_out != NULL) *device_out = device;
    return DAK_USB_OK;
}

dak_usb_status dak_usb_disconnect_slot(dak_usb_host *host, uint8_t slot_id)
{
    dak_usb_device *device;
    if (host == NULL || host->initialized != 1U || slot_id == 0U)
        return DAK_USB_INVALID_ARGUMENT;
    device = find_slot(host, slot_id);
    if (device == NULL) return DAK_USB_DEVICE_NOT_FOUND;
    host->ops.release_device(host->ops.context, slot_id);
    memset(device, 0, sizeof(*device));
    return DAK_USB_OK;
}

const char *dak_usb_status_name(dak_usb_status status)
{
    switch (status) {
    case DAK_USB_OK: return "ok";
    case DAK_USB_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_USB_PORT_FAILURE: return "port-failure";
    case DAK_USB_TRANSFER_FAILURE: return "control-transfer-failure";
    case DAK_USB_MALFORMED_DESCRIPTOR: return "malformed-descriptor";
    case DAK_USB_UNSUPPORTED_DEVICE: return "unsupported-device";
    case DAK_USB_CAPACITY: return "capacity";
    case DAK_USB_ENDPOINT_FAILURE: return "endpoint-failure";
    case DAK_USB_DEVICE_NOT_FOUND: return "device-not-found";
    case DAK_USB_ALREADY_ENUMERATED: return "already-enumerated";
    default: return "unknown";
    }
}
