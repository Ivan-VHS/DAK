#ifndef DAK_COMPUTE_HARDWARE_PROVIDER_H
#define DAK_COMPUTE_HARDWARE_PROVIDER_H

#include "dak_compute_fabric.h"
#include "dak/graphics/hardware_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CF_HARDWARE_MATMUL_ABI_VERSION 1u
#define DAK_CF_HARDWARE_MATMUL_F32 UINT32_C(0x8002)
#define DAK_CF_HARDWARE_MAX_ELEMENTS 16777216u

typedef struct DakCfHardwareMatmulRequest {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t rows;
    uint32_t inner;
    uint32_t columns;
    uint32_t reserved;
} DakCfHardwareMatmulRequest;

/*
 * Caller-owned stable provider context. The device information is a snapshot
 * from the graphics API; the driver revalidates allocations on every dispatch.
 */
typedef struct DakCfHardwareDeviceContext {
    DakHwDeviceInfo device;
    uint64_t memory_budget_bytes;
    uint64_t next_sequence;
} DakCfHardwareDeviceContext;

/*
 * Register every detected local, non-software graphics device that exposes a
 * compute queue and device-local memory. Context storage must outlive the
 * registry entries. PCIe bus identity is reported only when the backend has
 * positively identified the location; otherwise the API bus is retained.
 */
DakCfStatus dak_cf_register_hardware_devices(
    DakCfRegistry *registry,
    DakCfHardwareDeviceContext *contexts,
    size_t context_capacity,
    size_t *registered_count
);

#ifdef __cplusplus
}
#endif

#endif
