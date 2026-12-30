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

static uint64_t read_u64(const uint8_t *source)
{
    uint64_t value = 0u;
    memcpy(&value, source, sizeof(value));
    return value;
}

static const char *read_stack_string(
    const uint8_t *memory,
    size_t memory_bytes,
    uint64_t base,
    uint64_t pointer
)
{
    uint64_t offset;

    if (pointer < base) return NULL;
    offset = pointer - base;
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
    uint64_t value;
    uint64_t argv_terminator;
    uint64_t envp_terminator;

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
    CHECK(layout.bytes_used == (uint64_t)(sizeof(memory) - (size_t)(layout.stack_pointer - base)));

    value = read_u64(memory + (size_t)(layout.stack_pointer - base));
    CHECK(value == 3u);

    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64(memory + (size_t)(layout.argv - base))), "/bin/demo") == 0);
    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64(memory + (size_t)(layout.argv - base) + 8u)), "--mode") == 0);
    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64(memory + (size_t)(layout.argv - base) + 16u)), "safe") == 0);

    argv_terminator = read_u64(memory + (size_t)(layout.argv - base) + 24u);
    CHECK(argv_terminator == 0u);

    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64(memory + (size_t)(layout.envp - base))), "LANG=C") == 0);
    CHECK(strcmp(read_stack_string(memory, sizeof(memory), base,
        read_u64(memory + (size_t)(layout.envp - base) + 8u)), "HOME=/tmp") == 0);
    envp_terminator = read_u64(memory + (size_t)(layout.envp - base) + 16u);
    CHECK(envp_terminator == 0u);
    CHECK(strcmp(dak_user_stack_status_name(DAK_USER_STACK_OK), "ok") == 0);
    return 1;
}

static int test_rejects_malformed_strings_and_arguments(void)
{
    uint8_t memory[4096];
    const char *valid_argv[] = {"/bin/demo"};
    const char *invalid_env[] = {"HOME"};
    const char *empty_argv[] = {""};
    dak_user_stack_layout_v1 layout;
    uint8_t before[sizeof(memory)];

    memset(memory, 0x5a, sizeof(memory));
    memcpy(before, memory, sizeof(memory));
    memset(&layout, 0xa5, sizeof(layout));

    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), UINT64_C(0x0000700000000000),
        valid_argv, 1u, invalid_env, 1u, &layout
    ) == DAK_USER_STACK_INVALID_STRING);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), UINT64_C(0x0000700000000000),
        empty_argv, 1u, NULL, 0u, &layout
    ) == DAK_USER_STACK_INVALID_STRING);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    return 1;
}

static int test_rejects_range_limits_and_small_stack_without_writes(void)
{
    uint8_t memory[128];
    const char *argv[] = {"/bin/a-very-long-argument"};
    dak_user_stack_layout_v1 layout;
    uint8_t before[sizeof(memory)];

    memset(memory, 0x6b, sizeof(memory));
    memcpy(before, memory, sizeof(memory));
    memset(&layout, 0x3c, sizeof(layout));

    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), UINT64_C(0x0000700000000000),
        argv, 1u, NULL, 0u, &layout
    ) == DAK_USER_STACK_NO_SPACE);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    CHECK(dak_user_stack_build_v1(
        memory, sizeof(memory), DAK_ELF64_USER_MAX - 32u,
        argv, 1u, NULL, 0u, &layout
    ) == DAK_USER_STACK_RANGE);
    CHECK(memcmp(memory, before, sizeof(memory)) == 0);
    return 1;
}

int main(void)
{
    if (!test_builds_aligned_argv_and_envp() ||
        !test_rejects_malformed_strings_and_arguments() ||
        !test_rejects_range_limits_and_small_stack_without_writes()) {
        return 1;
    }

    (void)puts("DAK_USER_STACK:PASS");
    return 0;
}
