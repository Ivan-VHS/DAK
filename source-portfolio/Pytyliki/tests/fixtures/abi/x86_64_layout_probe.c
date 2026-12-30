#include "abi_layout.h"

#include <stdint.h>

#if !defined(__x86_64__) && !defined(_M_X64)
#error "This fixture is specific to the x86_64 v1.0 target profile"
#endif

typedef struct {
    uint8_t tag;
    uint32_t counter;
    uint16_t flags;
} pytyliki_layout_probe_type;

PL_ABI_STATIC_ASSERT(sizeof(void *) == 8u, "LP64 pointer width");
PL_ABI_STATIC_ASSERT(sizeof(long) == 8u, "LP64 long width");
PL_ABI_STATIC_ASSERT(sizeof(pytyliki_layout_probe_type) == 12u, "layout size");
PL_ABI_STATIC_ASSERT(_Alignof(pytyliki_layout_probe_type) == 4u, "layout alignment");
PL_ABI_STATIC_ASSERT(offsetof(pytyliki_layout_probe_type, counter) == 4u, "field offset");

const pytyliki_layout_probe_type pytyliki_abi_probe = {1u, 0x12345678u, 0x55aau};

uint64_t pytyliki_layout_probe(void) {
    return (uint64_t)sizeof(pytyliki_layout_probe_type) +
           (uint64_t)offsetof(pytyliki_layout_probe_type, counter);
}
