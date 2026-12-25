#ifndef DAK_COMPUTE_PYTYLIKI_PROVIDER_H
#define DAK_COMPUTE_PYTYLIKI_PROVIDER_H

#include "dak_compute_fabric.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CF_MATMUL_F32_ABI_VERSION 1u
#define DAK_CF_JOB_MATMUL_F32 UINT32_C(0x8001)
#define DAK_CF_MATMUL_F32_MAX_ELEMENTS 16777216u

typedef struct DakCfMatmulF32Request {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t rows;
    uint32_t inner;
    uint32_t columns;
    uint32_t reserved;
} DakCfMatmulF32Request;

/*
 * Caller-owned context. memory_budget_bytes is an admission budget, not a
 * measurement of physical VRAM or a promise of resident host memory.
 */
typedef struct DakCfPytylikiCpuContext {
    uint64_t memory_budget_bytes;
} DakCfPytylikiCpuContext;

/*
 * Registers the local Pytyliki CPU reference provider. The Pytyliki kernel is
 * linked by the DAK root build when the pinned ecosystem/Pytyliki submodule
 * is available. No DMA, MMIO, network or privileged operation is performed.
 */
DakCfStatus dak_cf_register_pytyliki_cpu(
    DakCfRegistry *registry,
    DakCfPytylikiCpuContext *context,
    uint32_t device_id,
    uint64_t memory_budget_bytes
);

#ifdef __cplusplus
}
#endif

#endif
