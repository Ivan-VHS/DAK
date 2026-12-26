#include "device_classes.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "check failed %s:%d: %s\n", __FILE__, __LINE__, #expr); \
    return 0; } } while (0)

static void put_le32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u);
    p[3] = (uint8_t)(value >> 24u);
}
static int test_pci_classification(void) {
    dak_device_id id = {0};
    id.bus = DAK_BUS_PCI;
    id.class_code = 0x01u; id.subclass = 0x08u; id.programming_interface = 0x02u;
    CHECK(dak_pci_classify(&id) == DAK_DEVICE_CLASS_NVME);
    id.subclass = 0x06u; id.programming_interface = 0x01u;
    CHECK(dak_pci_classify(&id) == DAK_DEVICE_CLASS_AHCI_SATA);
    id.class_code = 0x0cu; id.subclass = 0x03u; id.programming_interface = 0x30u;
    CHECK(dak_pci_classify(&id) == DAK_DEVICE_CLASS_USB_XHCI);
    id.class_code = 0x02u;
    CHECK(dak_pci_classify(&id) == DAK_DEVICE_CLASS_NETWORK);
    id.class_code = 0x03u;
    CHECK(dak_pci_classify(&id) == DAK_DEVICE_CLASS_DISPLAY);
    return 1;
}
static int test_usb_descriptor_parsing(void) {
    const uint8_t descriptors[] = {
        9, 2, 34, 0, 2, 1, 0, 0x80, 50,
        9, 4, 0, 0, 1, 3, 1, 1, 0,
        7, 5, 0x81, 3, 8, 0, 10,
        9, 4, 1, 0, 1, 8, 6, 80, 0,
        7, 5, 0x02, 2, 64, 0, 0
    };
    dak_usb_descriptor_summary summary;
    CHECK(dak_usb_parse_configuration(
        descriptors, sizeof(descriptors), &summary) == 1);
    CHECK(summary.total_length == sizeof(descriptors));
    CHECK(summary.interface_count == 2u);
    CHECK(summary.hid_interfaces == 1u);
    CHECK(summary.mass_storage_interfaces == 1u);
    CHECK((summary.class_mask & DAK_USB_CLASS_HID) != 0u);
    CHECK((summary.class_mask & DAK_USB_CLASS_MASS_STORAGE) != 0u);

    {
        uint8_t malformed[sizeof(descriptors)];
        memcpy(malformed, descriptors, sizeof(descriptors));
        malformed[9] = 1u;
        CHECK(dak_usb_parse_configuration(
            malformed, sizeof(malformed), &summary) == 0);
        memcpy(malformed, descriptors, sizeof(descriptors));
        malformed[2] = 0xffu;
        malformed[3] = 0xffu;
        CHECK(dak_usb_parse_configuration(
            malformed, sizeof(malformed), &summary) == 0);
    }
    return 1;
}

static int test_usb_alternate_settings_and_endpoint_rejections(void) {
    const uint8_t alternate_settings[] = {
        9, 2, 50, 0, 2, 1, 0, 0x80, 50,
        9, 4, 0, 0, 1, 3, 1, 1, 0,
        7, 5, 0x81, 2, 64, 0, 0,
        9, 4, 0, 1, 1, 3, 1, 1, 0,
        7, 5, 0x81, 2, 64, 0, 0,
        9, 4, 1, 0, 0, 8, 6, 80, 0
    };
    dak_usb_descriptor_summary summary;
    uint8_t malformed[sizeof(alternate_settings)];

    CHECK(dak_usb_parse_configuration(
        alternate_settings, sizeof(alternate_settings), &summary) == 1);
    CHECK(summary.interface_count == 2u);
    /* Alternate settings do not inflate the logical interface/class inventory. */
    CHECK(summary.hid_interfaces == 1u);
    CHECK(summary.mass_storage_interfaces == 1u);

    memcpy(malformed, alternate_settings, sizeof(malformed));
    malformed[27U + 3U] = 0U; /* Duplicate interface 0, alternate setting 0. */
    CHECK(dak_usb_parse_configuration(
        malformed, sizeof(malformed), &summary) == 0);

    {
        static const uint8_t short_endpoint[] = {
            9, 2, 20, 0, 1, 1, 0, 0x80, 50,
            9, 4, 0, 0, 1, 3, 1, 1, 0,
            2, 5
        };
        CHECK(dak_usb_parse_configuration(
            short_endpoint, sizeof(short_endpoint), &summary) == 0);
    }

    {
        static const uint8_t duplicate_endpoint[] = {
            9, 2, 32, 0, 1, 1, 0, 0x80, 50,
            9, 4, 0, 0, 2, 3, 1, 1, 0,
            7, 5, 0x81, 2, 64, 0, 0,
            7, 5, 0x81, 2, 64, 0, 0
        };
        CHECK(dak_usb_parse_configuration(
            duplicate_endpoint, sizeof(duplicate_endpoint), &summary) == 0);
    }

    {
        static const uint8_t endpoint_zero[] = {
            9, 2, 25, 0, 1, 1, 0, 0x80, 50,
            9, 4, 0, 0, 1, 3, 1, 1, 0,
            7, 5, 0x80, 2, 64, 0, 0
        };
        CHECK(dak_usb_parse_configuration(
            endpoint_zero, sizeof(endpoint_zero), &summary) == 0);
    }
    return 1;
}
static int test_usb_audio_and_hid_reports(void) {
    const uint8_t audio_descriptors[] = {
        9, 2, 18, 0, 1, 1, 0, 0x80, 50,
        9, 4, 0, 0, 0, 1, 1, 0, 0
    };
    const uint8_t hid_report[] = {
        0x05, 0x01,       /* Usage Page: Generic Desktop */
        0x09, 0x06,       /* Usage: Keyboard */
        0xa1, 0x01,       /* Application Collection */
        0x05, 0x07,       /* Usage Page: Keyboard */
        0x19, 0x00,       /* Usage Minimum */
        0x29, 0x65,       /* Usage Maximum */
        0x15, 0x00,       /* Logical Minimum */
        0x25, 0x01,       /* Logical Maximum */
        0x75, 0x01,       /* Report Size: 1 */
        0x95, 0x08,       /* Report Count: 8 */
        0x81, 0x02,       /* Input */
        0x95, 0x01,       /* Report Count: 1 */
        0x75, 0x08,       /* Report Size: 8 */
        0x81, 0x01,       /* Input */
        0xc0              /* End Collection */
    };
    dak_usb_descriptor_summary usb;
    dak_hid_report_summary hid;
    CHECK(dak_usb_parse_configuration(
        audio_descriptors, sizeof(audio_descriptors), &usb) == 1);
    CHECK(usb.audio_interfaces == 1u);
    CHECK(usb.audio_control_interfaces == 1u);
    CHECK(usb.audio_streaming_interfaces == 0u);
    CHECK(dak_hid_parse_report_descriptor(
        hid_report, sizeof(hid_report), &hid) == 1);
    CHECK(hid.collection_count == 1u);
    CHECK(hid.application_usage_page == 1u);
    CHECK(hid.application_usage == 6u);
    CHECK(hid.input_report_bits == 16u);
    CHECK(hid.output_report_bits == 0u);
    return 1;
}

static int test_xhci_capability_snapshot(void) {
    uint8_t registers[0x100] = {0};
    dak_xhci_capabilities caps;
    registers[0] = 0x20u;
    registers[2] = 0x10u;
    registers[3] = 0x01u;
    put_le32(registers + 4u, 0x02000420u); /* 32 slots, 4 interrupters, 2 ports */
    put_le32(registers + 0x10u, 0x4u); /* 64-byte contexts */
    put_le32(registers + 0x14u, 0x40u);
    put_le32(registers + 0x18u, 0x80u);
    CHECK(dak_xhci_validate_capabilities(registers, sizeof(registers), &caps) == 1);
    CHECK(caps.interface_version == 0x0110u);
    CHECK(caps.max_device_slots == 32u);
    CHECK(caps.max_interrupters == 4u);
    CHECK(caps.max_ports == 2u);
    CHECK(caps.context_size_64 == 1u);
    CHECK(caps.doorbell_offset == 0x40u);
    CHECK(caps.runtime_register_offset == 0x80u);
    CHECK(dak_xhci_validate_capabilities(registers, 0x50u, &caps) == 0);
    return 1;
}
int main(void) {
    if (!test_pci_classification() || !test_usb_descriptor_parsing() ||
        !test_usb_alternate_settings_and_endpoint_rejections() ||
        !test_usb_audio_and_hid_reports() ||
        !test_xhci_capability_snapshot()) return 1;
    puts("DAK device class and USB/xHCI descriptor tests passed");
    return 0;
}
