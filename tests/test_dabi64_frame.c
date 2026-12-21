#include "dabi64_frame.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static DakDabi64ProcessFrameV1 valid_frame(void)
{
    DakDabi64ProcessFrameV1 frame = {0};
    frame.rax = UINT64_C(0xdead); /* Unknown syscall IDs are a dispatcher concern. */
    frame.user_rip = UINT64_C(0x0000400000000000);
    frame.user_rflags = UINT64_C(0x2);
    frame.user_rsp = UINT64_C(0x0000400000001ff0);
    frame.user_cs = DAK_DABI64_USER_CODE_SELECTOR;
    frame.user_ss = DAK_DABI64_USER_DATA_SELECTOR;
    return frame;
}

static void test_accepts_valid_return_frame(void)
{
    DakDabi64ProcessFrameV1 frame = valid_frame();
    assert(dakos_kernel_dabi64_process_frame_validate(
        &frame, sizeof(frame), DAK_DABI64_PROCESS_ABI_VERSION
    ) == DAK_DABI64_PROCESS_OK);
}

static void test_rejects_null_wrong_version_and_size(void)
{
    DakDabi64ProcessFrameV1 frame = valid_frame();
    assert(dakos_kernel_dabi64_process_frame_validate(
        NULL, sizeof(frame), DAK_DABI64_PROCESS_ABI_VERSION
    ) == DAK_DABI64_PROCESS_INVALID_ARGUMENT);
    assert(dakos_kernel_dabi64_process_frame_validate(
        &frame, sizeof(frame), DAK_DABI64_PROCESS_ABI_VERSION + 1u
    ) == DAK_DABI64_PROCESS_UNSUPPORTED_ABI);
    assert(dakos_kernel_dabi64_process_frame_validate(
        &frame, sizeof(frame) - 8u, DAK_DABI64_PROCESS_ABI_VERSION
    ) == DAK_DABI64_PROCESS_MALFORMED_FRAME);
}

static void test_rejects_non_user_and_overflowing_ranges(void)
{
    DakDabi64ProcessFrameV1 frame = valid_frame();
    frame.user_rip = DAK_DABI64_USER_LIMIT;
    assert(dakos_kernel_dabi64_process_frame_validate(
        &frame, sizeof(frame), DAK_DABI64_PROCESS_ABI_VERSION
    ) == DAK_DABI64_PROCESS_INVALID_USER_RANGE);

    frame = valid_frame();
    frame.user_rsp = 0u;
    assert(dakos_kernel_dabi64_process_frame_validate(
        &frame, sizeof(frame), DAK_DABI64_PROCESS_ABI_VERSION
    ) == DAK_DABI64_PROCESS_INVALID_USER_RANGE);

    assert(dakos_kernel_dabi64_user_range_valid(
        DAK_DABI64_USER_LIMIT - 4u, 4u
    ));
    assert(!dakos_kernel_dabi64_user_range_valid(
        DAK_DABI64_USER_LIMIT - 4u, 5u
    ));
}

static void test_rejects_wrong_selectors_and_alignment(void)
{
    DakDabi64ProcessFrameV1 frame = valid_frame();
    frame.user_cs = UINT64_C(0x08);
    assert(dakos_kernel_dabi64_process_frame_validate(
        &frame, sizeof(frame), DAK_DABI64_PROCESS_ABI_VERSION
    ) == DAK_DABI64_PROCESS_INVALID_USER_RETURN);

    frame = valid_frame();
    frame.user_ss = UINT64_C(0x10);
    assert(dakos_kernel_dabi64_process_frame_validate(
        &frame, sizeof(frame), DAK_DABI64_PROCESS_ABI_VERSION
    ) == DAK_DABI64_PROCESS_INVALID_USER_RETURN);

    frame = valid_frame();
    frame.user_rsp |= UINT64_C(0x7);
    assert(dakos_kernel_dabi64_process_frame_validate(
        &frame, sizeof(frame), DAK_DABI64_PROCESS_ABI_VERSION
    ) == DAK_DABI64_PROCESS_INVALID_USER_RETURN);
}

static void test_rejects_privileged_rflags(void)
{
    const uint64_t forbidden[] = {
        UINT64_C(0x00000200), /* IF */
        UINT64_C(0x00003000), /* IOPL */
        UINT64_C(0x00004000), /* NT */
        UINT64_C(0x00020000)  /* VM */
    };
    for (size_t index = 0u; index < sizeof(forbidden) / sizeof(forbidden[0]); ++index) {
        DakDabi64ProcessFrameV1 frame = valid_frame();
        frame.user_rflags |= forbidden[index];
        assert(dakos_kernel_dabi64_process_frame_validate(
            &frame, sizeof(frame), DAK_DABI64_PROCESS_ABI_VERSION
        ) == DAK_DABI64_PROCESS_INVALID_USER_RETURN);
    }
}

int main(void)
{
    test_accepts_valid_return_frame();
    test_rejects_null_wrong_version_and_size();
    test_rejects_non_user_and_overflowing_ranges();
    test_rejects_wrong_selectors_and_alignment();
    test_rejects_privileged_rflags();
    puts("DAK DABI64 process-frame tests passed");
    return 0;
}
