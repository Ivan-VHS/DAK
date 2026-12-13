#include "hypervisor.h"
#include <string.h>
void dak_hv_vm_init(dak_hv_vm *vm) {
    if (vm != NULL) memset(vm, 0, sizeof(*vm));
}
dak_hv_status dak_hv_validate_config(
    const dak_hv_host *host, const dak_hv_config *config) {
    uint64_t required;
    size_t reserved_index;
    if (host == NULL || config == NULL || host->maximum_guest_memory == 0u ||
        host->maximum_vcpus == 0u || host->maximum_vcpus > DAK_HV_MAX_VCPUS ||
        config->reserved != 0u || config->require_iommu > 1u ||
        config->require_interrupt_remapping > 1u)
        return DAK_HV_INVALID_ARGUMENT;
    for (reserved_index = 0u; reserved_index < sizeof config->reserved_flags; ++reserved_index)
        if (config->reserved_flags[reserved_index] != 0u)
            return DAK_HV_INVALID_ARGUMENT;
    if (config->guest_memory_bytes < DAK_HV_MIN_MEMORY_BYTES ||
        config->guest_memory_bytes > host->maximum_guest_memory ||
        (config->guest_memory_bytes % DAK_HV_MEMORY_ALIGNMENT) != 0u ||
        config->vcpu_count == 0u || config->vcpu_count > host->maximum_vcpus)
        return DAK_HV_RESOURCE_LIMIT;
    required = (host->features & DAK_HV_FEATURE_VMX) != 0u
        ? DAK_HV_FEATURE_VMX | DAK_HV_FEATURE_EPT
        : DAK_HV_FEATURE_SVM | DAK_HV_FEATURE_NPT;
    if ((host->features & (DAK_HV_FEATURE_VMX | DAK_HV_FEATURE_SVM)) == 0u ||
        (host->features & required) != required)
        return DAK_HV_UNSUPPORTED;
    if (config->require_iommu != 0u &&
        (host->features & DAK_HV_FEATURE_IOMMU) == 0u)
        return DAK_HV_UNSUPPORTED;
    if (config->require_interrupt_remapping != 0u &&
        ((host->features & DAK_HV_FEATURE_IRQ_REMAP) == 0u ||
         (config->require_iommu == 0u &&
          (host->features & DAK_HV_FEATURE_IOMMU) == 0u)))
        return DAK_HV_UNSUPPORTED;
    return DAK_HV_OK;
}
dak_hv_status dak_hv_vm_create(
    dak_hv_vm *vm, const dak_hv_host *host, const dak_hv_config *config,
    const dak_hv_backend *backend, uint64_t generation) {
    uint64_t handle = 0u;
    dak_hv_status status;
    if (vm == NULL || backend == NULL || generation == 0u ||
        backend->create == NULL || backend->run_vcpu == NULL ||
        backend->stop == NULL || backend->destroy == NULL)
        return DAK_HV_INVALID_ARGUMENT;
    status = dak_hv_validate_config(host, config);
    if (status != DAK_HV_OK) return status;
    if (vm->state == DAK_HV_CREATED || vm->state == DAK_HV_RUNNING)
        return DAK_HV_INVALID_STATE;
    if (backend->create(backend->context, config, &handle) != 0 || handle == 0u)
        return DAK_HV_BACKEND_FAILURE;
    memset(vm, 0, sizeof(*vm));
    vm->config = *config;
    vm->backend = *backend;
    vm->backend_handle = handle;
    vm->generation = generation;
    vm->state = DAK_HV_CREATED;
    return DAK_HV_OK;
}
dak_hv_status dak_hv_vm_run_vcpu(
    dak_hv_vm *vm, uint32_t vcpu_index, uint64_t exit_budget) {
    if (vm == NULL || vm->state == DAK_HV_EMPTY) return DAK_HV_INVALID_STATE;
    if (vcpu_index >= vm->config.vcpu_count || exit_budget == 0u)
        return DAK_HV_INVALID_VCPU;
    if (vm->state == DAK_HV_STOPPED) return DAK_HV_INVALID_STATE;
    if (vm->backend.run_vcpu(vm->backend.context, vm->backend_handle,
                             vcpu_index, exit_budget) != 0)
        return DAK_HV_BACKEND_FAILURE;
    vm->state = DAK_HV_RUNNING;
    return DAK_HV_OK;
}
dak_hv_status dak_hv_vm_stop(dak_hv_vm *vm) {
    if (vm == NULL || vm->state == DAK_HV_EMPTY) return DAK_HV_INVALID_STATE;
    if (vm->state == DAK_HV_STOPPED || vm->state == DAK_HV_CREATED)
        return DAK_HV_OK;
    if (vm->backend.stop(vm->backend.context, vm->backend_handle) != 0)
        return DAK_HV_BACKEND_FAILURE;
    vm->state = DAK_HV_STOPPED;
    return DAK_HV_OK;
}
dak_hv_status dak_hv_vm_destroy(dak_hv_vm *vm) {
    if (vm == NULL || vm->state == DAK_HV_EMPTY) return DAK_HV_INVALID_STATE;
    if (vm->state == DAK_HV_RUNNING) return DAK_HV_INVALID_STATE;
    if (vm->backend.destroy(vm->backend.context, vm->backend_handle) != 0)
        return DAK_HV_BACKEND_FAILURE;
    memset(vm, 0, sizeof(*vm));
    return DAK_HV_OK;
}
const char *dak_hv_status_name(dak_hv_status status) {
    switch (status) {
        case DAK_HV_OK: return "ok";
        case DAK_HV_INVALID_ARGUMENT: return "invalid argument";
        case DAK_HV_UNSUPPORTED: return "unsupported host features";
        case DAK_HV_RESOURCE_LIMIT: return "resource limit";
        case DAK_HV_BACKEND_FAILURE: return "backend failure";
        case DAK_HV_INVALID_STATE: return "invalid state";
        case DAK_HV_INVALID_VCPU: return "invalid vCPU or exit budget";
        default: return "unknown hypervisor status";
    }
}
