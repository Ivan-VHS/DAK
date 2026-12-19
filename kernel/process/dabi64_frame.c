#include "dak/reaper/dabi64_process.h"

#include <stddef.h>
#include <stdint.h>

DakDabi64ProcessStatus dak_dabi64_process_frame_validate(
    const DakDabi64ProcessFrameV1 *frame,
    size_t frame_size,
    uint32_t abi_version
)
{
    if (frame == NULL) return DAK_DABI64_PROCESS_INVALID_ARGUMENT;
    if (abi_version != DAK_DABI64_PROCESS_ABI_VERSION)
        return DAK_DABI64_PROCESS_UNSUPPORTED_ABI;
    if (frame_size != sizeof(*frame))
        return DAK_DABI64_PROCESS_MALFORMED_FRAME;
    if (!dak_dabi64_process_user_range_valid(frame->user_rip, 1u) ||
        !dak_dabi64_process_user_range_valid(frame->user_rsp, 1u)) {
        return DAK_DABI64_PROCESS_INVALID_USER_RANGE;
    }
    if ((frame->user_rsp & UINT64_C(0x07)) != 0u ||
        frame->user_cs != DAK_DABI64_USER_CODE_SELECTOR ||
        frame->user_ss != DAK_DABI64_USER_DATA_SELECTOR) {
        return DAK_DABI64_PROCESS_INVALID_USER_RETURN;
    }
    /*
     * IF, IOPL, NT and VM are privileged at CPL3 with IOPL=0.
     * Bit 1 is architecturally fixed and must remain set.
     */
    if ((frame->user_rflags & UINT64_C(0x2)) == 0u ||
        (frame->user_rflags & UINT64_C(0x0000000000027200)) != 0u) {
        return DAK_DABI64_PROCESS_INVALID_USER_RETURN;
    }
    return DAK_DABI64_PROCESS_OK;
}

int dak_dabi64_process_user_range_valid(uint64_t address, uint64_t bytes)
{
    if (bytes == 0u) return address <= DAK_DABI64_USER_LIMIT;
    if (address == 0u || address >= DAK_DABI64_USER_LIMIT) return 0;
    return bytes <= DAK_DABI64_USER_LIMIT - address;
}
