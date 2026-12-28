#include "page_ownership.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

int main(void)
{
    uint8_t ownership[4] = {0u, 0u, 0u, 0u};

    assert(!dak_page_ownership_range_is_allocated(ownership, 32u, 0u, 1u));
    dak_page_ownership_mark(ownership, 32u, 3u, 3u);
    assert(dak_page_ownership_range_is_allocated(ownership, 32u, 3u, 3u));
    assert(!dak_page_ownership_range_is_allocated(ownership, 32u, 2u, 3u));
    assert(!dak_page_ownership_range_is_allocated(ownership, 32u, 3u, 4u));

    /* Invalid and overflowing ranges are no-ops, not bitmap writes. */
    {
        uint8_t snapshot[sizeof ownership];
        memcpy(snapshot, ownership, sizeof ownership);
        dak_page_ownership_mark(ownership, 32u, UINT64_MAX - 1u, 8u);
        dak_page_ownership_clear(ownership, 32u, 31u, 2u);
        assert(memcmp(snapshot, ownership, sizeof ownership) == 0);
    }

    dak_page_ownership_clear(ownership, 32u, 4u, 1u);
    assert(!dak_page_ownership_range_is_allocated(ownership, 32u, 3u, 3u));
    dak_page_ownership_clear(ownership, 32u, 3u, 3u);
    assert(!dak_page_ownership_range_is_allocated(ownership, 32u, 3u, 3u));
    assert(!dak_page_ownership_range_is_allocated(0, 32u, 0u, 1u));
    assert(!dak_page_ownership_range_is_allocated(ownership, 32u, 32u, 1u));
    assert(!dak_page_ownership_range_is_allocated(ownership, 32u, 0u, 0u));
    return 0;
}
