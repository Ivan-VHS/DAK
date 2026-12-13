#ifndef DAK_HYPERVISOR_H
#define DAK_HYPERVISOR_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_HV_MAX_VCPUS 16u
#define DAK_HV_MIN_MEMORY_BYTES (64u * 1024u * 1024u)
#define DAK_HV_MEMORY_ALIGNMENT (2u * 1024u * 1024u)
#define DAK_HV_FEATURE_VMX       (UINT64_C(1) << 0u)
#define DAK_HV_FEATURE_SVM       (UINT64_C(1) << 1u)
#define DAK_HV_FEATURE_EPT       (UINT64_C(1) << 2u)
#define DAK_HV_FEATURE_NPT       (UINT64_C(1) << 3u)
#define DAK_HV_FEATURE_IOMMU     (UINT64_C(1) << 4u)
#define DAK_HV_FEATURE_IRQ_REMAP  (UINT64_C(1) << 5u)
typedef enum dak_hv_status {
    DAK_HV_OK = 0, DAK_HV_INVALID_ARGUMENT, DAK_HV_UNSUPPORTED,
    DAK_HV_RESOURCE_LIMIT, DAK_HV_BACKEND_FAILURE,
    DAK_HV_INVALID_STATE, DAK_HV_INVALID_VCPU
} dak_hv_status;
typedef enum dak_hv_state {
    DAK_HV_EMPTY = 0, DAK_HV_CREATED, DAK_HV_RUNNING, DAK_HV_STOPPED
} dak_hv_state;
typedef struct dak_hv_host {
    uint64_t features;
    uint64_t maximum_guest_memory;
    uint32_t maximum_vcpus;
    uint32_t reserved;
} dak_hv_host;
typedef struct dak_hv_config {
    uint64_t guest_memory_bytes;
    uint32_t vcpu_count;
    uint32_t reserved;
    uint8_t require_iommu;
    uint8_t require_interrupt_remapping;
    uint8_t reserved_flags[6];
} dak_hv_config;
typedef struct dak_hv_backend {
    void *context;
    int (*create)(void *context, const dak_hv_config *config,
                  uint64_t *backend_handle);
    int (*run_vcpu)(void *context, uint64_t backend_handle,
                    uint32_t vcpu_index, uint64_t exit_budget);
    int (*stop)(void *context, uint64_t backend_handle);
    int (*destroy)(void *context, uint64_t backend_handle);
} dak_hv_backend;
typedef struct dak_hv_vm {
    dak_hv_config config;
    dak_hv_backend backend;
    uint64_t backend_handle;
    uint64_t generation;
    dak_hv_state state;
} dak_hv_vm;
void dak_hv_vm_init(dak_hv_vm *vm);
/* Validation and lifecycle mediation only. A production VMX/SVM backend must
 * be separately implemented and qualified before hardware virtualization. */
dak_hv_status dak_hv_validate_config(
    const dak_hv_host *host, const dak_hv_config *config);
dak_hv_status dak_hv_vm_create(
    dak_hv_vm *vm, const dak_hv_host *host,
    const dak_hv_config *config, const dak_hv_backend *backend,
    uint64_t generation);
dak_hv_status dak_hv_vm_run_vcpu(
    dak_hv_vm *vm, uint32_t vcpu_index, uint64_t exit_budget);
dak_hv_status dak_hv_vm_stop(dak_hv_vm *vm);
dak_hv_status dak_hv_vm_destroy(dak_hv_vm *vm);
const char *dak_hv_status_name(dak_hv_status status);
#ifdef __cplusplus
}
#endif
#endif
