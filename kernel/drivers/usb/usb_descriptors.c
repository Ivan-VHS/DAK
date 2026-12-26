#include "usb_descriptors.h"

#include <string.h>

enum {
    USB_DESCRIPTOR_DEVICE = 1U,
    USB_DESCRIPTOR_CONFIGURATION = 2U,
    USB_DESCRIPTOR_INTERFACE = 4U,
    USB_DESCRIPTOR_ENDPOINT = 5U,
    USB_ENDPOINT_TRANSFER_CONTROL = 0U,
    USB_ENDPOINT_TRANSFER_ISOCHRONOUS = 1U,
    USB_ENDPOINT_TRANSFER_BULK = 2U,
    USB_ENDPOINT_TRANSFER_INTERRUPT = 3U
};

typedef struct DakUsbAlternateKey {
    uint8_t interface_number;
    uint8_t alternate_setting;
} DakUsbAlternateKey;

static uint16_t read_le16(const uint8_t *bytes)
{
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8U));
}

static bool endpoint_zero_packet_size_valid(uint8_t packet_size)
{
    return packet_size == 8U || packet_size == 16U || packet_size == 32U ||
        packet_size == 64U || packet_size == 9U;
}

static bool alternate_key_exists(
    const DakUsbAlternateKey *keys,
    size_t key_count,
    uint8_t interface_number,
    uint8_t alternate_setting
)
{
    size_t index;
    for (index = 0U; index < key_count; ++index) {
        if (keys[index].interface_number == interface_number &&
            keys[index].alternate_setting == alternate_setting) {
            return true;
        }
    }
    return false;
}

static bool interface_exists(
    const uint8_t *interfaces,
    size_t interface_count,
    uint8_t interface_number
)
{
    size_t index;
    for (index = 0U; index < interface_count; ++index) {
        if (interfaces[index] == interface_number) return true;
    }
    return false;
}

static bool endpoint_address_exists(
    const uint8_t *addresses,
    size_t address_count,
    uint8_t endpoint_address
)
{
    size_t index;
    for (index = 0U; index < address_count; ++index) {
        if (addresses[index] == endpoint_address) return true;
    }
    return false;
}

DakUsbStatus dak_usb_parse_device_descriptor(
    const uint8_t *bytes,
    size_t length,
    DakUsbDeviceDescriptor *descriptor
)
{
    DakUsbDeviceDescriptor parsed;

    if (bytes == NULL || descriptor == NULL) return DAK_USB_INVALID_ARGUMENT;
    if (length < DAK_USB_DEVICE_DESCRIPTOR_SIZE) return DAK_USB_TRUNCATED;
    if (bytes[0] != DAK_USB_DEVICE_DESCRIPTOR_SIZE ||
        bytes[1] != USB_DESCRIPTOR_DEVICE) {
        return DAK_USB_MALFORMED;
    }

    parsed.usb_bcd = read_le16(&bytes[2]);
    parsed.device_class = bytes[4];
    parsed.device_subclass = bytes[5];
    parsed.device_protocol = bytes[6];
    parsed.endpoint_zero_max_packet_size = bytes[7];
    parsed.vendor_id = read_le16(&bytes[8]);
    parsed.product_id = read_le16(&bytes[10]);
    parsed.device_bcd = read_le16(&bytes[12]);
    parsed.manufacturer_string = bytes[14];
    parsed.product_string = bytes[15];
    parsed.serial_number_string = bytes[16];
    parsed.configuration_count = bytes[17];

    if (parsed.usb_bcd == 0U || parsed.vendor_id == 0U ||
        parsed.product_id == 0U ||
        !endpoint_zero_packet_size_valid(parsed.endpoint_zero_max_packet_size) ||
        parsed.configuration_count == 0U) {
        return DAK_USB_MALFORMED;
    }

    *descriptor = parsed;
    return DAK_USB_OK;
}

DakUsbStatus dak_usb_parse_configuration(
    const uint8_t *bytes,
    size_t length,
    DakUsbConfigurationSummary *summary
)
{
    DakUsbAlternateKey alternate_keys[DAK_USB_MAX_ALTERNATE_SETTINGS];
    uint8_t interface_numbers[DAK_USB_MAX_INTERFACES];
    uint8_t endpoint_addresses[DAK_USB_MAX_ENDPOINTS_PER_ALTERNATE];
    size_t alternate_count = 0U;
    size_t interface_count = 0U;
    size_t endpoint_address_count = 0U;
    size_t offset;
    size_t total_length;
    size_t descriptor_count = 0U;
    uint16_t endpoint_count = 0U;
    uint8_t expected_endpoints = 0U;
    uint8_t observed_endpoints = 0U;
    bool have_interface = false;
    DakUsbConfigurationSummary parsed;

    if (bytes == NULL || summary == NULL) return DAK_USB_INVALID_ARGUMENT;
    if (length < DAK_USB_CONFIGURATION_HEADER_SIZE) return DAK_USB_TRUNCATED;
    if (bytes[0] != DAK_USB_CONFIGURATION_HEADER_SIZE ||
        bytes[1] != USB_DESCRIPTOR_CONFIGURATION) {
        return DAK_USB_MALFORMED;
    }

    total_length = (size_t)read_le16(&bytes[2]);
    if (total_length < DAK_USB_CONFIGURATION_HEADER_SIZE) return DAK_USB_MALFORMED;
    if (total_length > length) return DAK_USB_TRUNCATED;
    if (bytes[5] == 0U || (bytes[7] & 0x80U) == 0U ||
        (bytes[7] & 0x1fU) != 0U) {
        return DAK_USB_MALFORMED;
    }

    (void)memset(&parsed, 0, sizeof(parsed));
    parsed.total_length = (uint16_t)total_length;
    parsed.configuration_value = bytes[5];
    parsed.attributes = bytes[7];
    parsed.max_power_2ma = bytes[8];

    offset = DAK_USB_CONFIGURATION_HEADER_SIZE;
    while (offset < total_length) {
        const uint8_t descriptor_length = bytes[offset];
        const uint8_t descriptor_type = bytes[offset + 1U];

        if (descriptor_count >= DAK_USB_MAX_CONFIGURATION_DESCRIPTORS) {
            return DAK_USB_CAPACITY;
        }
        if (descriptor_length < 2U) return DAK_USB_MALFORMED;
        if ((size_t)descriptor_length > total_length - offset) return DAK_USB_TRUNCATED;
        ++descriptor_count;

        if (descriptor_type == USB_DESCRIPTOR_CONFIGURATION ||
            descriptor_type == USB_DESCRIPTOR_DEVICE) {
            return DAK_USB_MALFORMED;
        }

        if (descriptor_type == USB_DESCRIPTOR_INTERFACE) {
            const uint8_t interface_number = descriptor_length >= 3U ? bytes[offset + 2U] : 0U;
            const uint8_t alternate_setting = descriptor_length >= 4U ? bytes[offset + 3U] : 0U;

            if (descriptor_length < DAK_USB_INTERFACE_DESCRIPTOR_SIZE) {
                return DAK_USB_MALFORMED;
            }
            if (have_interface && observed_endpoints != expected_endpoints) {
                return DAK_USB_MALFORMED;
            }
            if (alternate_key_exists(alternate_keys, alternate_count,
                                     interface_number, alternate_setting)) {
                return DAK_USB_MALFORMED;
            }
            if (alternate_count >= DAK_USB_MAX_ALTERNATE_SETTINGS) {
                return DAK_USB_CAPACITY;
            }
            alternate_keys[alternate_count].interface_number = interface_number;
            alternate_keys[alternate_count].alternate_setting = alternate_setting;
            ++alternate_count;

            if (!interface_exists(interface_numbers, interface_count, interface_number)) {
                if (interface_count >= DAK_USB_MAX_INTERFACES) return DAK_USB_CAPACITY;
                interface_numbers[interface_count++] = interface_number;
            }

            expected_endpoints = bytes[offset + 4U];
            observed_endpoints = 0U;
            endpoint_address_count = 0U;
            have_interface = true;
        } else if (descriptor_type == USB_DESCRIPTOR_ENDPOINT) {
            uint8_t address;
            uint8_t attributes;
            uint16_t max_packet;
            uint8_t transfer_type;
            uint16_t payload_bytes;
            uint8_t additional_transactions;
            uint8_t interval;

            /* Validate the complete fixed record before reading any field. */
            if (descriptor_length < DAK_USB_ENDPOINT_DESCRIPTOR_SIZE) {
                return DAK_USB_MALFORMED;
            }
            if (!have_interface) return DAK_USB_MALFORMED;

            address = bytes[offset + 2U];
            attributes = bytes[offset + 3U];
            max_packet = read_le16(&bytes[offset + 4U]);
            transfer_type = (uint8_t)(attributes & 0x03U);
            payload_bytes = (uint16_t)(max_packet & 0x07ffU);
            additional_transactions = (uint8_t)((max_packet >> 11U) & 0x03U);
            interval = bytes[offset + 6U];
            if ((address & 0x70U) != 0U || (address & 0x0fU) == 0U ||
                transfer_type == USB_ENDPOINT_TRANSFER_CONTROL ||
                payload_bytes == 0U || payload_bytes > 1024U ||
                additional_transactions == 3U || (max_packet & 0xe000U) != 0U) {
                return DAK_USB_MALFORMED;
            }
            if (transfer_type != USB_ENDPOINT_TRANSFER_ISOCHRONOUS &&
                transfer_type != USB_ENDPOINT_TRANSFER_INTERRUPT &&
                additional_transactions != 0U) {
                return DAK_USB_MALFORMED;
            }
            if ((transfer_type == USB_ENDPOINT_TRANSFER_ISOCHRONOUS ||
                 transfer_type == USB_ENDPOINT_TRANSFER_INTERRUPT) && interval == 0U) {
                return DAK_USB_MALFORMED;
            }
            if (endpoint_address_exists(endpoint_addresses, endpoint_address_count, address)) {
                return DAK_USB_MALFORMED;
            }
            if (endpoint_address_count >= DAK_USB_MAX_ENDPOINTS_PER_ALTERNATE) {
                return DAK_USB_CAPACITY;
            }
            if (observed_endpoints == UINT8_MAX || endpoint_count == UINT16_MAX) {
                return DAK_USB_CAPACITY;
            }
            endpoint_addresses[endpoint_address_count++] = address;
            ++observed_endpoints;
            ++endpoint_count;
        }

        offset += (size_t)descriptor_length;
    }

    if (offset != total_length) return DAK_USB_MALFORMED;
    if (have_interface && observed_endpoints != expected_endpoints) return DAK_USB_MALFORMED;
    if (interface_count == 0U || interface_count != (size_t)bytes[4]) {
        return DAK_USB_MALFORMED;
    }

    parsed.descriptor_count = (uint16_t)descriptor_count;
    parsed.endpoint_count = endpoint_count;
    parsed.interface_count = (uint8_t)interface_count;
    parsed.alternate_setting_count = (uint8_t)alternate_count;
    *summary = parsed;
    return DAK_USB_OK;
}

DakUsbStatus dak_usb_descriptor_cursor_init(
    DakUsbDescriptorCursor *cursor,
    const uint8_t *bytes,
    size_t length
)
{
    size_t total_length;
    if (cursor == NULL || bytes == NULL) return DAK_USB_INVALID_ARGUMENT;
    if (length < DAK_USB_CONFIGURATION_HEADER_SIZE) return DAK_USB_TRUNCATED;
    if (bytes[0] != DAK_USB_CONFIGURATION_HEADER_SIZE ||
        bytes[1] != USB_DESCRIPTOR_CONFIGURATION) return DAK_USB_MALFORMED;
    total_length = (size_t)read_le16(&bytes[2]);
    if (total_length < DAK_USB_CONFIGURATION_HEADER_SIZE) return DAK_USB_MALFORMED;
    if (total_length > length) return DAK_USB_TRUNCATED;
    cursor->bytes = bytes;
    cursor->length = total_length;
    cursor->offset = 0U;
    return DAK_USB_OK;
}

DakUsbStatus dak_usb_descriptor_next(
    DakUsbDescriptorCursor *cursor,
    DakUsbDescriptorView *view,
    bool *has_value
)
{
    size_t next_offset;
    uint8_t descriptor_length;

    if (cursor == NULL || view == NULL || has_value == NULL || cursor->bytes == NULL) {
        return DAK_USB_INVALID_ARGUMENT;
    }
    *has_value = false;
    if (cursor->offset == cursor->length) return DAK_USB_OK;
    if (cursor->offset > cursor->length || cursor->length - cursor->offset < 2U) {
        return DAK_USB_MALFORMED;
    }

    descriptor_length = cursor->bytes[cursor->offset];
    if (descriptor_length < 2U) return DAK_USB_MALFORMED;
    if ((size_t)descriptor_length > cursor->length - cursor->offset) {
        return DAK_USB_TRUNCATED;
    }

    next_offset = cursor->offset + (size_t)descriptor_length;
    view->bytes = &cursor->bytes[cursor->offset];
    view->length = descriptor_length;
    view->type = cursor->bytes[cursor->offset + 1U];
    view->offset = cursor->offset;
    cursor->offset = next_offset;
    *has_value = true;
    return DAK_USB_OK;
}

const char *dak_usb_status_name(DakUsbStatus status)
{
    switch (status) {
        case DAK_USB_OK: return "ok";
        case DAK_USB_INVALID_ARGUMENT: return "invalid argument";
        case DAK_USB_TRUNCATED: return "truncated descriptor";
        case DAK_USB_MALFORMED: return "malformed descriptor";
        case DAK_USB_UNSUPPORTED: return "unsupported descriptor";
        case DAK_USB_CAPACITY: return "descriptor capacity exceeded";
        default: return "unknown USB status";
    }
}
