#include "dak/process/user_stack.h"
#include "dak/process/elf64_loader.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static uint64_t read_u64_le(const uint8_t *source)
{
    uint64_t value = 0u;
    for (size_t index = 0u; index < sizeof(value); ++index) {
        value |= (uint64_t)source[index] << (index * 8u);
    }
    return value;
}

static const char *read_stack_string(
    const uint8_t *memory,
    size_t memory_bytes,
    uint64_t base,
    uint64_t pointer
)
{
    if (pointer < base) return NULL;
    const uint64_t offset = pointer - base;
    if (offset >= (uint64_t)memory_bytes) return NULL;
    return (const char *)(memory + (size_t)offset);
}

static int test_builds_aligned_argv_and_envp(void)
{
    uint8_t memory[16384];
    const char *argv[] = {"/bin/demo", "--mode", "safe"};
    const char *envp[] = {"LANG=C", "HOME=/tmp"};
    const uint64_t base = UINT64_C(0x0000700000000000);
    dak_user_stack_layout_v1 layout;

    memset(memory, 0xcc, sizeof(memory));
    memset(&layout, 0, sizeof(layout));
    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), base, argv, 3u, envp, 2u, &layout
    ) == DAK_USER_STACK_OK);

    CHECK(layout.version == DAK_USER_STACK_ABI);
    CHECK(layout.argument_count == 3u);
    CHECK(layout.environment_count == 2u);
    CHECK((layout.stack_pointer & UINT64_C(15)) == 0u);
    CHECK(layout.stack_pointer >= base);
    CHECK(layout.bytes_used == (uint64_t)(sizeof(memory) -
        (size_t)(layout.stack_pointer - base)));
    CHECK(read_u64_le(memory + (size_t)(layout.stack_pointer - base)) == 3u);

    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64_le(memory + (size_t)(layout.argv - base))), "/bin/demo") == 0);
    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64_le(memory + (size_t)(layout.argv - base) + 8u)), "--mode") == 0);
    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64_le(memory + (size_t)(layout.argv - base) + 16u)), "safe") == 0);
    CHECK(read_u64_le(memory + (size_t)(layout.argv - base) + 24u) == 0u);

    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64_le(memory + (size_t)(layout.envp - base))), "LANG=C") == 0);
    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64_le(memory + (size_t)(layout.envp - base) + 8u)), "HOME=/tmp") == 0);
    CHECK(read_u64_le(memory + (size_t)(layout.envp - base) + 16u) == 0u);
    CHECK(strcmp(dak_user_stack_status_name(DAK_USER_STACK_OK), "ok") == 0);
    return 1;
}

static int test_empty_environment_is_supported(void)
{
    uint8_t memory[4096];
    const char *argv[] = {"/bin/demo"};
    dak_user_stack_layout_v1 layout;
    const uint64_t base = UINT64_C(0x0000700000000000);

    memset(memory, 0, sizeof(memory));
    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), base, argv, 1u, NULL, 0u, &layout
    ) == DAK_USER_STACK_OK);
    CHECK(layout.environment_count == 0u);
    CHECK(read_u64_le(memory + (size_t)(layout.envp - base)) == 0u);
    return 1;
}

static int test_rejects_malformed_strings_without_writes(void)
{
    uint8_t memory[4096];
    const char *valid_argv[] = {"/bin/demo"};
    const char *missing_equals[] = {"HOME"};
    const char *empty_key[] = {"=VALUE"};
    const char *empty_argv[] = {""};
    dak_user_stack_layout_v1 layout;
    dak_user_stack_layout_v1 before_layout;
    uint8_t before[sizeof(memory)];
    const uint64_t base = UINT64_C(0x0000700000000000);

    memset(memory, 0x5a, sizeof(memory));
    memcpy(before, memory, sizeof(memory));
    memset(&layout, 0xa5, sizeof(layout));
    before_layout = layout;

    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), base, valid_argv, 1u, missing_equals, 1u, &layout
    ) == DAK_USER_STACK_INVALID_STRING);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    CHECK(memcmp(&layout, &before_layout, sizeof(layout)) == 0);

    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), base, valid_argv, 1u, empty_key, 1u, &layout
    ) == DAK_USER_STACK_INVALID_STRING);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    CHECK(memcmp(&layout, &before_layout, sizeof(layout)) == 0);

    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), base, empty_argv, 1u, NULL, 0u, &layout
    ) == DAK_USER_STACK_INVALID_STRING);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    CHECK(memcmp(&layout, &before_layout, sizeof(layout)) == 0);
    return 1;
}

static int test_rejects_range_limits_and_small_stack_without_writes(void)
{
    uint8_t memory[32];
    const char *argv[] = {"/bin/a-very-long-argument"};
    dak_user_stack_layout_v1 layout;
    dak_user_stack_layout_v1 before_layout;
    uint8_t before[sizeof(memory)];
    const uint64_t base = UINT64_C(0x0000700000000000);

    memset(memory, 0x6b, sizeof(memory));
    memcpy(before, memory, sizeof(memory));
    memset(&layout, 0x3c, sizeof(layout));
    before_layout = layout;

    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), base, argv, 1u, NULL, 0u, &layout
    ) == DAK_USER_STACK_NO_SPACE);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    CHECK(memcmp(&layout, &before_layout, sizeof(layout)) == 0);

    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), DAK_ELF64_USER_MAX - 16u, argv, 1u, NULL, 0u, &layout
    ) == DAK_USER_STACK_RANGE);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    CHECK(memcmp(&layout, &before_layout, sizeof(layout)) == 0);
    return 1;
}


static int test_per_string_limit_includes_nul_terminator(void)
{
    uint8_t memory[8192];
    uint8_t before[sizeof(memory)];
    char maximum_payload[DAK_USER_STACK_MAX_STRING_BYTES + 1u];
    char accepted_payload[DAK_USER_STACK_MAX_STRING_BYTES];
    const char *too_long_argv[] = {maximum_payload};
    const char *accepted_argv[] = {accepted_payload};
    dak_user_stack_layout_v1 layout;
    dak_user_stack_layout_v1 before_layout;
    const uint64_t base = UINT64_C(0x0000700000000000);

    /* 4096 payload bytes plus NUL exceeds the 4096-byte per-string bound. */
    memset(maximum_payload, 'x', sizeof(maximum_payload) - 1u);
    maximum_payload[sizeof(maximum_payload) - 1u] = '\0';

    memset(accepted_payload, 'y', sizeof(accepted_payload) - 1u);
    accepted_payload[sizeof(accepted_payload) - 1u] = '\0';

    memset(memory, 0x71, sizeof(memory));
    memcpy(before, memory, sizeof(memory));
    memset(&layout, 0x2d, sizeof(layout));
    before_layout = layout;

    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), base, too_long_argv, 1u, NULL, 0u, &layout
    ) == DAK_USER_STACK_LIMIT);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    CHECK(memcmp(&layout, &before_layout, sizeof(layout)) == 0);

    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), base, accepted_argv, 1u, NULL, 0u, &layout
    ) == DAK_USER_STACK_OK);
    CHECK(strcmp(read_stack_string(
        memory, sizeof(memory), base,
        read_u64_le(memory + (size_t)(layout.argv - base))
    ), accepted_payload) == 0);
    return 1;
}

int main(void)
{
    if (!test_builds_aligned_argv_and_envp() ||
        !test_empty_environment_is_supported() ||
        !test_rejects_malformed_strings_without_writes() ||
        !test_rejects_range_limits_and_small_stack_without_writes() ||
        !test_per_string_limit_includes_nul_terminator()) {
        return 1;
    }
    (void)puts("DAK_USER_STACK:PASS");
    return 0;
}
