#include "runtime_memory.h"

#include <stdint.h>
#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", \
                __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_copy_and_zero_length(void)
{
    static const unsigned char source[] = {0x44u, 0x75u, 0x63u, 0x6bu};
    unsigned char destination[sizeof(source)] = {0u};

    CHECK(dak_runtime_memcpy(destination, source, sizeof(source)) == destination);
    CHECK(dak_runtime_memcmp(destination, source, sizeof(source)) == 0);
    CHECK(dak_runtime_memcpy(destination, source, 0u) == destination);
    return 1;
}

static int test_move_in_both_overlap_directions(void)
{
    unsigned char rightward[] = "abcdefgh";
    unsigned char leftward[] = "abcdefgh";
    static const unsigned char expected_right[] = "ababcdef";
    static const unsigned char expected_left[] = "cdefgh";

    CHECK(dak_runtime_memmove(rightward + 2u, rightward, 6u) == rightward + 2u);
    CHECK(dak_runtime_memcmp(rightward, expected_right, sizeof(expected_right)) == 0);

    CHECK(dak_runtime_memmove(leftward, leftward + 2u, 6u) == leftward);
    CHECK(dak_runtime_memcmp(leftward, expected_left, sizeof(expected_left) - 1u) == 0);
    return 1;
}

static int test_set_and_compare_order(void)
{
    unsigned char bytes[8] = {0u};
    static const unsigned char expected[] = {
        0xa5u, 0xa5u, 0xa5u, 0xa5u, 0xa5u, 0u, 0u, 0u
    };
    static const unsigned char lower[] = {0x10u, 0x20u};
    static const unsigned char higher[] = {0x10u, 0x21u};

    CHECK(dak_runtime_memset(bytes, 0x1a5, 5u) == bytes);
    CHECK(dak_runtime_memcmp(bytes, expected, sizeof(expected)) == 0);
    CHECK(dak_runtime_memcmp(lower, higher, sizeof(lower)) < 0);
    CHECK(dak_runtime_memcmp(higher, lower, sizeof(lower)) > 0);
    CHECK(dak_runtime_memcmp(lower, lower, sizeof(lower)) == 0);
    CHECK(dak_runtime_memset(bytes, 0, 0u) == bytes);
    return 1;
}

int main(void)
{
    CHECK(test_copy_and_zero_length());
    CHECK(test_move_in_both_overlap_directions());
    CHECK(test_set_and_compare_order());
    puts("Duck freestanding memory runtime: PASS");
    return 0;
}
