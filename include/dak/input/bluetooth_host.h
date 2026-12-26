#ifndef DAK_INPUT_BLUETOOTH_HOST_H
#define DAK_INPUT_BLUETOOTH_HOST_H

#include <stddef.h>
#include <stdint.h>
#include "dak/input/bluetooth.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_BT_MAX_SCAN_RESULTS 32U
#define DAK_BT_MAX_ADV_DATA 240U
#define DAK_BT_HOGP_MAX_REPORTS 16U
#define DAK_BT_HOGP_MAX_REPORT_MAP 1024U

typedef enum dak_bt_host_status {
    DAK_BT_HOST_OK = 0,
    DAK_BT_HOST_INVALID_ARGUMENT = 1,
    DAK_BT_HOST_TRANSPORT_FAILURE = 2,
    DAK_BT_HOST_CONTROLLER_REJECTED = 3,
    DAK_BT_HOST_MALFORMED_EVENT = 4,
    DAK_BT_HOST_CAPACITY = 5,
    DAK_BT_HOST_NOT_READY = 6,
    DAK_BT_HOST_NOT_FOUND = 7,
    DAK_BT_HOST_UNSUPPORTED = 8
} dak_bt_host_status;

typedef struct dak_bt_usb_endpoints {
    uint8_t interface_number;
    uint8_t event_in;
    uint8_t acl_in;
    uint8_t acl_out;
    uint16_t event_packet_size;
    uint16_t acl_in_packet_size;
    uint16_t acl_out_packet_size;
    uint8_t event_interval;
} dak_bt_usb_endpoints;

typedef struct dak_bt_scan_result {
    uint8_t address[6];
    uint8_t address_type;
    int8_t rssi;
    uint8_t is_hid;
    uint8_t data_length;
    uint8_t advertising_data[DAK_BT_MAX_ADV_DATA];
    uint64_t last_seen_ns;
} dak_bt_scan_result;

typedef struct dak_bt_hci_ops {
    void *context;
    int (*send_command)(void *context, uint16_t opcode,
                        const uint8_t *parameters, size_t parameter_length);
    int (*send_acl)(void *context, uint16_t handle,
                    const uint8_t *payload, size_t payload_length);
    uint64_t (*clock_ns)(void *context);
} dak_bt_hci_ops;

typedef enum dak_bt_host_state {
    DAK_BT_HOST_OFF = 0,
    DAK_BT_HOST_RESET_PENDING = 1,
    DAK_BT_HOST_READY = 2,
    DAK_BT_HOST_SCAN_CONFIG_PENDING = 3,
    DAK_BT_HOST_SCANNING = 4,
    DAK_BT_HOST_CONNECTING = 5,
    DAK_BT_HOST_CONNECTED = 6,
    DAK_BT_HOST_FAILED = 7
} dak_bt_host_state;

typedef struct dak_bt_host {
    dak_bt_hci_ops ops;
    dak_bt_scan_result results[DAK_BT_MAX_SCAN_RESULTS];
    uint8_t public_address[6];
    uint16_t connection_handle;
    uint8_t state;
    uint8_t result_count;
    uint8_t scan_active;
    uint8_t initialized;
} dak_bt_host;

typedef void (*dak_bt_h4_packet_fn)(void *context, uint8_t packet_type,
                                    const uint8_t *packet, size_t packet_length);
typedef struct dak_bt_h4_stream {
    uint8_t packet_type;
    uint8_t header[4];
    uint8_t header_length;
    uint8_t header_received;
    uint16_t body_length;
    uint16_t body_received;
    uint8_t packet[1028];
    dak_bt_h4_packet_fn on_packet;
    void *context;
} dak_bt_h4_stream;

typedef enum dak_bt_hogp_state {
    DAK_BT_HOGP_IDLE = 0,
    DAK_BT_HOGP_WAIT_SERVICE = 1,
    DAK_BT_HOGP_WAIT_CHARACTERISTICS = 2,
    DAK_BT_HOGP_WAIT_REPORT_MAP = 3,
    DAK_BT_HOGP_WAIT_REPORT_DESCRIPTORS = 4,
    DAK_BT_HOGP_WAIT_CCCD_WRITE = 5,
    DAK_BT_HOGP_READY = 6,
    DAK_BT_HOGP_FAILED = 7
} dak_bt_hogp_state;

typedef struct dak_bt_hogp_report {
    uint16_t declaration_handle;
    uint16_t value_handle;
    uint16_t cccd_handle;
    uint16_t report_reference_handle;
    uint8_t properties;
    uint8_t report_id;
    uint8_t report_type;
} dak_bt_hogp_report;

typedef struct dak_bt_hogp {
    uint16_t service_start;
    uint16_t service_end;
    uint16_t report_map_handle;
    uint16_t report_map_offset;
    uint16_t descriptor_start;
    uint16_t descriptor_end;
    uint16_t pending_descriptor_uuid;
    uint16_t next_characteristic_handle;
    uint16_t pending_report_index;
    uint8_t state;
    uint8_t report_count;
    uint8_t request_pending;
    uint8_t reserved;
    size_t report_map_length;
    uint8_t report_map[DAK_BT_HOGP_MAX_REPORT_MAP];
    dak_bt_hogp_report reports[DAK_BT_HOGP_MAX_REPORTS];
} dak_bt_hogp;

dak_bt_host_status dak_bt_usb_find_hci_interface(
    const uint8_t *configuration, size_t configuration_length,
    uint8_t interface_number, dak_bt_usb_endpoints *endpoints_out);
dak_bt_host_status dak_bt_host_init(dak_bt_host *host, const dak_bt_hci_ops *ops);
dak_bt_host_status dak_bt_host_reset(dak_bt_host *host);
dak_bt_host_status dak_bt_host_start_scan(dak_bt_host *host);
dak_bt_host_status dak_bt_host_receive_event(
    dak_bt_host *host, const uint8_t *event, size_t event_length);
dak_bt_host_status dak_bt_host_connect_le(
    dak_bt_host *host, const dak_bt_scan_result *peer);
void dak_bt_h4_stream_init(dak_bt_h4_stream *stream,
                           dak_bt_h4_packet_fn callback, void *context);
dak_bt_host_status dak_bt_h4_stream_feed(
    dak_bt_h4_stream *stream, const uint8_t *bytes, size_t length);
dak_bt_host_status dak_bt_h4_encode_command(
    const uint8_t *command, size_t command_length,
    uint8_t *output, size_t output_capacity, size_t *output_length);

dak_bt_host_status dak_bt_hogp_begin(dak_bt_hogp *hogp);
dak_bt_host_status dak_bt_hogp_next_request(
    dak_bt_hogp *hogp, uint8_t *request, size_t request_capacity,
    size_t *request_length);
dak_bt_host_status dak_bt_hogp_receive(
    dak_bt_hogp *hogp, const uint8_t *response, size_t response_length);
dak_bt_host_status dak_bt_hogp_get_notification(
    const uint8_t *att_pdu, size_t pdu_length,
    uint16_t *report_handle, const uint8_t **report, size_t *report_length);

const char *dak_bt_host_status_name(dak_bt_host_status status);

#ifdef __cplusplus
}
#endif
#endif
