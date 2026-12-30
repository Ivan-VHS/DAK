#include "pytyliki_source.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static pytyliki_source_module_v1 module;
static pytyliki_source_report_v1 report;

static const char valid_source[] =
    "module core.primitives;\n"
    "target x86_64;\n"
    "fn checked_sum(left: u64, right: u64) -> result_u64 effects(pure) {\n"
    "    return checked.add_u64(left, right);\n"
    "}\n"
    "fn compose(left: u64, right: u64) -> result_u64 effects(pure) {\n"
    "    let total: result_u64 = checked_sum(left, right);\n"
    "    return total;\n"
    "}\n"
    "fn extract_flags(word: u64) -> result_u64 effects(pure) {\n"
    "    return bits.extract_u64(word, 4, 8);\n"
    "}\n"
    "fn insert_flags(word: u64, flags: u64) -> result_u64 effects(pure) {\n"
    "    return bits.insert_u64(word, flags, 4, 8);\n"
    "}\n"
    "fn rotate(word: u64, count: u32) -> u64 effects(pure) {\n"
    "    return bits.rotate_left_u64(word, count);\n"
    "}\n"
    "fn copy_bytes(target: mut_bytes, source: bytes, count: usize) -> result_void effects(memory_read, memory_write) {\n"
    "    return memory.copy(target, source, count);\n"
    "}\n"
    "fn fill_bytes(target: mut_bytes, value: u8, count: usize) -> result_void effects(memory_write) {\n"
    "    return memory.fill(target, value, count);\n"
    "}\n"
    "fn valid_text(source: bytes) -> bool effects(memory_read) {\n"
    "    return string.validate_utf8(source);\n"
    "}\n"
    "fn text_size(source: str) -> usize effects(pure) {\n"
    "    return string.byte_length(source);\n"
    "}\n"
    "fn compare_counter(counter: atomic_u32, expected: u32, desired: u32) -> bool effects(concurrency) {\n"
    "    return atomic.compare_exchange_u32(counter, expected, desired, acq_rel, acquire);\n"
    "}\n"
    "fn publish_counter(counter: atomic_u32, value: u32) -> unit effects(concurrency) {\n"
    "    atomic.store_u32(counter, value, release);\n"
    "    concurrency.fence(seq_cst);\n"
    "    return;\n"
    "}\n"
    "fn read_stream(reader: io_reader, target: mut_bytes) -> result_usize effects(io_read, memory_write) {\n"
    "    return io.read(reader, target);\n"
    "}\n"
    "fn write_stream(writer: io_writer, source: bytes) -> result_usize effects(io_write, memory_read) {\n"
    "    return io.write(writer, source);\n"
    "}\n"
    "fn record_counter(sink: telemetry_sink, value: u64) -> unit effects(telemetry) {\n"
    "    telemetry.counter(sink, \"instructions\", value);\n"
    "    telemetry.event(sink, \"sampled\", value);\n"
    "    return;\n"
    "}\n"
    "comptime fn generated_table() -> const_bytes effects(comptime) {\n"
    "    return comptime.repeat_u8(0xA5, 4);\n"
    "}\n"
    "comptime fn view_size() -> usize effects(comptime) {\n"
    "    return comptime.sizeof(\"bytes\");\n"
    "}\n";

static pytyliki_source_status_v1 parse(const char *source) {
    return pytyliki_source_parse_v1(source, strlen(source), &module, &report);
}

static void test_source_size_bounds(void) {
    static char bounded_source[PYTYLIKI_SOURCE_MAX_BYTES + 1u];
    static const char prefix[] =
        "module core.bounds; target x86_64; fn ok() -> unit effects(pure) { return; }\n#";
    const size_t prefix_length = sizeof(prefix) - 1u;

    assert(prefix_length < PYTYLIKI_SOURCE_MAX_BYTES);
    memcpy(bounded_source, prefix, prefix_length);
    memset(bounded_source + prefix_length, 'x',
           PYTYLIKI_SOURCE_MAX_BYTES - prefix_length);
    bounded_source[PYTYLIKI_SOURCE_MAX_BYTES] = 'x';

    assert(pytyliki_source_parse_v1(
               bounded_source, PYTYLIKI_SOURCE_MAX_BYTES,
               &module, &report) == PYTYLIKI_SOURCE_OK);
    assert(pytyliki_source_parse_v1(
               bounded_source, (size_t)PYTYLIKI_SOURCE_MAX_BYTES + 1u,
               &module, &report) == PYTYLIKI_SOURCE_LIMIT_EXCEEDED);
}

static void expect_failure(const char *source,
                           pytyliki_source_status_v1 expected) {
    pytyliki_source_status_v1 actual = parse(source);
    if (actual != expected) {
        fprintf(stderr, "expected %s, received %s: %s\n",
                pytyliki_source_status_code_v1(expected),
                pytyliki_source_status_code_v1(actual), report.message);
    }
    assert(actual == expected);
    assert(report.status == (uint32_t)expected);
    assert(report.message[0] != '\0');
}

int main(void) {
    pytyliki_source_status_v1 initial_status;
    test_source_size_bounds();
    initial_status = parse(valid_source);
    if (initial_status != PYTYLIKI_SOURCE_OK) {
        fprintf(stderr, "valid program rejected: %s at %u:%u: %s\n",
                pytyliki_source_status_code_v1(initial_status),
                report.line, report.column, report.message);
    }
    assert(initial_status == PYTYLIKI_SOURCE_OK);
    assert(module.abi_version == PYTYLIKI_SOURCE_ABI_V1);
    assert(strcmp(module.module_name, "core.primitives") == 0);
    assert(strcmp(module.target, "x86_64") == 0);
    assert(module.function_count == 16u);
    assert(module.operation_count == 21u);
    assert(module.functions[1].operations[0].intrinsic_id == 0u);
    assert(module.functions[1].operations[0].result_type == PYTYLIKI_TYPE_RESULT_U64);
    assert(module.functions[14].operations[0].generated_length == 4u);
    assert(module.functions[14].operations[0].generated_bytes[0] == 0xA5u);
    assert(module.functions[14].operations[0].generated_bytes[3] == 0xA5u);
    assert(module.functions[15].operations[0].constant_valid == 1u);
    assert(module.functions[15].operations[0].constant_value == 16u);
    assert(module.functions[15].operations[0].intrinsic_id ==
           PYTYLIKI_INTRINSIC_COMPTIME_SIZEOF);
    assert(strcmp(pytyliki_source_status_code_v1(PYTYLIKI_SOURCE_OK),
                  "PYT-SRC-0000") == 0);

    expect_failure(
        "module bad.effects; target x86_64; fn copy(dst: mut_bytes, src: bytes, n: usize) -> result_void effects(memory_write) { return memory.copy(dst, src, n); }",
        PYTYLIKI_SOURCE_EFFECT_MISSING);
    expect_failure(
        "module bad.types; target x86_64; fn copy(dst: mut_bytes, src: bytes, n: usize) -> result_void effects(memory_read, memory_write) { return memory.copy(src, dst, n); }",
        PYTYLIKI_SOURCE_TYPE_MISMATCH);
    expect_failure(
        "module bad.atomic; target x86_64; fn read(counter: atomic_u32) -> u32 effects(concurrency) { return atomic.load_u32(counter, release); }",
        PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID);
    expect_failure(
        "module bad.atomic_cas; target x86_64; fn swap(counter: atomic_u32, old: u32, next: u32) -> bool effects(concurrency) { return atomic.compare_exchange_u32(counter, old, next, release, consume); }",
        PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID);
    expect_failure(
        "module bad.atomic_dynamic; target x86_64; fn read(counter: atomic_u32, order: memory_order) -> u32 effects(concurrency) { return atomic.load_u32(counter, order); }",
        PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID);
    expect_failure(
        "module bad.atomic_rmw_dynamic; target x86_64; fn add(counter: atomic_u32, amount: u32, order: memory_order) -> u32 effects(concurrency) { return atomic.fetch_add_u32(counter, amount, order); }",
        PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID);
    expect_failure(
        "module bad.fence_dynamic; target x86_64; fn fence(order: memory_order) -> unit effects(concurrency) { concurrency.fence(order); return; }",
        PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID);
    expect_failure(
        "module bad.fence_relaxed; target x86_64; fn fence() -> unit effects(concurrency) { concurrency.fence(relaxed); return; }",
        PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID);
    expect_failure(
        "module bad.transitive_effect; target x86_64; fn write(target: mut_bytes, source: bytes, n: usize) -> result_void effects(memory_read, memory_write) { return memory.copy(target, source, n); } fn relay(target: mut_bytes, source: bytes, n: usize) -> result_void effects(memory_read) { return write(target, source, n); }",
        PYTYLIKI_SOURCE_EFFECT_MISSING);
    expect_failure(
        "module bad.recursion; target x86_64; fn loop() -> unit effects(pure) { loop(); return; }",
        PYTYLIKI_SOURCE_RECURSION_REJECTED);
    expect_failure(
        "module bad.bits; target x86_64; fn extract(word: u64) -> result_u64 effects(pure) { return bits.extract_u64(word, 60, 8); }",
        PYTYLIKI_SOURCE_TYPE_MISMATCH);
    expect_failure(
        "module bad.span;\ntarget x86_64;\nfn extract(word: u64) -> result_u64 effects(pure) {\n    return bits.extract_u64(word, 60, 8);\n}\n",
        PYTYLIKI_SOURCE_TYPE_MISMATCH);
    assert(report.line == 4u);
    expect_failure(
        "module bad.compile; target x86_64; comptime fn table() -> const_bytes effects(comptime) { return comptime.repeat_u8(1, 257); }",
        PYTYLIKI_SOURCE_COMPTIME_REJECTED);
    expect_failure(
        "module bad.comptime_runtime; target x86_64; comptime fn length() -> usize effects(comptime) { return string.byte_length(\"text\"); }",
        PYTYLIKI_SOURCE_COMPTIME_REJECTED);
    expect_failure(
        "module bad.call; target x86_64; fn helper(value: u64) -> u64 effects(pure) { return value; } fn caller(value: u32) -> u64 effects(pure) { return helper(value); }",
        PYTYLIKI_SOURCE_TYPE_MISMATCH);
    expect_failure(
        "module bad.return; target x86_64; fn missing() -> u64 effects(pure) { let value: u64 = bits.rotate_left_u64(1, 2); }",
        PYTYLIKI_SOURCE_RETURN_INVALID);
    expect_failure(
        "module bad.target; target aarch64; fn run() -> unit effects(pure) { return; }",
        PYTYLIKI_SOURCE_SYNTAX_ERROR);
    expect_failure(
        "module bad.name; target x86_64; fn same() -> unit effects(pure) { return; } fn same() -> unit effects(pure) { return; }",
        PYTYLIKI_SOURCE_DUPLICATE_NAME);

    assert(parse(
        "module core.strings; target x86_64; fn length(source: str) -> usize effects(pure) { return string.byte_length(source); }") ==
        PYTYLIKI_SOURCE_OK);
    assert(module.functions[0].operations[0].intrinsic_id ==
           PYTYLIKI_INTRINSIC_STRING_BYTE_LENGTH);
    assert(parse(
        "module core.string_escape; target x86_64; fn event(sink: telemetry_sink, value: u64) -> unit effects(telemetry) { telemetry.event(sink, \"escaped\\nlabel\", value); return; }") ==
        PYTYLIKI_SOURCE_OK);
    assert(strcmp(module.functions[0].operations[0].arguments[1].text,
                  "escaped\nlabel") == 0);
    assert(parse(
        "module core.layout; target x86_64; comptime fn alignment() -> usize effects(comptime) { return comptime.alignof(\"bytes\"); }") ==
        PYTYLIKI_SOURCE_OK);
    assert(module.functions[0].operations[0].constant_valid == 1u);
    assert(module.functions[0].operations[0].constant_value == 8u);
    assert(parse(
        "module core.const_layout; target x86_64; comptime fn size() -> usize effects(comptime) { return comptime.sizeof(\"const_bytes\"); }") ==
        PYTYLIKI_SOURCE_OK);
    assert(module.functions[0].operations[0].constant_value == 16u);
    assert(parse(
        "module core.usize; target x86_64; fn take_count(count: usize) -> usize effects(pure) { return count; } fn caller() -> usize effects(pure) { let result: usize = take_count(18446744073709551615); return result; }") ==
        PYTYLIKI_SOURCE_OK);

    assert(pytyliki_source_parse_v1(NULL, 0u, &module, &report) ==
           PYTYLIKI_SOURCE_INVALID_ARGUMENT);
    assert(report.status == PYTYLIKI_SOURCE_INVALID_ARGUMENT);
    assert(report.message[0] != '\0');
    assert(pytyliki_source_parse_v1(valid_source, strlen(valid_source),
                                    NULL, &report) ==
           PYTYLIKI_SOURCE_INVALID_ARGUMENT);

    puts("Pytyliki source function frontend v1 tests passed");
    return 0;
}
