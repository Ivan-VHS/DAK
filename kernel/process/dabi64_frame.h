#ifndef DAK_KERNEL_DABI64_FRAME_H
#define DAK_KERNEL_DABI64_FRAME_H

#include <stddef.h>
#include <stdint.h>

#include "dak/reaper/dabi64_process.h"

#ifdef __cplusplus
extern "C" {
#endif

DakDabi64ProcessStatus dakos_kernel_dabi64_process_frame_validate(
    const DakDabi64ProcessFrameV1 *frame,
    size_t frame_size,
    uint32_t abi_version
);

int dakos_kernel_dabi64_user_range_valid(uint64_t address, uint64_t bytes);

#ifdef __cplusplus
}
#endif

#endif
