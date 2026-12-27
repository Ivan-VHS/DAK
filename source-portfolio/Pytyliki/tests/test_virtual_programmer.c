#include "virtual_programmer.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "CHECK failed at line %d: %s", __LINE__, #expression); \
        fputc('\n', stderr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static void test_geometry_and_erased_state(void) {
    uint8_t memory[64];
    pl_vprog_device device;
    size_t i;

    CHECK(pl_vprog_init(&device, memory, sizeof(memory), 16u, 32u) == PL_VPROG_OK);
    for (i = 0u; i < sizeof(memory); ++i) CHECK(memory[i] == 0xFFu);
    CHECK(device.revision == 0u);
    CHECK(pl_vprog_init(&device, memory, sizeof(memory), 24u, 32u) == PL_VPROG_INVALID_GEOMETRY);
    CHECK(pl_vprog_init(&device, memory, 63u, 16u, 32u) == PL_VPROG_INVALID_GEOMETRY);
    CHECK(pl_vprog_init(NULL, memory, sizeof(memory), 16u, 32u) == PL_VPROG_INVALID_ARGUMENT);
}

static void test_page_write_and_verify(void) {
    uint8_t memory[64];
    uint8_t output[4] = {0u};
    const uint8_t payload[] = {0xF0u, 0x0Fu, 0xAAu, 0x55u};
    const uint8_t mismatch[] = {0xF0u, 0x0Eu, 0xAAu, 0x55u};
    pl_vprog_device device;
    pl_vprog_report report;

    CHECK(pl_vprog_init(&device, memory, sizeof(memory), 16u, 32u) == PL_VPROG_OK);
    report = pl_vprog_write(&device, 3u, payload, sizeof(payload));
    CHECK(report.status == PL_VPROG_OK && report.revision == 1u);
    CHECK(pl_vprog_read(&device, 3u, output, sizeof(output)) == PL_VPROG_OK);
    CHECK(memcmp(output, payload, sizeof(payload)) == 0);
    report = pl_vprog_verify(&device, 3u, payload, sizeof(payload));
    CHECK(report.status == PL_VPROG_OK && report.mismatch_count == 0u);
    report = pl_vprog_verify(&device, 3u, mismatch, sizeof(mismatch));
    CHECK(report.status == PL_VPROG_VERIFY_MISMATCH);
    CHECK(report.mismatch_count == 1u && report.first_mismatch_offset == 4u);
}

static void test_flash_rules_and_atomic_rejection(void) {
    uint8_t memory[64];
    const uint8_t initial[] = {0xF0u, 0x0Fu};
    const uint8_t invalid[] = {0xE0u, 0xFFu};
    const uint8_t expected[] = {0xF0u, 0x0Fu};
    pl_vprog_device device;
    pl_vprog_report report;

    CHECK(pl_vprog_init(&device, memory, sizeof(memory), 16u, 32u) == PL_VPROG_OK);
    CHECK(pl_vprog_write(&device, 0u, initial, sizeof(initial)).status == PL_VPROG_OK);
    report = pl_vprog_write(&device, 0u, invalid, sizeof(invalid));
    CHECK(report.status == PL_VPROG_NEEDS_ERASE && report.offset == 1u);
    report = pl_vprog_verify(&device, 0u, expected, sizeof(expected));
    CHECK(report.status == PL_VPROG_OK);
    CHECK(pl_vprog_write(&device, 15u, initial, sizeof(initial)).status == PL_VPROG_PAGE_BOUNDARY);
    CHECK(pl_vprog_write(&device, 63u, initial, sizeof(initial)).status == PL_VPROG_OUT_OF_RANGE);
}

static void test_protected_ranges_and_erase_alignment(void) {
    uint8_t memory[64];
    const uint8_t payload[] = {0x00u, 0x00u};
    pl_vprog_device device;
    pl_vprog_report report;

    CHECK(pl_vprog_init(&device, memory, sizeof(memory), 16u, 32u) == PL_VPROG_OK);
    CHECK(pl_vprog_protect(&device, 40u, 4u) == PL_VPROG_OK);
    CHECK(device.revision == 1u);
    CHECK(pl_vprog_protect(&device, 42u, 2u) == PL_VPROG_INVALID_ARGUMENT);
    CHECK(pl_vprog_write(&device, 40u, payload, sizeof(payload)).status == PL_VPROG_PROTECTED);
    CHECK(pl_vprog_erase(&device, 32u, 32u).status == PL_VPROG_PROTECTED);
    CHECK(pl_vprog_erase(&device, 1u, 32u).status == PL_VPROG_MISALIGNED);

    CHECK(pl_vprog_write(&device, 0u, payload, sizeof(payload)).status == PL_VPROG_OK);
    report = pl_vprog_erase(&device, 0u, 32u);
    CHECK(report.status == PL_VPROG_OK && report.revision == 3u);
    CHECK(memory[0] == 0xFFu && memory[1] == 0xFFu);
}

static void test_diff_and_range_checks(void) {
    const uint8_t left[] = {1u, 2u, 3u, 4u, 5u};
    const uint8_t right[] = {1u, 9u, 3u, 8u, 5u};
    uint8_t memory[64];
    uint8_t output[2];
    pl_vprog_device device;
    pl_vprog_report report;

    report = pl_vprog_diff(left, right, sizeof(left));
    CHECK(report.status == PL_VPROG_VERIFY_MISMATCH);
    CHECK(report.mismatch_count == 2u && report.first_mismatch_offset == 1u);
    CHECK(pl_vprog_diff(NULL, right, sizeof(right)).status == PL_VPROG_INVALID_ARGUMENT);
    CHECK(pl_vprog_init(&device, memory, sizeof(memory), 16u, 32u) == PL_VPROG_OK);
    CHECK(pl_vprog_read(&device, 63u, output, sizeof(output)) == PL_VPROG_OUT_OF_RANGE);
    CHECK(pl_vprog_protect(&device, 63u, 2u) == PL_VPROG_OUT_OF_RANGE);
}

int main(void) {
    test_geometry_and_erased_state();
    test_page_write_and_verify();
    test_flash_rules_and_atomic_rejection();
    test_protected_ranges_and_erase_alignment();
    test_diff_and_range_checks();
    puts("Pytyliki virtual programmer tests passed.");
    return 0;
}
