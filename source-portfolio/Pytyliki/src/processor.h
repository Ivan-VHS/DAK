#ifndef PYTYLIKI_PROCESSOR_H
#define PYTYLIKI_PROCESSOR_H
#include "core.h"
#include <stdint.h>
#define PL_ARCH_MAX 32
typedef struct { pl_cpu_info base; char architecture[PL_ARCH_MAX]; unsigned is_e2k_target:1; unsigned mcst_lcc:1; unsigned lcc_major; uint64_t physical_memory_mib; uint64_t available_memory_mib; unsigned sse2:1; unsigned sse42:1; unsigned avx_hw:1; unsigned osxsave:1; unsigned avx_os_state:1; unsigned avx512_os_state:1; unsigned avx:1; unsigned avx2_hw:1; unsigned avx2:1; unsigned avx512f_hw:1; unsigned avx512f:1; unsigned aes:1; unsigned fma_hw:1; unsigned fma:1; unsigned virtualization:1; unsigned cpuid_available:1; } pl_processor_snapshot;
typedef struct { unsigned neon_known:1; unsigned neon:1; unsigned arm_aes_known:1; unsigned arm_aes:1; unsigned sve_known:1; unsigned sve:1; } pl_processor_arm_capabilities;
int pl_processor_arm_scan(pl_processor_arm_capabilities *out);
typedef struct { uint64_t iterations; unsigned memory_mib; unsigned passes; double integer_ms; double memory_ms; double matrix_ms; uint64_t checksum; int integrity_ok; } pl_suite_result;
int pl_processor_scan(pl_processor_snapshot *out);
int pl_processor_benchmark_suite(uint64_t iterations,unsigned memory_mib,unsigned passes,pl_suite_result *out);
#endif
