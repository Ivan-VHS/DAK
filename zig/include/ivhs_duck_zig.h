#ifndef IVHS_DUCK_ZIG_H
#define IVHS_DUCK_ZIG_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* ABI v1: 0 valid, 1 empty extent, 2 outside the configured physical limit. */
uint32_t ivhs_duck_zig_abi_version(void);
uint8_t ivhs_duck_validate_physical_range(uint64_t base, uint64_t length, uint64_t physical_limit);
#ifdef __cplusplus
}
#endif
#endif
