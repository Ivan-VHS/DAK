#include "heap_math.h"

#include <stdint.h>
#include <stdio.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 1; \
    } \
} while (0)

int main(void)
{
    uint64_t pages = 99u;

    CHECK(dakos_heap_pages_for_bytes(1u, 4096u, UINT32_MAX, &pages));
    CHECK(pages == 1u);
    CHECK(dakos_heap_pages_for_bytes(4096u, 4096u, UINT32_MAX, &pages));
    CHECK(pages == 1u);
    CHECK(dakos_heap_pages_for_bytes(4097u, 4096u, UINT32_MAX, &pages));
    CHECK(pages == 2u);
    CHECK(dakos_heap_pages_for_bytes(UINT64_MAX, UINT64_MAX, 1u, &pages));
    CHECK(pages == 1u);

    {
        uint64_t allocation_bytes = 77u;
        CHECK(dakos_heap_allocation_bytes(64u, 16u, &allocation_bytes));
        CHECK(allocation_bytes == 80u);
        CHECK(!dakos_heap_allocation_bytes(UINT64_MAX, 1u, &allocation_bytes));
        CHECK(allocation_bytes == 80u);
        CHECK(!dakos_heap_allocation_bytes(1u, 1u, 0));
    }

    pages = 77u;
    CHECK(!dakos_heap_pages_for_bytes(0u, 4096u, UINT32_MAX, &pages));
    CHECK(!dakos_heap_pages_for_bytes(1u, 0u, UINT32_MAX, &pages));
    CHECK(!dakos_heap_pages_for_bytes(1u, 4096u, 0u, &pages));
    CHECK(!dakos_heap_pages_for_bytes(UINT64_MAX, 4096u, UINT32_MAX, &pages));
    CHECK(pages == 77u);

    puts("DAK kernel heap sizing tests passed");
    return 0;
}
