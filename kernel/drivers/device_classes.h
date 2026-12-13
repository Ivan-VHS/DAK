#ifndef DAK_KERNEL_DEVICE_CLASSES_H
#define DAK_KERNEL_DEVICE_CLASSES_H

#include <stddef.h>
#include <stdint.h>

#include "device.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_device_class {
    DAK_DEVICE_CLASS_UNKNOWN = 0,
    DAK_DEVICE_CLASS_USB_XHCI = 1,
    DAK_DEVICE_CLASS_USB_EHCI = 2,
    DAK_DEVICE_CLASS_NVME = 3,
    DAK_DEVICE_CLASS_AHCI_SATA = 4,
    DAK_DEVICE_CLASS_NETWORK = 5,
    DAK_DEVICE_CLASS_DISPLAY = 6,
    DAK_DEVICE_CLASS_HDA = 7,
    DAK_DEVICE_CLASS_OTHER_AUDIO = 8,
    DAK_DEVICE_CLASS_BRIDGE = 9
} dak_device_class;

enum {
    DAK_USB_CLASS_AUDIO = 1u << 0,
    DAK_USB_CLASS_NETWORK = 1u << 1,
    DAK_USB_CLASS_HID = 1u << 2,
    DAK_USB_CLASS_MASS_STORAGE = 1u << 3,
    DAK_USB_CLASS_HUB = 1u << 4
};

typedef struct dak_usb_descriptor_summary {
    uint16_t total_length;
    uint8_t interface_count;
    uint8_t audio_interfaces;
    uint8_t audio_control_interfaces;
    uint8_t audio_streaming_interfaces;
    uint8_t network_interfaces;
    uint8_t hid_interfaces;
    uint8_t mass_storage_interfaces;
    uint8_t hub_interfaces;
    uint8_t reserved;
    uint32_t class_mask;
} dak_usb_descriptor_summary;

#define DAK_HID_MAX_REPORT_IDS 16u

typedef struct dak_hid_report_summary {
    uint16_t application_usage_page;
    uint16_t application_usage;
    uint32_t input_report_bits;
    uint32_t output_report_bits;
    uint32_t feature_report_bits;
    uint8_t report_id_count;
    uint8_t report_ids[DAK_HID_MAX_REPORT_IDS];
    uint8_t collection_count;
    uint8_t has_report_ids;
} dak_hid_report_summary;

typedef struct dak_xhci_capabilities {
    uint16_t interface_version;
    uint8_t capability_length;
    uint8_t max_device_slots;
    uint16_t max_interrupters;
    uint8_t max_ports;
    uint8_t context_size_64;
    uint32_t doorbell_offset;
    uint32_t runtime_register_offset;
} dak_xhci_capabilities;

dak_device_class dak_pci_classify(const dak_device_id *id);

/* Parses a USB configuration descriptor set; malformed lengths fail closed. */
int dak_usb_parse_configuration(
    const void *descriptor_bytes,
    size_t available_length,
    dak_usb_descriptor_summary *summary
);

/*
 * Validates an xHCI capability-register snapshot before a driver maps or
 * writes operational registers. This is discovery/validation, not startup.
 */
/* Parses HID short/long items and validates collection/report boundaries. */
int dak_hid_parse_report_descriptor(
    const void *descriptor_bytes,
    size_t descriptor_length,
    dak_hid_report_summary *summary
);

int dak_xhci_validate_capabilities(
    const void *capability_registers,
    size_t mapped_mmio_length,
    dak_xhci_capabilities *capabilities
);

#ifdef __cplusplus
}
#endif

#endif
