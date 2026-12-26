#ifndef DAK_INPUT_BLUETOOTH_H
#define DAK_INPUT_BLUETOOTH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_bt_status {
    DAK_BT_OK = 0,
    DAK_BT_INVALID_ARGUMENT = 1,
    DAK_BT_INVALID_PACKET = 2,
    DAK_BT_UNSUPPORTED_PACKET = 3,
    DAK_BT_NOT_HID_CHANNEL = 4
} dak_bt_status;

typedef enum dak_bt_channel_kind {
    DAK_BT_CHANNEL_OTHER = 0,
    DAK_BT_CHANNEL_SIGNALING = 1,
    DAK_BT_CHANNEL_ATT = 2,
    DAK_BT_CHANNEL_SMP = 3,
    DAK_BT_CHANNEL_HID_CONTROL = 4,
    DAK_BT_CHANNEL_HID_INTERRUPT = 5
} dak_bt_channel_kind;

typedef struct dak_bt_hci_event {
    uint8_t event_code;
    uint8_t subevent_code;
    uint8_t status;
    uint16_t connection_handle;
    const uint8_t *parameters;
    size_t parameter_length;
} dak_bt_hci_event;

typedef struct dak_bt_l2cap_frame {
    uint16_t connection_handle;
    uint8_t packet_boundary;
    uint8_t broadcast;
    uint16_t channel_id;
    const uint8_t *payload;
    size_t payload_length;
} dak_bt_l2cap_frame;

/* HCI event body excludes the packet-type byte. */
dak_bt_status dak_bt_parse_hci_event(
    const uint8_t *packet, size_t packet_length, dak_bt_hci_event *event_out);

/* HCI ACL body excludes the packet-type byte. */
dak_bt_status dak_bt_parse_l2cap_acl(
    const uint8_t *packet, size_t packet_length, dak_bt_l2cap_frame *frame_out);

dak_bt_channel_kind dak_bt_classify_l2cap_channel(uint16_t channel_id);

/* Classic HID L2CAP Connection Request on signaling CID 0x0001. */
dak_bt_status dak_bt_parse_hid_connection_request(
    const dak_bt_l2cap_frame *frame, uint16_t *psm_out,
    uint16_t *source_cid_out, dak_bt_channel_kind *kind_out);

/* BLE ATT Handle Value Notification; report-map discovery is a separate step. */
dak_bt_status dak_bt_parse_att_notification(
    const dak_bt_l2cap_frame *frame, uint16_t *attribute_handle_out,
    const uint8_t **value_out, size_t *value_length_out);

#ifdef __cplusplus
}
#endif
#endif
