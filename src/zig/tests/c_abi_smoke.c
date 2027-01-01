#include "ivhs_duck_zig.h"

#include <stdint.h>

int main(void) {
    if (ivhs_duck_zig_abi_version() != 1u) return 1;
    if (ivhs_duck_validate_physical_range(0x1000u, 0x1000u, 0x10000u) != 0u) return 2;
    if (ivhs_duck_validate_physical_range(0xF000u, 0x2000u, 0x10000u) != 2u) return 3;
    if (ivhs_duck_validate_physical_range(0x1000u, 0u, 0x10000u) != 1u) return 4;
    return 0;
}
