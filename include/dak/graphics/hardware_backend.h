#ifndef DAK_GRAPHICS_HARDWARE_BACKEND_H
#define DAK_GRAPHICS_HARDWARE_BACKEND_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_HW_ABI_VERSION 1u
#define DAK_HW_MAX_DEVICES 64u
#define DAK_HW_NAME_CAPACITY 256u
#define DAK_HW_DRIVER_CAPACITY 128u

typedef enum DakHwBackend {
    DAK_HW_BACKEND_ALL = 0,
    DAK_HW_BACKEND_VULKAN = 1,
    DAK_HW_BACKEND_D3D12 = 2
} DakHwBackend;

typedef enum DakHwStatus {
    DAK_HW_OK = 0,
    DAK_HW_INVALID_ARGUMENT = -1,
    DAK_HW_UNSUPPORTED = -2,
    DAK_HW_NO_DEVICE = -3,
    DAK_HW_CAPACITY = -4,
    DAK_HW_DRIVER_ERROR = -5,
    DAK_HW_DEVICE_LOST = -6,
    DAK_HW_VALIDATION_FAILED = -7
} DakHwStatus;

#define DAK_HW_QUEUE_GRAPHICS (1u << 0u)
#define DAK_HW_QUEUE_COMPUTE  (1u << 1u)
#define DAK_HW_QUEUE_TRANSFER (1u << 2u)
#define DAK_HW_DEVICE_DISCRETE (1u << 0u)
#define DAK_HW_DEVICE_INTEGRATED (1u << 1u)
#define DAK_HW_DEVICE_VIRTUAL (1u << 2u)
#define DAK_HW_DEVICE_SOFTWARE (1u << 3u)
#define DAK_HW_DEVICE_PCI_LOCATION_VALID (1u << 4u)
#define DAK_HW_DEVICE_MEMORY_BUDGET_VALID (1u << 5u)
#define DAK_HW_DEVICE_PCI_LOCATION_PARTIAL (1u << 6u)

typedef struct DakHwDeviceInfo {
    uint32_t abi_version;
    uint32_t struct_size;
    DakHwBackend backend;
    uint32_t device_index;
    uint32_t vendor_id;
    uint32_t device_id;
    uint32_t subsystem_id;
    uint32_t revision;
    uint32_t flags;
    uint32_t queue_capabilities;
    uint32_t queue_family_count;
    uint32_t compute_queue_count;
    uint32_t api_version;
    uint32_t driver_version;
    uint32_t pci_domain;
    uint32_t pci_bus;
    uint32_t pci_device;
    uint32_t pci_function;
    uint32_t luid_low;
    int32_t luid_high;
    uint64_t device_local_memory_bytes;
    uint64_t local_memory_budget_bytes;
    uint64_t local_memory_usage_bytes;
    char name[DAK_HW_NAME_CAPACITY];
    char driver[DAK_HW_DRIVER_CAPACITY];
} DakHwDeviceInfo;

typedef struct DakHwMatmulRequest {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t rows;
    uint32_t inner;
    uint32_t columns;
    uint32_t warmup_iterations;
    uint32_t measured_iterations;
    uint32_t allow_software_device;
} DakHwMatmulRequest;

typedef struct DakHwMatmulResult {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t backend;
    uint32_t device_index;
    uint32_t validated;
    uint32_t warmup_iterations;
    uint32_t measured_iterations;
    uint32_t gpu_timestamps_valid;
    uint32_t reserved;
    uint64_t operations;
    uint64_t input_bytes;
    uint64_t output_bytes;
    uint64_t host_wall_time_ns;
    uint64_t host_submit_wait_time_ns;
    uint64_t minimum_kernel_time_ns;
    uint64_t median_kernel_time_ns;
    uint64_t mean_kernel_time_ns;
    double minimum_gflops;
    double median_gflops;
    double mean_gflops;
    double maximum_absolute_error;
    double checksum_error;
    double checksum;
} DakHwMatmulResult;

/*
 * Enumerates adapters through the native API. PCI coordinates are marked valid
 * only when the backend can query a real PCI bus location. Device-local memory
 * is kept distinct from the process' allocatable memory budget.
 */
DakHwStatus dak_hw_enumerate(
    DakHwBackend backend,
    DakHwDeviceInfo *devices,
    size_t device_capacity,
    size_t *device_count
);

/*
 * Executes an actual FP32 matrix-multiply compute workload on the selected
 * physical device. Software devices require allow_software_device != 0.
 * The result is returned only after the readback has passed CPU validation.
 */
DakHwStatus dak_hw_matmul_f32(
    DakHwBackend backend,
    uint32_t device_index,
    const DakHwMatmulRequest *request,
    const float *left,
    size_t left_elements,
    const float *right,
    size_t right_elements,
    float *output,
    size_t output_elements,
    DakHwMatmulResult *result
);

DakHwStatus dak_hw_matmul_benchmark(
    DakHwBackend backend,
    uint32_t device_index,
    const DakHwMatmulRequest *request,
    DakHwMatmulResult *result
);

const char *dak_hw_status_name(DakHwStatus status);
const char *dak_hw_backend_name(DakHwBackend backend);
uint32_t dak_hw_compiled_backends(void);

#ifdef __cplusplus
}
#endif

#endif
