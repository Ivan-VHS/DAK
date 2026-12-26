#ifndef DAK_USB_HOST_H
#define DAK_USB_HOST_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_USB_MAX_DEVICES 32U
#define DAK_USB_MAX_INTERFACES 16U
#define DAK_USB_MAX_REPORT_DESCRIPTOR 1024U
#define DAK_USB_MAX_CONFIGURATION 4096U

typedef enum dak_usb_status {
    DAK_USB_OK = 0,
    DAK_USB_INVALID_ARGUMENT = 1,
    DAK_USB_PORT_FAILURE = 2,
    DAK_USB_TRANSFER_FAILURE = 3,
    DAK_USB_MALFORMED_DESCRIPTOR = 4,
    DAK_USB_UNSUPPORTED_DEVICE = 5,
    DAK_USB_CAPACITY = 6,
    DAK_USB_ENDPOINT_FAILURE = 7,
    DAK_USB_DEVICE_NOT_FOUND = 8,
    DAK_USB_ALREADY_ENUMERATED = 9
} dak_usb_status;

typedef struct dak_usb_setup_packet {
    uint8_t request_type;
    uint8_t request;
    uint16_t value;
    uint16_t index;
    uint16_t length;
} dak_usb_setup_packet;

typedef struct dak_usb_hid_interface {
    uint8_t interface_number;
    uint8_t subclass;
    uint8_t protocol;
    uint8_t endpoint_address;
    uint16_t max_packet_size;
    uint8_t interval;
    uint16_t report_descriptor_length;
    uint8_t report_descriptor[DAK_USB_MAX_REPORT_DESCRIPTOR];
} dak_usb_hid_interface;

typedef struct dak_usb_device {
    uint32_t device_id;
    uint8_t port_number;
    uint8_t slot_id;
    uint8_t usb_address;
    uint8_t configuration_value;
    uint16_t vendor_id;
    uint16_t product_id;
    uint8_t device_class;
    uint8_t device_subclass;
    uint8_t device_protocol;
    uint8_t active;
    uint8_t interface_count;
    dak_usb_hid_interface interfaces[DAK_USB_MAX_INTERFACES];
} dak_usb_device;

typedef struct dak_usb_host_ops {
    void *context;
    int (*reset_port)(void *context, uint8_t port, uint8_t *speed_id);
    int (*control_transfer)(void *context, uint8_t slot_id,
                        const dak_usb_setup_packet *setup,
                        void *data, size_t data_capacity, size_t *actual_length);
    int (*assign_address)(void *context, uint8_t port, uint8_t speed_id,
                          uint8_t initial_max_packet0, uint8_t *slot_id,
                          uint8_t *usb_address);
    int (*update_endpoint0)(void *context, uint8_t slot_id,
                            uint8_t max_packet0);
    int (*set_configuration)(void *context, uint8_t slot_id, uint8_t configuration);
    int (*configure_interrupt_in)(void *context, uint8_t slot_id,
                                  uint8_t endpoint_address,
                                  uint16_t max_packet_size, uint8_t interval);
    void (*release_device)(void *context, uint8_t slot_id);
    void (*hid_interface_ready)(void *context, const dak_usb_device *device,
                                const dak_usb_hid_interface *interface_info);
} dak_usb_host_ops;

typedef struct dak_usb_host {
    dak_usb_host_ops ops;
    dak_usb_device devices[DAK_USB_MAX_DEVICES];
    uint32_t next_device_id;
    uint32_t initialized;
} dak_usb_host;

dak_usb_status dak_usb_host_init(dak_usb_host *host, const dak_usb_host_ops *ops);
dak_usb_status dak_usb_enumerate_port(dak_usb_host *host, uint8_t port_number,
                                      dak_usb_device **device_out);
dak_usb_status dak_usb_disconnect_slot(dak_usb_host *host, uint8_t slot_id);
const char *dak_usb_status_name(dak_usb_status status);

#ifdef __cplusplus
}
#endif
#endif
