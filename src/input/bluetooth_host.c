#include "dak/input/bluetooth_host.h"

#include <string.h>

#define USB_DESC_CONFIGURATION 2U
#define USB_DESC_INTERFACE 4U
#define USB_DESC_ENDPOINT 5U
#define USB_CLASS_WIRELESS 0xe0U
#define USB_SUBCLASS_RF 0x01U
#define USB_PROTOCOL_BLUETOOTH 0x01U
#define USB_ENDPOINT_BULK 2U
#define USB_ENDPOINT_INTERRUPT 3U

#define HCI_OP_RESET 0x0c03U
#define HCI_OP_SET_EVENT_MASK 0x0c01U
#define HCI_OP_LE_SET_EVENT_MASK 0x2001U
#define HCI_OP_LE_SET_SCAN_PARAMETERS 0x200bU
#define HCI_OP_LE_SET_SCAN_ENABLE 0x200cU
#define HCI_OP_LE_CREATE_CONNECTION 0x200dU

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8U));
}

static uint64_t now_ns(dak_bt_host *host)
{
    uint64_t value = host->ops.clock_ns != NULL
        ? host->ops.clock_ns(host->ops.context) : 1U;
    return value == 0U ? 1U : value;
}

static int send_command(dak_bt_host *host, uint16_t opcode,
                        const uint8_t *parameters, size_t length)
{
    return length <= 255U &&
        host->ops.send_command(host->ops.context, opcode, parameters, length);
}

dak_bt_host_status dak_bt_usb_find_hci_interface(
    const uint8_t *bytes, size_t length, uint8_t wanted_interface,
    dak_bt_usb_endpoints *out)
{
    size_t offset = 0U;
    int found = 0;
    uint8_t current_interface = 0xffU;
    uint8_t active = 0U;
    dak_bt_usb_endpoints result;
    if (bytes == NULL || out == NULL || length < 9U)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    memset(&result, 0, sizeof(result));

    while (offset + 2U <= length) {
        uint8_t item_length = bytes[offset];
        uint8_t item_type = bytes[offset + 1U];
        if (item_length < 2U || (size_t)item_length > length - offset)
            return DAK_BT_HOST_MALFORMED_EVENT;
        if (item_type == USB_DESC_CONFIGURATION) {
            if (item_length < 9U) return DAK_BT_HOST_MALFORMED_EVENT;
        } else if (item_type == USB_DESC_INTERFACE) {
            if (item_length < 9U) return DAK_BT_HOST_MALFORMED_EVENT;
            current_interface = bytes[offset + 2U];
            active = (uint8_t)(current_interface == wanted_interface &&
                bytes[offset + 5U] == USB_CLASS_WIRELESS &&
                bytes[offset + 6U] == USB_SUBCLASS_RF &&
                bytes[offset + 7U] == USB_PROTOCOL_BLUETOOTH);
            if (active != 0U) {
                result.interface_number = current_interface;
                found = 1;
            }
        } else if (item_type == USB_DESC_ENDPOINT && active != 0U) {
            if (item_length < 7U) return DAK_BT_HOST_MALFORMED_EVENT;
            uint8_t address = bytes[offset + 2U];
            uint8_t attributes = bytes[offset + 3U] & 0x03U;
            uint16_t packet_size = read_le16(bytes + offset + 4U) & 0x07ffU;
            if (packet_size == 0U) return DAK_BT_HOST_MALFORMED_EVENT;
            if ((address & 0x80U) != 0U && attributes == USB_ENDPOINT_INTERRUPT) {
                result.event_in = address;
                result.event_packet_size = packet_size;
                result.event_interval = bytes[offset + 6U];
            } else if ((address & 0x80U) != 0U && attributes == USB_ENDPOINT_BULK) {
                result.acl_in = address;
                result.acl_in_packet_size = packet_size;
            } else if ((address & 0x80U) == 0U && attributes == USB_ENDPOINT_BULK) {
                result.acl_out = address;
                result.acl_out_packet_size = packet_size;
            }
        }
        offset += item_length;
    }
    if (offset != length) return DAK_BT_HOST_MALFORMED_EVENT;
    if (found == 0 || result.event_in == 0U ||
        result.acl_in == 0U || result.acl_out == 0U)
        return DAK_BT_HOST_NOT_FOUND;
    *out = result;
    return DAK_BT_HOST_OK;
}

dak_bt_host_status dak_bt_host_init(dak_bt_host *host, const dak_bt_hci_ops *ops)
{
    if (host == NULL || ops == NULL || ops->send_command == NULL)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    memset(host, 0, sizeof(*host));
    host->ops = *ops;
    host->initialized = 1U;
    host->state = DAK_BT_HOST_OFF;
    return DAK_BT_HOST_OK;
}

dak_bt_host_status dak_bt_host_reset(dak_bt_host *host)
{
    if (host == NULL || host->initialized != 1U)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    if (!send_command(host, HCI_OP_RESET, NULL, 0U)) {
        host->state = DAK_BT_HOST_FAILED;
        return DAK_BT_HOST_TRANSPORT_FAILURE;
    }
    host->state = DAK_BT_HOST_RESET_PENDING;
    host->scan_active = 0U;
    host->result_count = 0U;
    return DAK_BT_HOST_OK;
}

static int command_complete(const dak_bt_hci_event *event,
                            uint16_t opcode, uint8_t *status)
{
    if (event->event_code != 0x0eU || event->parameter_length < 4U)
        return 0;
    if (read_le16(event->parameters + 1U) != opcode) return 0;
    *status = event->parameters[3U];
    return 1;
}

static uint8_t advertisement_has_hid_service(const uint8_t *data, size_t length)
{
    size_t offset = 0U;
    while (offset < length) {
        uint8_t field_length = data[offset];
        if (field_length == 0U) break;
        if ((size_t)field_length > length - offset - 1U) return 0U;
        uint8_t type = data[offset + 1U];
        if ((type == 0x02U || type == 0x03U) && field_length >= 3U) {
            for (size_t i = 2U; i + 1U < (size_t)field_length + 1U; i += 2U) {
                if (read_le16(data + offset + i) == 0x1812U) return 1U;
            }
        }
        offset += (size_t)field_length + 1U;
    }
    return 0U;
}

static void store_advertisement(
    dak_bt_host *host, uint8_t event_type, uint8_t address_type,
    const uint8_t address[6], const uint8_t *data,
    uint8_t data_length, int8_t rssi)
{
    size_t index = DAK_BT_MAX_SCAN_RESULTS;
    for (size_t i = 0U; i < host->result_count; ++i) {
        if (host->results[i].address_type == address_type &&
            memcmp(host->results[i].address, address, 6U) == 0) {
            index = i;
            break;
        }
    }
    if (index == DAK_BT_MAX_SCAN_RESULTS) {
        if (host->result_count >= DAK_BT_MAX_SCAN_RESULTS) return;
        index = host->result_count++;
    }
    dak_bt_scan_result *result = &host->results[index];
    memset(result, 0, sizeof(*result));
    memcpy(result->address, address, 6U);
    result->address_type = address_type;
    result->rssi = rssi;
    result->data_length = data_length > DAK_BT_MAX_ADV_DATA
        ? DAK_BT_MAX_ADV_DATA : data_length;
    memcpy(result->advertising_data, data, result->data_length);
    result->is_hid = advertisement_has_hid_service(
        result->advertising_data, result->data_length);
    result->last_seen_ns = now_ns(host);
    (void)event_type;
}

dak_bt_host_status dak_bt_host_start_scan(dak_bt_host *host)
{
    static const uint8_t le_event_mask[8] = {
        0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0xffU, 0x1fU
    };
    static const uint8_t scan_parameters[7] = {
        0x01U, 0x60U, 0x00U, 0x30U, 0x00U, 0x00U, 0x00U
    };
    static const uint8_t scan_enable[2] = {0x01U, 0x00U};
    if (host == NULL || host->initialized != 1U)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    if (host->state != DAK_BT_HOST_READY)
        return DAK_BT_HOST_NOT_READY;
    if (!send_command(host, HCI_OP_LE_SET_EVENT_MASK, le_event_mask,
                      sizeof(le_event_mask)) ||
        !send_command(host, HCI_OP_LE_SET_SCAN_PARAMETERS, scan_parameters,
                      sizeof(scan_parameters)) ||
        !send_command(host, HCI_OP_LE_SET_SCAN_ENABLE, scan_enable,
                      sizeof(scan_enable))) {
        return DAK_BT_HOST_TRANSPORT_FAILURE;
    }
    host->state = DAK_BT_HOST_SCANNING;
    host->scan_active = 1U;
    return DAK_BT_HOST_OK;
}

dak_bt_host_status dak_bt_host_receive_event(
    dak_bt_host *host, const uint8_t *packet, size_t length)
{
    dak_bt_hci_event event;
    dak_bt_status parsed;
    uint8_t status = 0U;
    if (host == NULL || host->initialized != 1U || packet == NULL)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    parsed = dak_bt_parse_hci_event(packet, length, &event);
    if (parsed != DAK_BT_OK) return DAK_BT_HOST_MALFORMED_EVENT;

    if (command_complete(&event, HCI_OP_RESET, &status)) {
        if (status != 0U) {
            host->state = DAK_BT_HOST_FAILED;
            return DAK_BT_HOST_CONTROLLER_REJECTED;
        }
        static const uint8_t event_mask[8] = {
            0xffU, 0xffU, 0xfbU, 0xffU, 0x07U, 0xf8U, 0xbfU, 0x3dU
        };
        if (!send_command(host, HCI_OP_SET_EVENT_MASK, event_mask,
                          sizeof(event_mask))) return DAK_BT_HOST_TRANSPORT_FAILURE;
        host->state = DAK_BT_HOST_READY;
        return DAK_BT_HOST_OK;
    }
    if (event.event_code == 0x0fU) {
        if (event.status != 0U) return DAK_BT_HOST_CONTROLLER_REJECTED;
        return DAK_BT_HOST_OK;
    }
    if (event.event_code == 0x3eU && event.subevent_code == 0x02U) {
        const uint8_t *p = event.parameters;
        size_t remaining = event.parameter_length;
        if (remaining < 2U) return DAK_BT_HOST_MALFORMED_EVENT;
        uint8_t reports = p[1];
        size_t offset = 2U;
        for (uint8_t i = 0U; i < reports; ++i) {
            if (offset + 10U > remaining) return DAK_BT_HOST_MALFORMED_EVENT;
            uint8_t report_type = p[offset++];
            uint8_t address_type = p[offset++];
            const uint8_t *address = p + offset;
            offset += 6U;
            uint8_t data_length = p[offset++];
            if ((size_t)data_length + 1U > remaining - offset)
                return DAK_BT_HOST_MALFORMED_EVENT;
            const uint8_t *data = p + offset;
            offset += data_length;
            int8_t rssi = (int8_t)p[offset++];
            store_advertisement(host, report_type, address_type, address,
                                data, data_length, rssi);
        }
        return DAK_BT_HOST_OK;
    }
    if (event.event_code == 0x3eU && event.subevent_code == 0x01U &&
        event.parameter_length >= 19U) {
        uint8_t result_status = event.parameters[1U];
        if (result_status != 0U) return DAK_BT_HOST_CONTROLLER_REJECTED;
        host->connection_handle = (uint16_t)(read_le16(event.parameters + 2U) & 0x0fffU);
        host->state = DAK_BT_HOST_CONNECTED;
        host->scan_active = 0U;
        return DAK_BT_HOST_OK;
    }
    return DAK_BT_HOST_OK;
}

dak_bt_host_status dak_bt_host_connect_le(
    dak_bt_host *host, const dak_bt_scan_result *peer)
{
    uint8_t parameters[25];
    if (host == NULL || peer == NULL || host->initialized != 1U)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    if (host->state != DAK_BT_HOST_SCANNING && host->state != DAK_BT_HOST_READY)
        return DAK_BT_HOST_NOT_READY;
    memset(parameters, 0, sizeof(parameters));
    parameters[0] = 0x60U; parameters[1] = 0x00U; /* scan interval */
    parameters[2] = 0x30U; parameters[3] = 0x00U; /* scan window */
    parameters[4] = 0x00U; /* initiator filter policy */
    parameters[5] = peer->address_type;
    memcpy(parameters + 6U, peer->address, 6U);
    parameters[12] = 0x00U; /* own address type */
    parameters[13] = 0x18U; parameters[14] = 0x00U; /* connection interval min */
    parameters[15] = 0x28U; parameters[16] = 0x00U; /* connection interval max */
    parameters[17] = 0x00U; parameters[18] = 0x00U; /* latency */
    parameters[19] = 0xc8U; parameters[20] = 0x00U; /* supervision timeout */
    parameters[21] = 0x00U; parameters[22] = 0x00U; /* event length min */
    parameters[23] = 0x00U; parameters[24] = 0x00U; /* event length max */
    if (!send_command(host, HCI_OP_LE_CREATE_CONNECTION, parameters,
                      sizeof(parameters)))
        return DAK_BT_HOST_TRANSPORT_FAILURE;
    host->state = DAK_BT_HOST_CONNECTING;
    return DAK_BT_HOST_OK;
}

void dak_bt_h4_stream_init(
    dak_bt_h4_stream *stream, dak_bt_h4_packet_fn callback, void *context)
{
    if (stream == NULL) return;
    memset(stream, 0, sizeof(*stream));
    stream->on_packet = callback;
    stream->context = context;
}

dak_bt_host_status dak_bt_h4_stream_feed(
    dak_bt_h4_stream *stream, const uint8_t *bytes, size_t length)
{
    if (stream == NULL || (length != 0U && bytes == NULL) ||
        stream->on_packet == NULL) return DAK_BT_HOST_INVALID_ARGUMENT;
    for (size_t i = 0U; i < length; ++i) {
        uint8_t byte = bytes[i];
        if (stream->packet_type == 0U) {
            if (byte != 0x04U && byte != 0x02U)
                return DAK_BT_HOST_UNSUPPORTED;
            stream->packet_type = byte;
            stream->header_length = byte == 0x04U ? 2U : 4U;
            stream->header_received = 0U;
            stream->body_length = 0U;
            stream->body_received = 0U;
            continue;
        }
        if (stream->header_received < stream->header_length) {
            stream->header[stream->header_received++] = byte;
            if (stream->header_received == stream->header_length) {
                if (stream->packet_type == 0x04U)
                    stream->body_length = stream->header[1];
                else
                    stream->body_length = read_le16(stream->header + 2U);
                if ((size_t)stream->header_length + stream->body_length >
                    sizeof(stream->packet)) {
                    stream->packet_type = 0U;
                    return DAK_BT_HOST_CAPACITY;
                }
                memcpy(stream->packet, stream->header, stream->header_length);
                if (stream->body_length == 0U) {
                    stream->on_packet(stream->context, stream->packet_type,
                                      stream->packet, stream->header_length);
                    stream->packet_type = 0U;
                }
            }
            continue;
        }
        stream->packet[stream->header_length + stream->body_received++] = byte;
        if (stream->body_received == stream->body_length) {
            size_t packet_length = (size_t)stream->header_length + stream->body_length;
            stream->on_packet(stream->context, stream->packet_type,
                              stream->packet, packet_length);
            stream->packet_type = 0U;
            stream->header_received = 0U;
            stream->body_length = 0U;
            stream->body_received = 0U;
        }
    }
    return DAK_BT_HOST_OK;
}

dak_bt_host_status dak_bt_h4_encode_command(
    const uint8_t *command, size_t command_length,
    uint8_t *output, size_t capacity, size_t *output_length)
{
    if (command == NULL || output == NULL || output_length == NULL ||
        command_length < 3U || command_length > 258U ||
        capacity < command_length + 1U || command[2] != command_length - 3U)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    output[0] = 0x01U;
    memcpy(output + 1U, command, command_length);
    *output_length = command_length + 1U;
    return DAK_BT_HOST_OK;
}

dak_bt_host_status dak_bt_hogp_begin(dak_bt_hogp *hogp)
{
    if (hogp == NULL) return DAK_BT_HOST_INVALID_ARGUMENT;
    memset(hogp, 0, sizeof(*hogp));
    hogp->state = DAK_BT_HOGP_WAIT_SERVICE;
    return DAK_BT_HOST_OK;
}

dak_bt_host_status dak_bt_hogp_next_request(
    dak_bt_hogp *hogp, uint8_t *request, size_t capacity, size_t *length)
{
    if (hogp == NULL || request == NULL || length == NULL)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    *length = 0U;
    if (hogp->request_pending != 0U) return DAK_BT_HOST_NOT_READY;
    switch (hogp->state) {
    case DAK_BT_HOGP_WAIT_SERVICE:
        if (capacity < 7U) return DAK_BT_HOST_CAPACITY;
        request[0] = 0x10U;
        request[1] = 0x01U; request[2] = 0x00U;
        request[3] = 0xffU; request[4] = 0xffU;
        request[5] = 0x00U; request[6] = 0x28U;
        *length = 7U;
        break;
    case DAK_BT_HOGP_WAIT_CHARACTERISTICS:
        if (capacity < 7U) return DAK_BT_HOST_CAPACITY;
        request[0] = 0x08U;
        request[1] = (uint8_t)hogp->service_start;
        request[2] = (uint8_t)(hogp->service_start >> 8U);
        request[3] = (uint8_t)hogp->service_end;
        request[4] = (uint8_t)(hogp->service_end >> 8U);
        request[5] = 0x03U; request[6] = 0x28U;
        *length = 7U;
        break;
    case DAK_BT_HOGP_WAIT_REPORT_MAP:
        if (capacity < 3U || hogp->report_map_handle == 0U)
            return DAK_BT_HOST_CAPACITY;
        request[0] = hogp->report_map_offset == 0U ? 0x0aU : 0x0cU;
        request[1] = (uint8_t)hogp->report_map_handle;
        request[2] = (uint8_t)(hogp->report_map_handle >> 8U);
        if (hogp->report_map_offset != 0U) {
            if (capacity < 5U) return DAK_BT_HOST_CAPACITY;
            request[3] = (uint8_t)hogp->report_map_offset;
            request[4] = (uint8_t)(hogp->report_map_offset >> 8U);
            *length = 5U;
        } else {
            *length = 3U;
        }
        break;
    case DAK_BT_HOGP_WAIT_REPORT_DESCRIPTORS:
        if (hogp->pending_report_index >= hogp->report_count ||
            capacity < 7U) return DAK_BT_HOST_CAPACITY;
        {
            dak_bt_hogp_report *report = &hogp->reports[hogp->pending_report_index];
            request[0] = 0x08U;
            request[1] = (uint8_t)hogp->descriptor_start;
            request[2] = (uint8_t)(hogp->descriptor_start >> 8U);
            request[3] = (uint8_t)hogp->descriptor_end;
            request[4] = (uint8_t)(hogp->descriptor_end >> 8U);
            request[5] = (uint8_t)hogp->pending_descriptor_uuid;
            request[6] = (uint8_t)(hogp->pending_descriptor_uuid >> 8U);
            *length = 7U;
            (void)report;
        }
        break;
    case DAK_BT_HOGP_WAIT_CCCD_WRITE:
        if (hogp->pending_report_index >= hogp->report_count || capacity < 5U)
            return DAK_BT_HOST_CAPACITY;
        {
            dak_bt_hogp_report *report = &hogp->reports[hogp->pending_report_index];
            if (report->cccd_handle == 0U) return DAK_BT_HOST_UNSUPPORTED;
            request[0] = 0x12U;
            request[1] = (uint8_t)report->cccd_handle;
            request[2] = (uint8_t)(report->cccd_handle >> 8U);
            request[3] = 0x01U; request[4] = 0x00U;
            *length = 5U;
        }
        break;
    default:
        return hogp->state == DAK_BT_HOGP_READY
            ? DAK_BT_HOST_OK : DAK_BT_HOST_NOT_READY;
    }
    hogp->request_pending = 1U;
    return DAK_BT_HOST_OK;
}

static int uuid_matches(const uint8_t *value, uint16_t uuid)
{
    return read_le16(value) == uuid;
}

dak_bt_host_status dak_bt_hogp_receive(
    dak_bt_hogp *hogp, const uint8_t *pdu, size_t length)
{
    if (hogp == NULL || pdu == NULL || length == 0U)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    hogp->request_pending = 0U;
    if (pdu[0] == 0x01U && length >= 5U) {
        hogp->state = DAK_BT_HOGP_FAILED;
        return DAK_BT_HOST_NOT_FOUND;
    }
    switch (hogp->state) {
    case DAK_BT_HOGP_WAIT_SERVICE:
        if (pdu[0] != 0x11U || length < 8U || pdu[1] < 6U)
            return DAK_BT_HOST_MALFORMED_EVENT;
        {
            size_t entry_size = pdu[1];
            if (entry_size < 6U || (length - 2U) % entry_size != 0U)
                return DAK_BT_HOST_HOST_MALFORMED_EVENT;
            for (size_t offset = 2U; offset + entry_size <= length; offset += entry_size) {
                if (entry_size == 6U && uuid_matches(pdu + offset + 4U, 0x1812U)) {
                    hogp->service_start = read_le16(pdu + offset);
                    hogp->service_end = read_le16(pdu + offset + 2U);
                    if (hogp->service_start == 0U ||
                        hogp->service_end < hogp->service_start)
                        return DAK_BT_HOST_MALFORMED_EVENT;
                    hogp->state = DAK_BT_HOGP_WAIT_CHARACTERISTICS;
                    return DAK_BT_HOST_OK;
                }
            }
        }
        hogp->state = DAK_BT_HOGP_FAILED;
        return DAK_BT_HOST_NOT_FOUND;

    case DAK_BT_HOGP_WAIT_CHARACTERISTICS:
        if (pdu[0] != 0x09U || length < 9U || pdu[1] < 7U)
            return DAK_BT_HOST_MALFORMED_EVENT;
        {
            size_t entry_size = pdu[1];
            uint16_t next_decl = (uint16_t)(hogp->service_end + 1U);
            if (entry_size < 7U || (length - 2U) % entry_size != 0U)
                return DAK_BT_HOST_MALFORMED_EVENT;
            for (size_t offset = 2U; offset + entry_size <= length; offset += entry_size) {
                uint16_t declaration_handle = read_le16(pdu + offset);
                uint8_t properties = pdu[offset + 2U];
                uint16_t value_handle = read_le16(pdu + offset + 3U);
                uint16_t uuid = read_le16(pdu + offset + 5U);
                if (uuid == 0x2a4bU) hogp->report_map_handle = value_handle;
                if (uuid == 0x2a4dU && (properties & 0x10U) != 0U) {
                    if (hogp->report_count >= DAK_BT_HOGP_MAX_REPORTS)
                        return DAK_BT_HOST_CAPACITY;
                    dak_bt_hogp_report *report = &hogp->reports[hogp->report_count++];
                    report->declaration_handle = declaration_handle;
                    report->value_handle = value_handle;
                    report->properties = properties;
                    if (hogp->next_characteristic_handle == 0U ||
                        declaration_handle < hogp->next_characteristic_handle)
                        hogp->next_characteristic_handle = declaration_handle;
                }
                if (uuid == 0x2a4dU && declaration_handle > hogp->next_characteristic_handle)
                    next_decl = declaration_handle;
            }
            if (hogp->report_map_handle == 0U || hogp->report_count == 0U)
                return DAK_BT_HOST_NOT_FOUND;
            hogp->report_map_offset = 0U;
            hogp->state = DAK_BT_HOGP_WAIT_REPORT_MAP;
            (void)next_decl;
            return DAK_BT_HOST_OK;
        }

    case DAK_BT_HOGP_WAIT_REPORT_MAP:
        if (pdu[0] != 0x0bU || length < 2U)
            return DAK_BT_HOST_MALFORMED_EVENT;
        if (length - 1U > DAK_BT_HOGP_MAX_REPORT_MAP - hogp->report_map_length)
            return DAK_BT_HOST_CAPACITY;
        memcpy(hogp->report_map + hogp->report_map_length, pdu + 1U, length - 1U);
        hogp->report_map_length += length - 1U;
        if (length == 23U) {
            hogp->report_map_offset = (uint16_t)hogp->report_map_length;
            return DAK_BT_HOST_OK;
        }
        hogp->pending_report_index = 0U;
        hogp->state = DAK_BT_HOGP_WAIT_REPORT_DESCRIPTORS;
        if (hogp->reports[0].value_handle == UINT16_MAX) return DAK_BT_HOST_UNSUPPORTED;
        /* Descriptor discovery begins immediately after the report value handle. */
        hogp->descriptor_start = (uint16_t)(hogp->reports[0].value_handle + 1U);
        hogp->descriptor_end = hogp->service_end;
        hogp->pending_descriptor_uuid = 0x2902U;
        return DAK_BT_HOST_OK;

    case DAK_BT_HOGP_WAIT_REPORT_DESCRIPTORS:
        if (pdu[0] != 0x09U || length < 4U || pdu[1] < 4U)
            return DAK_BT_HOST_MALFORMED_EVENT;
        {
            size_t entry_size = pdu[1];
            if ((length - 2U) % entry_size != 0U) return DAK_BT_HOST_MALFORMED_EVENT;
            for (size_t offset = 2U; offset + entry_size <= length; offset += entry_size) {
                uint16_t handle = read_le16(pdu + offset);
                uint16_t uuid = read_le16(pdu + offset + 2U);
                dak_bt_hogp_report *report = &hogp->reports[hogp->pending_report_index];
                if (uuid == 0x2902U) report->cccd_handle = handle;
                if (uuid == 0x2908U) report->report_reference_handle = handle;
            }
            if (hogp->reports[hogp->pending_report_index].cccd_handle == 0U)
                return DAK_BT_HOST_UNSUPPORTED;
            hogp->state = DAK_BT_HOGP_WAIT_CCCD_WRITE;
            return DAK_BT_HOST_OK;
        }

    case DAK_BT_HOGP_WAIT_CCCD_WRITE:
        if (pdu[0] != 0x13U || length != 1U)
            return DAK_BT_HOST_MALFORMED_EVENT;
        if (hogp->pending_report_index + 1U < hogp->report_count) {
            ++hogp->pending_report_index;
            hogp->descriptor_start = (uint16_t)(
                hogp->reports[hogp->pending_report_index].value_handle + 1U);
            hogp->descriptor_end = hogp->service_end;
            hogp->pending_descriptor_uuid = 0x2902U;
            hogp->state = DAK_BT_HOGP_WAIT_REPORT_DESCRIPTORS;
        } else {
            hogp->state = DAK_BT_HOGP_READY;
        }
        return DAK_BT_HOST_OK;

    default:
        return DAK_BT_HOST_NOT_READY;
    }
}

dak_bt_host_status dak_bt_hogp_get_notification(
    const uint8_t *pdu, size_t length,
    uint16_t *handle, const uint8_t **report, size_t *report_length)
{
    if (pdu == NULL || handle == NULL || report == NULL || report_length == NULL)
        return DAK_BT_HOST_INVALID_ARGUMENT;
    if (length < 4U || pdu[0] != 0x1bU) return DAK_BT_HOST_MALFORMED_EVENT;
    *handle = read_le16(pdu + 1U);
    if (*handle == 0U) return DAK_BT_HOST_MALFORMED_EVENT;
    *report = pdu + 3U;
    *report_length = length - 3U;
    return DAK_BT_HOST_OK;
}

const char *dak_bt_host_status_name(dak_bt_host_status status)
{
    switch (status) {
    case DAK_BT_HOST_OK: return "ok";
    case DAK_BT_HOST_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_BT_HOST_TRANSPORT_FAILURE: return "transport-failure";
    case DAK_BT_HOST_CONTROLLER_REJECTED: return "controller-rejected";
    case DAK_BT_HOST_MALFORMED_EVENT: return "malformed-event";
    case DAK_BT_HOST_CAPACITY: return "capacity";
    case DAK_BT_HOST_NOT_READY: return "not-ready";
    case DAK_BT_HOST_NOT_FOUND: return "not-found";
    case DAK_BT_HOST_UNSUPPORTED: return "unsupported";
    default: return "unknown";
    }
}
