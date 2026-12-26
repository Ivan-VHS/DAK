#include "dak/input/bluetooth.h"

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8U));
}

dak_bt_status dak_bt_parse_hci_event(
    const uint8_t *packet, size_t length, dak_bt_hci_event *out)
{
    dak_bt_hci_event event;
    size_t parameters;

    if (packet == NULL || out == NULL) return DAK_BT_INVALID_ARGUMENT;
    if (length < 2U) return DAK_BT_INVALID_PACKET;
    parameters = packet[1];
    if (parameters != length - 2U) return DAK_BT_INVALID_PACKET;

    event.event_code = packet[0];
    event.subevent_code = 0U;
    event.status = 0U;
    event.connection_handle = 0U;
    event.parameters = packet + 2U;
    event.parameter_length = parameters;

    switch (event.event_code) {
    case 0x03U: /* Classic Connection Complete */
        if (parameters != 11U) return DAK_BT_INVALID_PACKET;
        event.status = packet[2];
        event.connection_handle = (uint16_t)(read_le16(packet + 3U) & 0x0fffU);
        break;
    case 0x05U: /* Disconnection Complete */
        if (parameters != 4U) return DAK_BT_INVALID_PACKET;
        event.status = packet[2];
        event.connection_handle = (uint16_t)(read_le16(packet + 3U) & 0x0fffU);
        break;
    case 0x0eU: /* Command Complete */
        if (parameters < 3U) return DAK_BT_INVALID_PACKET;
        break;
    case 0x0fU: /* Command Status */
        if (parameters != 4U) return DAK_BT_INVALID_PACKET;
        event.status = packet[2];
        break;
    case 0x3eU: /* LE Meta Event */
        if (parameters < 1U) return DAK_BT_INVALID_PACKET;
        event.subevent_code = packet[2];
        if (event.subevent_code == 0x01U) {
            if (parameters != 19U) return DAK_BT_INVALID_PACKET;
            event.status = packet[3];
            event.connection_handle = (uint16_t)(read_le16(packet + 4U) & 0x0fffU);
        } else if (event.subevent_code == 0x0aU) {
            if (parameters != 31U) return DAK_BT_INVALID_PACKET;
            event.status = packet[3];
            event.connection_handle = (uint16_t)(read_le16(packet + 4U) & 0x0fffU);
        }
        break;
    default:
        break; /* Unknown events remain inspectable after generic length checks. */
    }
    *out = event;
    return DAK_BT_OK;
}

dak_bt_status dak_bt_parse_l2cap_acl(
    const uint8_t *packet, size_t length, dak_bt_l2cap_frame *out)
{
    dak_bt_l2cap_frame frame;
    uint16_t acl_length;
    uint16_t l2cap_length;

    if (packet == NULL || out == NULL) return DAK_BT_INVALID_ARGUMENT;
    if (length < 8U) return DAK_BT_INVALID_PACKET;
    acl_length = read_le16(packet + 2U);
    if ((size_t)acl_length != length - 4U || acl_length < 4U)
        return DAK_BT_INVALID_PACKET;
    l2cap_length = read_le16(packet + 4U);
    if ((size_t)l2cap_length != (size_t)acl_length - 4U)
        return DAK_BT_INVALID_PACKET;

    frame.connection_handle = (uint16_t)(read_le16(packet) & 0x0fffU);
    frame.packet_boundary = (uint8_t)((packet[1] >> 4U) & 0x03U);
    frame.broadcast = (uint8_t)((packet[1] >> 6U) & 0x03U);
    frame.channel_id = read_le16(packet + 6U);
    frame.payload = packet + 8U;
    frame.payload_length = l2cap_length;
    *out = frame;
    return DAK_BT_OK;
}

dak_bt_channel_kind dak_bt_classify_l2cap_channel(uint16_t cid)
{
    switch (cid) {
    case 0x0001U: return DAK_BT_CHANNEL_SIGNALING;
    case 0x0004U: return DAK_BT_CHANNEL_ATT;
    case 0x0006U: return DAK_BT_CHANNEL_SMP;
    default: return DAK_BT_CHANNEL_OTHER;
    }
}

dak_bt_status dak_bt_parse_hid_connection_request(
    const dak_bt_l2cap_frame *frame, uint16_t *psm_out,
    uint16_t *source_cid_out, dak_bt_channel_kind *kind_out)
{
    uint16_t psm;
    dak_bt_channel_kind kind;

    if (frame == NULL || psm_out == NULL || source_cid_out == NULL || kind_out == NULL)
        return DAK_BT_INVALID_ARGUMENT;
    if (frame->channel_id != 0x0001U || frame->payload == NULL ||
        frame->payload_length != 8U) return DAK_BT_INVALID_PACKET;
    if (frame->payload[0] != 0x02U) return DAK_BT_UNSUPPORTED_PACKET;
    if (read_le16(frame->payload + 2U) != 4U) return DAK_BT_INVALID_PACKET;

    psm = read_le16(frame->payload + 4U);
    if (psm == 0x0011U) kind = DAK_BT_CHANNEL_HID_CONTROL;
    else if (psm == 0x0013U) kind = DAK_BT_CHANNEL_HID_INTERRUPT;
    else return DAK_BT_NOT_HID_CHANNEL;

    *psm_out = psm;
    *source_cid_out = read_le16(frame->payload + 6U);
    *kind_out = kind;
    return DAK_BT_OK;
}

dak_bt_status dak_bt_parse_att_notification(
    const dak_bt_l2cap_frame *frame, uint16_t *handle_out,
    const uint8_t **value_out, size_t *length_out)
{
    if (frame == NULL || handle_out == NULL || value_out == NULL || length_out == NULL)
        return DAK_BT_INVALID_ARGUMENT;
    if (frame->channel_id != 0x0004U || frame->payload == NULL ||
        frame->payload_length < 4U) return DAK_BT_INVALID_PACKET;
    if (frame->payload[0] != 0x1bU) return DAK_BT_UNSUPPORTED_PACKET;
    *handle_out = read_le16(frame->payload + 1U);
    if (*handle_out == 0U) return DAK_BT_INVALID_PACKET;
    *value_out = frame->payload + 3U;
    *length_out = frame->payload_length - 3U;
    return DAK_BT_OK;
}
