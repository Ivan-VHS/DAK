#include "dak/input/bluetooth.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

static void test_hci_connection_event(void)
{
    const uint8_t packet[] = {0x03U,0x0bU,0x00U,0x34U,0x12U,1U,2U,3U,4U,5U,6U,7U,8U};
    dak_bt_hci_event event;
    assert(dak_bt_parse_hci_event(packet, sizeof(packet), &event) == DAK_BT_OK);
    assert(event.event_code == 0x03U && event.status == 0U);
    assert(event.connection_handle == 0x0234U);
    assert(dak_bt_parse_hci_event(packet, sizeof(packet)-1U, &event) == DAK_BT_INVALID_PACKET);
}

static void test_classic_hid_request(void)
{
    const uint8_t packet[] = {
        0x01U,0x20U,0x0cU,0x00U, 0x08U,0x00U,0x01U,0x00U,
        0x02U,0x01U,0x04U,0x00U,0x13U,0x00U,0x40U,0x00U
    };
    dak_bt_l2cap_frame frame;
    uint16_t psm, cid;
    dak_bt_channel_kind kind;
    assert(dak_bt_parse_l2cap_acl(packet, sizeof(packet), &frame) == DAK_BT_OK);
    assert(frame.connection_handle == 1U && frame.channel_id == 1U);
    assert(dak_bt_parse_hid_connection_request(&frame, &psm, &cid, &kind) == DAK_BT_OK);
    assert(psm == 0x13U && cid == 0x40U && kind == DAK_BT_CHANNEL_HID_INTERRUPT);
    assert(dak_bt_classify_l2cap_channel(0x04U) == DAK_BT_CHANNEL_ATT);
}

static void test_att_notification(void)
{
    const uint8_t packet[] = {
        0x01U,0x20U,0x09U,0x00U,0x05U,0x00U,0x04U,0x00U,
        0x1bU,0x10U,0x00U,0xaaU,0xbbU
    };
    dak_bt_l2cap_frame frame;
    uint16_t handle;
    const uint8_t *value;
    size_t length;
    assert(dak_bt_parse_l2cap_acl(packet, sizeof(packet), &frame) == DAK_BT_OK);
    assert(dak_bt_parse_att_notification(&frame, &handle, &value, &length) == DAK_BT_OK);
    assert(handle == 0x10U && length == 2U && value[0] == 0xaaU);
}

int main(void)
{
    test_hci_connection_event();
    test_classic_hid_request();
    test_att_notification();
    return 0;
}
