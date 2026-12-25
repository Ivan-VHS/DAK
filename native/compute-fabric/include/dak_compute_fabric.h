#ifndef DAK_COMPUTE_FABRIC_H
#define DAK_COMPUTE_FABRIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CF_ABI_VERSION 1u
#define DAK_CF_MAX_DEVICES 32u
#define DAK_CF_EVENT_CAPACITY 64u
#define DAK_CF_NAME_CAPACITY 32u

typedef enum DakCfStatus {
    DAK_CF_OK = 0,
    DAK_CF_INVALID_ARGUMENT,
    DAK_CF_CAPACITY,
    DAK_CF_NOT_FOUND,
    DAK_CF_PERMISSION,
    DAK_CF_UNSUPPORTED,
    DAK_CF_PROVIDER_ERROR
} DakCfStatus;

typedef enum DakCfBus {
    DAK_CF_BUS_HOST = 0,
    DAK_CF_BUS_PCI,
    DAK_CF_BUS_PCIE,
    DAK_CF_BUS_VIRTIO,
    DAK_CF_BUS_REMOTE,
    DAK_CF_BUS_WASM,
    DAK_CF_BUS_GRAPHICS_API
} DakCfBus;

typedef enum DakCfJobOperation {
    DAK_CF_JOB_COPY = 1,
    DAK_CF_JOB_PROVIDER_DEFINED = 0x8000
} DakCfJobOperation;

#define DAK_CF_CAP_CPU_REFERENCE       (UINT64_C(1) << 0)
#define DAK_CF_CAP_SIMD                (UINT64_C(1) << 1)
#define DAK_CF_CAP_TENSOR              (UINT64_C(1) << 2)
#define DAK_CF_CAP_FP16                (UINT64_C(1) << 3)
#define DAK_CF_CAP_INT8                (UINT64_C(1) << 4)
#define DAK_CF_CAP_PACKED_Q4           (UINT64_C(1) << 5)
#define DAK_CF_CAP_PACKED_Q6           (UINT64_C(1) << 6)
#define DAK_CF_CAP_DMA                 (UINT64_C(1) << 7)
#define DAK_CF_CAP_IOMMU               (UINT64_C(1) << 8)
#define DAK_CF_CAP_PEER_MEMORY         (UINT64_C(1) << 9)
#define DAK_CF_CAP_CXL_MEMORY          (UINT64_C(1) << 10)
#define DAK_CF_CAP_RDMA                (UINT64_C(1) << 11)
#define DAK_CF_CAP_CONFIDENTIAL_MEMORY (UINT64_C(1) << 12)
#define DAK_CF_CAP_REMOTE_ATTESTATION  (UINT64_C(1) << 13)
#define DAK_CF_CAP_MEMORY_TAGGING      (UINT64_C(1) << 14)
#define DAK_CF_CAP_CAPABILITY_POINTERS (UINT64_C(1) << 15)
#define DAK_CF_CAP_WASM_SANDBOX        (UINT64_C(1) << 16)
#define DAK_CF_CAP_GPU                 (UINT64_C(1) << 17)
#define DAK_CF_CAP_COMPUTE             (UINT64_C(1) << 18)
#define DAK_CF_CAP_FP32                (UINT64_C(1) << 19)

typedef struct DakCfJob {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t operation;
    uint32_t tenant_id;
    uint64_t required_capabilities;
    const void *input;
    size_t input_bytes;
    void *output;
    size_t output_capacity;
} DakCfJob;

typedef struct DakCfResult {
    size_t output_bytes;
    uint64_t provider_sequence;
    uint32_t status_code;
} DakCfResult;

typedef DakCfStatus (*DakCfSubmitFn)(void *provider_context,
                                     const DakCfJob *job,
                                     DakCfResult *result);
typedef DakCfStatus (*DakCfDmaMapFn)(void *provider_context, void *address,
                                     size_t length, uint64_t *mapping_handle);
typedef DakCfStatus (*DakCfDmaUnmapFn)(void *provider_context,
                                       uint64_t mapping_handle);

typedef struct DakCfProviderOps {
    uint32_t abi_version;
    uint32_t struct_size;
    DakCfSubmitFn submit;
    DakCfDmaMapFn dma_map;
    DakCfDmaUnmapFn dma_unmap;
} DakCfProviderOps;

typedef struct DakCfDeviceDescriptor {
    uint32_t device_id;
    uint16_t vendor_id;
    uint16_t product_id;
    DakCfBus bus;
    uint64_t capabilities;
    uint64_t memory_bytes;
    size_t dma_alignment;
    char name[DAK_CF_NAME_CAPACITY];
    DakCfProviderOps ops;
    void *provider_context;
} DakCfDeviceDescriptor;

typedef struct DakCfRegistry {
    DakCfDeviceDescriptor devices[DAK_CF_MAX_DEVICES];
    size_t count;
} DakCfRegistry;

void dak_cf_registry_init(DakCfRegistry *registry);
DakCfStatus dak_cf_register_device(DakCfRegistry *registry,
                                   const DakCfDeviceDescriptor *descriptor);
DakCfStatus dak_cf_find_device(const DakCfRegistry *registry,
                               uint32_t device_id,
                               const DakCfDeviceDescriptor **descriptor_out);
DakCfStatus dak_cf_select_device(const DakCfRegistry *registry,
                                 uint64_t required_capabilities,
                                 uint64_t minimum_memory_bytes,
                                 const DakCfDeviceDescriptor **descriptor_out);
DakCfStatus dak_cf_submit(const DakCfRegistry *registry, const DakCfJob *job,
                          DakCfResult *result, uint32_t *selected_device_id);
DakCfStatus dak_cf_dma_map(const DakCfDeviceDescriptor *device, void *address,
                           size_t length, uint64_t *mapping_handle);
DakCfStatus dak_cf_dma_unmap(const DakCfDeviceDescriptor *device,
                             uint64_t mapping_handle);

typedef enum DakCfNetworkPolicy {
    DAK_CF_NETWORK_NONE = 0,
    DAK_CF_NETWORK_LOOPBACK,
    DAK_CF_NETWORK_ALLOWLIST
} DakCfNetworkPolicy;

typedef struct DakCfSandboxPolicy {
    uint64_t memory_limit_bytes;
    uint64_t cpu_time_limit_ns;
    uint32_t maximum_processes;
    uint32_t maximum_open_files;
    uint64_t allowed_capabilities;
    DakCfNetworkPolicy network_policy;
    uint8_t allow_device_dma;
    uint8_t allow_host_filesystem;
    uint8_t reserved[6];
} DakCfSandboxPolicy;

DakCfStatus dak_cf_validate_sandbox_policy(const DakCfSandboxPolicy *policy);

typedef enum DakCfEventType {
    DAK_CF_EVENT_DEVICE_REGISTERED = 1,
    DAK_CF_EVENT_DEVICE_SELECTED,
    DAK_CF_EVENT_JOB_SUBMITTED,
    DAK_CF_EVENT_JOB_REJECTED,
    DAK_CF_EVENT_DMA_MAPPED,
    DAK_CF_EVENT_DMA_UNMAPPED
} DakCfEventType;

typedef struct DakCfEvent {
    uint64_t sequence;
    uint64_t monotonic_hint;
    uint32_t type;
    uint32_t device_id;
    uint32_t tenant_id;
    uint32_t status;
} DakCfEvent;

typedef struct DakCfEventRing {
    DakCfEvent events[DAK_CF_EVENT_CAPACITY];
    size_t head;
    size_t count;
    uint64_t next_sequence;
    uint64_t dropped;
} DakCfEventRing;

void dak_cf_event_ring_init(DakCfEventRing *ring);
DakCfStatus dak_cf_event_push(DakCfEventRing *ring, DakCfEventType type,
                              uint32_t device_id, uint32_t tenant_id,
                              DakCfStatus status);
size_t dak_cf_event_snapshot(const DakCfEventRing *ring, DakCfEvent *output,
                             size_t output_capacity);
const char *dak_cf_status_name(DakCfStatus status);

#ifdef __cplusplus
}
#endif

#endif
