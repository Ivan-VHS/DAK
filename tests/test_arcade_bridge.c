#include "dak/game/arcade_bridge.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static DakArcadeFrameView make_view(const uint32_t *pixels, uint32_t width,
                                    uint32_t height, uint32_t stride_bytes,
                                    uint32_t capacity_bytes) {
    DakArcadeFrameView frame;
    memset(&frame, 0, sizeof(frame));
    frame.struct_size = (uint32_t)sizeof(frame);
    frame.abi_major = DAK_ARCADE_FRAME_ABI_MAJOR;
    frame.abi_minor = DAK_ARCADE_FRAME_ABI_MINOR;
    frame.pixel_format = DAK_ARCADE_PIXEL_ARGB8888;
    frame.width = width;
    frame.height = height;
    frame.stride_bytes = stride_bytes;
    frame.capacity_bytes = capacity_bytes;
    frame.pixels = pixels;
    return frame;
}

static DakArcadeFrameBuffer make_buffer(uint32_t *pixels, uint32_t width,
                                       uint32_t height, uint32_t stride_bytes,
                                       uint32_t capacity_bytes) {
    DakArcadeFrameBuffer frame;
    memset(&frame, 0, sizeof(frame));
    frame.struct_size = (uint32_t)sizeof(frame);
    frame.abi_major = DAK_ARCADE_FRAME_ABI_MAJOR;
    frame.abi_minor = DAK_ARCADE_FRAME_ABI_MINOR;
    frame.pixel_format = DAK_ARCADE_PIXEL_ARGB8888;
    frame.width = width;
    frame.height = height;
    frame.stride_bytes = stride_bytes;
    frame.capacity_bytes = capacity_bytes;
    frame.pixels = pixels;
    return frame;
}

static void test_row_copy_respects_stride_and_padding(void) {
    uint32_t source[8] = {
        UINT32_C(0xFF112233), UINT32_C(0xFF445566), UINT32_C(0xAAAAAAAA), UINT32_C(0xAAAAAAAA),
        UINT32_C(0xFF778899), UINT32_C(0xFFAABBCC), UINT32_C(0xAAAAAAAA), UINT32_C(0xAAAAAAAA)
    };
    uint32_t destination[8] = {0U};
    DakArcadeFrameView view = make_view(source, 2U, 2U, 16U, 32U);
    DakArcadeFrameBuffer buffer = make_buffer(destination, 2U, 2U, 16U, 32U);

    assert(dak_arcade_frame_copy(&view, &buffer) == DAK_ARCADE_OK);
    assert(destination[0] == source[0] && destination[1] == source[1]);
    assert(destination[4] == source[4] && destination[5] == source[5]);
    assert(destination[2] == 0U && destination[6] == 0U);
}

static void test_validation_rejects_unsafe_frames(void) {
    uint32_t source[4] = {0U};
    uint32_t destination[4] = {0U};
    DakArcadeFrameView view = make_view(source, 2U, 2U, 8U, 16U);
    DakArcadeFrameBuffer buffer = make_buffer(destination, 2U, 2U, 8U, 16U);

    view.abi_major = 7U;
    assert(dak_arcade_frame_copy(&view, &buffer) == DAK_ARCADE_ABI_MISMATCH);
    view.abi_major = DAK_ARCADE_FRAME_ABI_MAJOR;
    view.pixel_format = 99U;
    assert(dak_arcade_frame_copy(&view, &buffer) == DAK_ARCADE_UNSUPPORTED_FORMAT);
    view.pixel_format = DAK_ARCADE_PIXEL_ARGB8888;
    view.width = DAK_ARCADE_MAX_WIDTH + 1U;
    assert(dak_arcade_frame_copy(&view, &buffer) == DAK_ARCADE_DIMENSION_LIMIT);
    view.width = 2U;
    view.capacity_bytes = 8U;
    assert(dak_arcade_frame_copy(&view, &buffer) == DAK_ARCADE_BUFFER_TOO_SMALL);
    view.capacity_bytes = 16U;
    view.stride_bytes = 4U;
    assert(dak_arcade_frame_copy(&view, &buffer) == DAK_ARCADE_INVALID_ARGUMENT);
    view.stride_bytes = 9U;
    view.capacity_bytes = 18U;
    assert(dak_arcade_frame_copy(&view, &buffer) == DAK_ARCADE_INVALID_ARGUMENT);
    view.stride_bytes = 8U;
    view.capacity_bytes = 16U;
    assert(dak_arcade_frame_copy(NULL, &buffer) == DAK_ARCADE_INVALID_ARGUMENT);
}

static void test_digest_is_stable_and_padding_independent(void) {
    uint32_t first[8] = {
        UINT32_C(0xFF123456), UINT32_C(0xFFABCDEF), 0U, 0U,
        UINT32_C(0xFF654321), UINT32_C(0xFF010203), 0U, 0U
    };
    uint32_t second[8];
    uint64_t digest_first = 0U;
    uint64_t digest_second = 0U;
    DakArcadeFrameView first_view = make_view(first, 2U, 2U, 16U, 32U);
    DakArcadeFrameView second_view;
    memcpy(second, first, sizeof(first));
    second[2] = UINT32_C(0xFFFFFFFF);
    second[3] = UINT32_C(0xFFFFFFFF);
    second[6] = UINT32_C(0xFFFFFFFF);
    second[7] = UINT32_C(0xFFFFFFFF);
    second_view = make_view(second, 2U, 2U, 16U, 32U);

    assert(dak_arcade_frame_digest(&first_view, &digest_first) == DAK_ARCADE_OK);
    assert(dak_arcade_frame_digest(&second_view, &digest_second) == DAK_ARCADE_OK);
    assert(digest_first == digest_second);
    assert(dak_arcade_frame_digest(&first_view, NULL) == DAK_ARCADE_INVALID_ARGUMENT);
}

int main(void) {
    assert(strcmp(dak_arcade_status_name(DAK_ARCADE_OK), "ok") == 0);
    assert(strcmp(dak_arcade_status_name((DakArcadeStatus)999), "unknown arcade status") == 0);
    test_row_copy_respects_stride_and_padding();
    test_validation_rejects_unsafe_frames();
    test_digest_is_stable_and_padding_independent();
    puts("DAK_ARCADE_BRIDGE_TESTS:PASS");
    return 0;
}
