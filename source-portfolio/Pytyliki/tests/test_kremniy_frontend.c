#include "kremniy_frontend.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const char valid_source[] =
    "module test.boot\n"
    "target x86_64 {\n"
    " isa x86_64; abi sysv64; model LP64; endian little;\n"
    " mode freestanding; no_alloc;\n"
    "}\n"
    "type Header = struct align(8) {\n"
    " magic: u32 @offset(0);\n"
    " version: u16 @offset(4);\n"
    " flags: u16 @offset(6);\n"
    " address: u64 @offset(8);\n"
    "};\n"
    "type Queue = [4] u16;\n"
    "region ram: phys<u8> at 0x1000 size 4096 align 4096 rw;\n"
    "region uart: mmio<u32> at 0xfee00000 size 4096 align 4 device_rw;\n"
    "region kernel_heap: virt<u64> at 0xffff800000100000 size 4096 align 4096 rw;\n"
    "region ports: port<u8> at 0x3f8 size 8 align 1 device_rw;\n"
    "region dma_buffer: dma<u64> at 0x800000 size 4096 align 8 rw;\n"
    "irq handler uart_irq vector 36 bounded no_block no_alloc;\n"
    "barrier memory seq_cst;\n"
    "contract size_ok: sizeof(Header) == 16;\n"
    "contract align_ok: alignof(Header) == 8;\n"
    "contract offset_ok: offsetof(Header, flags) == 6;\n"
    "contract explicit_assert: static_assert(sizeof(Header) >= 16);\n"
    "contract array_size: sizeof(Queue) == 8;\n";

static const char invalid_assert[] =
    "module test.fail\n"
    "target x86_64 { isa x86_64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n"
    "type Value = struct { item: u32 @offset(0); };\n"
    "contract wrong_size: static_assert(sizeof(Value) == 8);\n";

static const char invalid_unknown_field[] =
    "module test.bad\n"
    "target x86_64 { isa x86_64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n"
    "type Value = struct { item: u32 @offset(0); };\n"
    "contract bad_field: offsetof(Value, missing) == 0;\n";

static const char invalid_region_overlap[] =
    "module test.region\n"
    "target x86_64 { isa x86_64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n"
    "region first: phys<u8> at 0x1000 size 4096 align 4096 rw;\n"
    "region second: phys<u8> at 0x1800 size 1024 align 4 rw;\n";

static const char invalid_phys_mmio_alias[] =
    "module test.alias\n"
    "target x86_64 { isa x86_64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n"
    "region ram: phys<u8> at 0xfee00000 size 4096 align 4096 rw;\n"
    "region device: mmio<u32> at 0xfee00000 size 4096 align 4 device_rw;\n";

static const char invalid_reserved_irq[] =
    "module test.reserved_irq\n"
    "target x86_64 { isa x86_64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n"
    "irq handler exception_alias vector 14 bounded no_block no_alloc;\n";

static const char invalid_port_range[] =
    "module test.port\n"
    "target x86_64 { isa x86_64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n"
    "region ports: port<u8> at 0xffff size 2 align 1 device_rw;\n";

static const char invalid_irq_vector[] =
    "module test.irq\n"
    "target x86_64 { isa x86_64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n"
    "irq handler first vector 40 bounded no_block no_alloc;\n"
    "irq handler second vector 40 bounded no_block no_alloc;\n";

static const char invalid_barrier[] =
    "module test.barrier\n"
    "target x86_64 { isa x86_64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n"
    "barrier memory consume;\n";

static const char invalid_target[] =
    "module test.target\n"
    "target aarch64 { isa aarch64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n";


static void append_format(char *buffer, size_t capacity, size_t *length,
                          const char *format, ...) {
    va_list arguments;
    int written;
    assert(*length < capacity);
    va_start(arguments, format);
    written = vsnprintf(buffer + *length, capacity - *length, format, arguments);
    va_end(arguments);
    assert(written >= 0);
    assert((size_t)written < capacity - *length);
    *length += (size_t)written;
}

static void test_expanded_hardware_table_capacities(void) {
    static const char prefix[] =
        "module test.capacity\n"
        "target x86_64 { isa x86_64; abi sysv64; model LP64; endian little; mode freestanding; no_alloc; }\n";
    char source[KREMNIY_MAX_SOURCE_BYTES + 1u];
    size_t length;
    uint32_t index;
    kremniy_report_v1 report;

    memcpy(source, prefix, sizeof(prefix) - 1u);
    length = sizeof(prefix) - 1u;
    for (index = 0u; index < 256u; ++index) {
        unsigned long long base = 0x100000ull + (unsigned long long)index * 4096ull;
        append_format(source, sizeof(source), &length,
                      "region ram_%03u: phys<u8> at 0x%llx size 4096 align 4096 rw;\n",
                      index, base);
    }
    assert(kremniy_validate_source(source, length, &report) == KREMNIY_OK);
    assert(report.region_count == 256u);
    append_format(source, sizeof(source), &length,
                  "region overflow: phys<u8> at 0x300000 size 4096 align 4096 rw;\n");
    assert(kremniy_validate_source(source, length, &report) == KREMNIY_LIMIT_EXCEEDED);

    memcpy(source, prefix, sizeof(prefix) - 1u);
    length = sizeof(prefix) - 1u;
    for (index = 0u; index < 224u; ++index) {
        append_format(source, sizeof(source), &length,
                      "irq handler vector_%03u vector %u bounded no_block no_alloc;\n",
                      index, index + 32u);
    }
    assert(kremniy_validate_source(source, length, &report) == KREMNIY_OK);
    assert(report.irq_count == 224u);
    append_format(source, sizeof(source), &length,
                  "irq handler overflow vector 32 bounded no_block no_alloc;\n");
    assert(kremniy_validate_source(source, length, &report) == KREMNIY_LIMIT_EXCEEDED);
}

int main(void) {
    kremniy_report_v1 report;
    assert(kremniy_validate_source(valid_source, sizeof(valid_source) - 1u,
                                   &report) == KREMNIY_OK);
    assert(report.type_count == 2u);
    assert(report.contract_count == 5u);
    assert(report.region_count == 5u);
    assert(report.irq_count == 1u);
    assert(report.barrier_count == 1u);

    assert(kremniy_validate_source(invalid_assert, sizeof(invalid_assert) - 1u,
                                   &report) == KREMNIY_STATIC_ASSERT_FAILED);
    assert(kremniy_validate_source(invalid_unknown_field,
                                   sizeof(invalid_unknown_field) - 1u,
                                   &report) == KREMNIY_UNKNOWN_FIELD);
    assert(kremniy_validate_source(invalid_region_overlap,
                                   sizeof(invalid_region_overlap) - 1u,
                                   &report) == KREMNIY_REGION_REJECTED);
    assert(kremniy_validate_source(invalid_phys_mmio_alias,
                                   sizeof(invalid_phys_mmio_alias) - 1u,
                                   &report) == KREMNIY_REGION_REJECTED);
    assert(kremniy_validate_source(invalid_reserved_irq,
                                   sizeof(invalid_reserved_irq) - 1u,
                                   &report) == KREMNIY_IRQ_REJECTED);
    assert(kremniy_validate_source(invalid_port_range,
                                   sizeof(invalid_port_range) - 1u,
                                   &report) == KREMNIY_REGION_REJECTED);
    assert(kremniy_validate_source(invalid_irq_vector,
                                   sizeof(invalid_irq_vector) - 1u,
                                   &report) == KREMNIY_IRQ_REJECTED);
    assert(kremniy_validate_source(invalid_barrier,
                                   sizeof(invalid_barrier) - 1u,
                                   &report) == KREMNIY_BARRIER_REJECTED);
    assert(kremniy_validate_source(invalid_target, sizeof(invalid_target) - 1u,
                                   &report) == KREMNIY_UNSUPPORTED_TARGET);
    assert(kremniy_validate_source(NULL, 0u, &report) ==
           KREMNIY_INVALID_ARGUMENT);
    assert(kremniy_validate_source(valid_source, sizeof(valid_source) - 1u,
                                   NULL) == KREMNIY_INVALID_ARGUMENT);

    puts("Pytyliki KREMNIY frontend v1 tests passed");
    return 0;
}
