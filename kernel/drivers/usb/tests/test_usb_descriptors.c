#include "usb_descriptors.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static const uint8_t valid_device[] = {
    18U, 1U, 0x00U, 0x02U, 0U, 0U, 0U, 64U,
    0x34U, 0x12U, 0x78U, 0x56U, 0x00U, 0x01U,
    1U, 2U, 3U, 1U
};

static const uint8_t valid_configuration[] = {
    9U, 2U, 32U, 0U, 1U, 1U, 0U, 0x80U, 50U,
    9U, 4U, 0U, 0U, 2U, 3U, 1U, 1U, 0U,
    7U, 5U, 0x81U, 3U, 8U, 0U, 10U,
    7U, 5U, 0x02U, 3U, 8U, 0U, 10U
};

static const uint8_t alternate_configuration[] = {
    9U, 2U, 50U, 0U, 2U, 1U, 0U, 0x80U, 25U,
    9U, 4U, 0U, 0U, 1U, 0xffU, 0U, 0U, 0U,
    7U, 5U, 0x81U, 2U, 64U, 0U, 0U,
    9U, 4U, 0U, 1U, 1U, 0xffU, 0U, 0U, 0U,
    7U, 5U, 0x82U, 2U, 64U, 0U, 0U,
    9U, 4U, 1U, 0U, 0U, 0xffU, 0U, 0U, 0U
};

static int test_device_descriptor(void)
{
    DakUsbDeviceDescriptor descriptor;
    CHECK(dak_usb_parse_device_descriptor(
        valid_device, sizeof(valid_device), &descriptor) == DAK_USB_OK);
    CHECK(descriptor.usb_bcd == 0x0200U);
    CHECK(descriptor.vendor_id == 0x1234U);
    CHECK(descriptor.product_id == 0x5678U);
    CHECK(descriptor.configuration_count == 1U);
    CHECK(dak_usb_parse_device_descriptor(
        valid_device, 17U, &descriptor) == DAK_USB_TRUNCATED);

    {
        uint8_t invalid[sizeof(valid_device)];
        (void)memcpy(invalid, valid_device, sizeof(invalid));
        invalid[0] = 17U;
        CHECK(dak_usb_parse_device_descriptor(
            invalid, sizeof(invalid), &descriptor) == DAK_USB_MALFORMED);
        (void)memcpy(invalid, valid_device, sizeof(invalid));
        invalid[8] = 0U;
        invalid[9] = 0U;
        CHECK(dak_usb_parse_device_descriptor(
            invalid, sizeof(invalid), &descriptor) == DAK_USB_MALFORMED);
        (void)memcpy(invalid, valid_device, sizeof(invalid));
        invalid[7] = 0U;
        CHECK(dak_usb_parse_device_descriptor(
            invalid, sizeof(invalid), &descriptor) == DAK_USB_MALFORMED);
    }
    CHECK(dak_usb_parse_device_descriptor(NULL, sizeof(valid_device), &descriptor) ==
          DAK_USB_INVALID_ARGUMENT);
    return 1;
}

static int test_configuration_summary(void)
{
    DakUsbConfigurationSummary summary;
    CHECK(dak_usb_parse_configuration(
        valid_configuration, sizeof(valid_configuration), &summary) == DAK_USB_OK);
    CHECK(summary.total_length == sizeof(valid_configuration));
    CHECK(summary.configuration_value == 1U);
    CHECK(summary.interface_count == 1U);
    CHECK(summary.alternate_setting_count == 1U);
    CHECK(summary.endpoint_count == 2U);
    CHECK(summary.descriptor_count == 3U);

    CHECK(dak_usb_parse_configuration(
        alternate_configuration, sizeof(alternate_configuration), &summary) == DAK_USB_OK);
    CHECK(summary.interface_count == 2U);
    CHECK(summary.alternate_setting_count == 3U);
    CHECK(summary.endpoint_count == 2U);
    CHECK(summary.descriptor_count == 5U);
    return 1;
}

static int test_malformed_streams(void)
{
    DakUsbConfigurationSummary summary;
    uint8_t invalid[sizeof(valid_configuration)];

    CHECK(dak_usb_parse_configuration(valid_configuration, 8U, &summary) == DAK_USB_TRUNCATED);

    (void)memcpy(invalid, valid_configuration, sizeof(invalid));
    invalid[2] = 0xffU;
    invalid[3] = 0xffU;
    CHECK(dak_usb_parse_configuration(invalid, sizeof(invalid), &summary) == DAK_USB_TRUNCATED);

    (void)memcpy(invalid, valid_configuration, sizeof(invalid));
    invalid[4] = 2U;
    CHECK(dak_usb_parse_configuration(invalid, sizeof(invalid), &summary) == DAK_USB_MALFORMED);

    (void)memcpy(invalid, valid_configuration, sizeof(invalid));
    invalid[18U + 2U] = 0x80U;
    CHECK(dak_usb_parse_configuration(invalid, sizeof(invalid), &summary) == DAK_USB_MALFORMED);

    (void)memcpy(invalid, valid_configuration, sizeof(invalid));
    invalid[18U + 7U + 2U] = 0x80U;
    CHECK(dak_usb_parse_configuration(invalid, sizeof(invalid), &summary) == DAK_USB_MALFORMED);

    (void)memcpy(invalid, valid_configuration, sizeof(invalid));
    invalid[18U] = 1U;
    CHECK(dak_usb_parse_configuration(invalid, sizeof(invalid), &summary) == DAK_USB_MALFORMED);

    {
        /* A short endpoint descriptor must be rejected before any field read. */
        static const uint8_t short_endpoint[] = {
            9U, 2U, 20U, 0U, 1U, 1U, 0U, 0x80U, 50U,
            9U, 4U, 0U, 0U, 1U, 0xffU, 0U, 0U, 0U,
            2U, 5U
        };
        CHECK(dak_usb_parse_configuration(
            short_endpoint, sizeof(short_endpoint), &summary) == DAK_USB_MALFORMED);
    }

    CHECK(dak_usb_parse_configuration(NULL, sizeof(valid_configuration), &summary) ==
          DAK_USB_INVALID_ARGUMENT);
    return 1;
}

static int test_interface_and_endpoint_boundaries(void)
{
    DakUsbConfigurationSummary summary;
    uint8_t invalid[sizeof(valid_configuration)];

    (void)memcpy(invalid, valid_configuration, sizeof(invalid));
    invalid[9U + 4U] = 3U;
    CHECK(dak_usb_parse_configuration(invalid, sizeof(invalid), &summary) == DAK_USB_MALFORMED);

    (void)memcpy(invalid, valid_configuration, sizeof(invalid));
    invalid[25U + 3U] = 0U;
    CHECK(dak_usb_parse_configuration(invalid, sizeof(invalid), &summary) == DAK_USB_MALFORMED);

    (void)memcpy(invalid, valid_configuration, sizeof(invalid));
    invalid[25U + 4U] = 0U;
    invalid[25U + 5U] = 0U;
    CHECK(dak_usb_parse_configuration(invalid, sizeof(invalid), &summary) == DAK_USB_MALFORMED);

    (void)memcpy(invalid, valid_configuration, sizeof(invalid));
    invalid[25U + 2U] = invalid[18U + 2U];
    CHECK(dak_usb_parse_configuration(invalid, sizeof(invalid), &summary) == DAK_USB_MALFORMED);
    return 1;
}

static int test_descriptor_cursor(void)
{
    DakUsbDescriptorCursor cursor;
    DakUsbDescriptorView view;
    bool has_value = false;
    size_t count = 0U;

    CHECK(dak_usb_descriptor_cursor_init(
        &cursor, valid_configuration, sizeof(valid_configuration)) == DAK_USB_OK);
    do {
        CHECK(dak_usb_descriptor_next(&cursor, &view, &has_value) == DAK_USB_OK);
        if (has_value) {
            CHECK(view.length >= 2U);
            CHECK(view.bytes[0] == view.length);
            ++count;
        }
    } while (has_value);
    CHECK(count == 4U);
    CHECK(cursor.offset == sizeof(valid_configuration));
    CHECK(dak_usb_descriptor_next(NULL, &view, &has_value) == DAK_USB_INVALID_ARGUMENT);
    return 1;
}

int main(void)
{
    if (!test_device_descriptor() || !test_configuration_summary() ||
        !test_malformed_streams() || !test_interface_and_endpoint_boundaries() ||
        !test_descriptor_cursor()) {
        return 1;
    }
    puts("Duck USB descriptor contract tests passed");
    return 0;
}
