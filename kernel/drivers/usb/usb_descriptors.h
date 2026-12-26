#ifndef DAK_USB_DESCRIPTORS_H
#define DAK_USB_DESCRIPTORS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_USB_DEVICE_DESCRIPTOR_SIZE 18U
#define DAK_USB_CONFIGURATION_HEADER_SIZE 9U
#define DAK_USB_INTERFACE_DESCRIPTOR_SIZE 9U
#define DAK_USB_ENDPOINT_DESCRIPTOR_SIZE 7U
#define DAK_USB_MAX_INTERFACES 32U
#define DAK_USB_MAX_ALTERNATE_SETTINGS 128U
#define DAK_USB_MAX_ENDPOINTS_PER_ALTERNATE 30U
#define DAK_USB_MAX_CONFIGURATION_DESCRIPTORS 256U

typedef enum DakUsbStatus {
    DAK_USB_OK = 0,
    DAK_USB_INVALID_ARGUMENT,
    DAK_USB_TRUNCATED,
    DAK_USB_MALFORMED,
    DAK_USB_UNSUPPORTED,
    DAK_USB_CAPACITY
} DakUsbStatus;

typedef struct DakUsbDeviceDescriptor {
    uint16_t usb_bcd;
    uint16_t vendor_id;
    uint16_t product_id;
    uint16_t device_bcd;
    uint8_t device_class;
    uint8_t device_subclass;
    uint8_t device_protocol;
    uint8_t endpoint_zero_max_packet_size;
    uint8_t manufacturer_string;
    uint8_t product_string;
    uint8_t serial_number_string;
    uint8_t configuration_count;
} DakUsbDeviceDescriptor;

typedef struct DakUsbConfigurationSummary {
    uint16_t total_length;
    uint16_t descriptor_count;
    uint16_t endpoint_count;
    uint8_t configuration_value;
    uint8_t interface_count;
    uint8_t alternate_setting_count;
    uint8_t attributes;
    uint8_t max_power_2ma;
} DakUsbConfigurationSummary;

typedef struct DakUsbDescriptorView {
    const uint8_t *bytes;
    uint8_t length;
    uint8_t type;
    size_t offset;
} DakUsbDescriptorView;

typedef struct DakUsbDescriptorCursor {
    const uint8_t *bytes;
    size_t length;
    size_t offset;
} DakUsbDescriptorCursor;

/* Decode a standard USB device descriptor without retaining caller memory. */
DakUsbStatus dak_usb_parse_device_descriptor(
    const uint8_t *bytes,
    size_t length,
    DakUsbDeviceDescriptor *descriptor
);

/*
 * Validate one complete configuration descriptor and summarize its interfaces
 * and endpoints. Unknown class-specific descriptors are preserved by the input
 * buffer and skipped structurally; they are never interpreted or executed.
 */
DakUsbStatus dak_usb_parse_configuration(
    const uint8_t *bytes,
    size_t length,
    DakUsbConfigurationSummary *summary
);

/*
 * Iterate an already validated descriptor stream. Each returned view borrows
 * the caller's buffer; the caller must keep it alive until iteration ends.
 */
DakUsbStatus dak_usb_descriptor_cursor_init(
    DakUsbDescriptorCursor *cursor,
    const uint8_t *bytes,
    size_t length
);

DakUsbStatus dak_usb_descriptor_next(
    DakUsbDescriptorCursor *cursor,
    DakUsbDescriptorView *view,
    bool *has_value
);

const char *dak_usb_status_name(DakUsbStatus status);

#ifdef __cplusplus
}
#endif

#endif
