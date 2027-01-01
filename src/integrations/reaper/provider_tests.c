#include "app_request.h"

#include <assert.h>
#include <stdint.h>

int main(void) {
    assert(dak_reaper_provider_abi_compatible_v1(1u) == 1u);
    assert(dak_reaper_provider_abi_compatible_v1(2u) == 0u);

    assert(dak_reaper_process_admit_v1(UINT64_C(42), UINT64_C(7)) ==
        DAK_REAPER_APP_STATUS_VALID);
    assert(dak_reaper_process_admit_v1(UINT64_C(0), UINT64_C(7)) ==
        DAK_REAPER_APP_STATUS_INVALID_IDENTITY);
    assert(dak_reaper_process_admit_v1(UINT64_C(42), UINT64_C(0)) ==
        DAK_REAPER_APP_STATUS_MISSING_CAPABILITY);

    assert(dak_reaper_memory_map_validate_v1(
        UINT64_C(42), UINT64_C(7), UINT64_C(0x10000), UINT64_C(0x20000),
        UINT64_C(4096), UINT32_C(4096),
        DAK_REAPER_APP_PERMISSION_READ | DAK_REAPER_APP_PERMISSION_WRITE
    ) == DAK_REAPER_APP_STATUS_VALID);

    assert(dak_reaper_memory_map_validate_v1(
        UINT64_C(42), UINT64_C(7), UINT64_C(0x10000), UINT64_C(0x20000),
        UINT64_C(4096), UINT32_C(4096),
        DAK_REAPER_APP_PERMISSION_READ | DAK_REAPER_APP_PERMISSION_WRITE |
        DAK_REAPER_APP_PERMISSION_EXECUTE
    ) == DAK_REAPER_APP_STATUS_FORBIDDEN_WX);

    assert(dak_reaper_memory_map_validate_v1(
        UINT64_C(42), UINT64_C(7), UINT64_C(0x10001), UINT64_C(0x20000),
        UINT64_C(4096), UINT32_C(4096),
        DAK_REAPER_APP_PERMISSION_READ
    ) == DAK_REAPER_APP_STATUS_INVALID_ALIGNMENT);

    assert(dak_reaper_memory_map_validate_v1(
        UINT64_C(42), UINT64_C(7), UINT64_C(0x10000), UINT64_C(0x20000),
        UINT64_C(0), UINT32_C(4096), DAK_REAPER_APP_PERMISSION_READ
    ) == DAK_REAPER_APP_STATUS_INVALID_MEMORY_RANGE);

    return 0;
}
