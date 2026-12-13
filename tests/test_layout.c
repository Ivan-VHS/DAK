#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/image_layout/layout.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_align_up(void) {
    uint64_t aligned = 77u;
    assert(dak_image_layout_align_up(0u, 4096u, 8192u, &aligned) == DAK_IMAGE_LAYOUT_OK);
    assert(aligned == 0u);
    assert(dak_image_layout_align_up(4096u, 4096u, 8192u, &aligned) == DAK_IMAGE_LAYOUT_OK);
    assert(aligned == 4096u);
    assert(dak_image_layout_align_up(4097u, 4096u, 8192u, &aligned) == DAK_IMAGE_LAYOUT_OK);
    assert(aligned == 8192u);

    aligned = 77u;
    assert(dak_image_layout_align_up(1u, 3000u, 8192u, &aligned) == DAK_IMAGE_LAYOUT_INVALID_ALIGNMENT);
    assert(aligned == 77u);
    assert(dak_image_layout_align_up(UINT64_MAX - 3u, 8u, UINT64_MAX, &aligned) == DAK_IMAGE_LAYOUT_OVERFLOW);
    assert(aligned == 77u);
    assert(dak_image_layout_align_up(9u, 8u, 15u, &aligned) == DAK_IMAGE_LAYOUT_LIMIT_EXCEEDED);
    assert(aligned == 77u);
    assert(dak_image_layout_align_up(1u, 8u, 8u, NULL) == DAK_IMAGE_LAYOUT_INVALID_ARGUMENT);
}

static void test_sector_ranges(void) {
    uint64_t start = 0u;
    uint64_t end = 0u;
    assert(dak_image_layout_range(
        UINT64_C(1048576), 100u, 512u, UINT64_C(1048576),
        DAK_IMAGE_LAYOUT_MAX_IMAGE_BYTES, &start, &end
    ) == DAK_IMAGE_LAYOUT_OK);
    assert(start == UINT64_C(1048576));
    assert(end == UINT64_C(1049088));

    assert(dak_image_layout_range(
        UINT64_C(1049088), 513u, 512u, UINT64_C(1048576),
        DAK_IMAGE_LAYOUT_MAX_IMAGE_BYTES, &start, &end
    ) == DAK_IMAGE_LAYOUT_OK);
    assert(start == UINT64_C(2097152));
    assert(end == UINT64_C(2098176));

    start = 11u;
    end = 22u;
    assert(dak_image_layout_range(0u, 100u, 300u, 4096u, 8192u, &start, &end) ==
           DAK_IMAGE_LAYOUT_INVALID_SECTOR_SIZE);
    assert(start == 11u && end == 22u);
    assert(dak_image_layout_range(0u, 100u, 512u, 3000u, 8192u, &start, &end) ==
           DAK_IMAGE_LAYOUT_INVALID_ALIGNMENT);
    assert(start == 11u && end == 22u);
    assert(dak_image_layout_range(0u, 0u, 512u, 4096u, 8192u, &start, &end) ==
           DAK_IMAGE_LAYOUT_INVALID_ARGUMENT);
    assert(start == 11u && end == 22u);
    assert(dak_image_layout_range(
        DAK_IMAGE_LAYOUT_MAX_IMAGE_BYTES - 512u, 1024u, 512u,
        4096u, DAK_IMAGE_LAYOUT_MAX_IMAGE_BYTES, &start, &end
    ) == DAK_IMAGE_LAYOUT_LIMIT_EXCEEDED);
    assert(start == 11u && end == 22u);
}

int main(void) {
    test_align_up();
    test_sector_ranges();
    puts("DAK image-layout native contract tests passed");
    return 0;
}
