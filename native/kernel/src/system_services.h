#ifndef DUCKOS_SYSTEM_SERVICES_H
#define DUCKOS_SYSTEM_SERVICES_H
#include <stddef.h>
#include <stdint.h>
#include "boot_trace.h"
#include "device_registry.h"
#include "initramfs.h"
#include "netstack.h"
#include "service_registry.h"
#ifdef __cplusplus
extern "C" {
#endif
#define DUCK_NATIVE_SERVICE_ABI_VERSION 1u
#define DUCK_NATIVE_SERVICE_COUNT 563u
#define DUCK_NATIVE_SERVICE_MAX_OUTPUT_BYTES 65536u

typedef enum DuckNativeServiceGroup {
 DUCK_NATIVE_GROUP_BOOT=1, DUCK_NATIVE_GROUP_PROCESS, DUCK_NATIVE_GROUP_MEMORY,
 DUCK_NATIVE_GROUP_STORAGE, DUCK_NATIVE_GROUP_NETWORK, DUCK_NATIVE_GROUP_DEVICE,
 DUCK_NATIVE_GROUP_SECURITY, DUCK_NATIVE_GROUP_SERVICES, DUCK_NATIVE_GROUP_DIAGNOSTICS,
 DUCK_NATIVE_GROUP_PACKAGES, DUCK_NATIVE_GROUP_DESKTOP, DUCK_NATIVE_GROUP_CONFIG,
 DUCK_NATIVE_GROUP_POWER, DUCK_NATIVE_GROUP_BACKUP, DUCK_NATIVE_GROUP_DEVELOPER,
 DUCK_NATIVE_GROUP_MAINTENANCE
} DuckNativeServiceGroup;
typedef enum DuckNativeServiceEffect {
 DUCK_NATIVE_EFFECT_READ_ONLY=1, DUCK_NATIVE_EFFECT_MUTATION,
 DUCK_NATIVE_EFFECT_PRIVILEGED, DUCK_NATIVE_EFFECT_DEVICE, DUCK_NATIVE_EFFECT_POWER
} DuckNativeServiceEffect;
typedef enum DuckNativeServiceAction {
 DUCK_NATIVE_ACTION_INSPECT=1, DUCK_NATIVE_ACTION_QUERY,
 DUCK_NATIVE_ACTION_PREPARE, DUCK_NATIVE_ACTION_APPLY
} DuckNativeServiceAction;
typedef enum DuckNativeServiceStatus {
 DUCK_NATIVE_STATUS_OK=0, DUCK_NATIVE_STATUS_PLAN_READY,
 DUCK_NATIVE_STATUS_INVALID_ARGUMENT, DUCK_NATIVE_STATUS_UNSUPPORTED_ABI,
 DUCK_NATIVE_STATUS_NOT_FOUND, DUCK_NATIVE_STATUS_ACCESS_DENIED,
 DUCK_NATIVE_STATUS_PROVIDER_UNAVAILABLE, DUCK_NATIVE_STATUS_READ_ONLY,
 DUCK_NATIVE_STATUS_DRY_RUN_REQUIRED, DUCK_NATIVE_STATUS_CONSENT_REQUIRED,
 DUCK_NATIVE_STATUS_ELEVATION_REQUIRED, DUCK_NATIVE_STATUS_BUFFER_TOO_SMALL,
 DUCK_NATIVE_STATUS_DATA_UNAVAILABLE, DUCK_NATIVE_STATUS_PROVIDER_FAILURE
} DuckNativeServiceStatus;
enum {
 DUCK_NATIVE_REQUEST_DRY_RUN=1u<<0,
 DUCK_NATIVE_REQUEST_OPERATOR_CONSENT=1u<<1,
 DUCK_NATIVE_REQUEST_ELEVATED_CONSENT=1u<<2,
 DUCK_NATIVE_REQUEST_KNOWN_FLAGS=(1u<<3)-1u
};
#define DUCK_NATIVE_CAP_OBSERVE(group) (UINT64_C(1)<<((uint32_t)(group)-1u))
#define DUCK_NATIVE_CAP_MANAGE(group) (UINT64_C(1)<<(16u+(uint32_t)(group)-1u))
#define DUCK_NATIVE_CAP_ADMIN (UINT64_C(1)<<32u)

typedef struct DuckNativeServiceDescriptor {
 uint32_t id; const char *name; DuckNativeServiceGroup group; DuckNativeServiceEffect effect;
} DuckNativeServiceDescriptor;
typedef struct DuckNativeServiceRequest {
 uint32_t abi_version, service_id, principal_id, principal_generation, action, flags;
 uint64_t capabilities, argument0, argument1;
 /* Kernel-owned frame/data only; user buffers must be copied before dispatch. */
 const void *input;
 size_t input_size;
 void *output; size_t output_capacity;
} DuckNativeServiceRequest;
typedef struct DuckNativeServiceResponse {
 DuckNativeServiceStatus status;
 uint32_t service_id, effect, native_handler_present;
 uint64_t value0, value1, value2;
 size_t output_bytes;
} DuckNativeServiceResponse;
typedef DuckNativeServiceStatus (*DuckNativeServiceProviderDispatch)(
 void *, const DuckNativeServiceDescriptor *, const DuckNativeServiceRequest *,
 DuckNativeServiceResponse *);
typedef enum DuckNativeProcessState {
 DUCK_NATIVE_PROCESS_READY=0,
 DUCK_NATIVE_PROCESS_RUNNING=1,
 DUCK_NATIVE_PROCESS_BLOCKED=2,
 DUCK_NATIVE_PROCESS_ZOMBIE=3
} DuckNativeProcessState;

#define DUCK_NATIVE_PROCESS_SNAPSHOT_CAPACITY 16u
#define DUCK_NATIVE_PROCESS_NAME_CAPACITY 32u
typedef struct DuckNativeProcessSnapshot {
 uint64_t id, parent_id;
 uint32_t state, reserved;
 int64_t exit_code;
 char name[DUCK_NATIVE_PROCESS_NAME_CAPACITY];
} DuckNativeProcessSnapshot;

typedef struct DuckNativeServiceContext {
 const duck_boot_trace *boot_trace;
 const duck_device_registry *devices;
    const duck_service_registry *service_registry;
    const void *initramfs_archive;
    uint64_t initramfs_archive_size;
 uint64_t memory_total_bytes, memory_available_bytes, logical_uptime_ticks, initramfs_entries;
 uint64_t memory_total_pages, memory_free_pages, memory_used_pages;
 uint64_t heap_allocations, heap_allocated_bytes, heap_peak_allocated_bytes;
 uint64_t process_count, process_current_id;
 uint64_t process_ready_count, process_running_count, process_blocked_count, process_zombie_count;
 const DuckNativeProcessSnapshot *process_snapshot;
 size_t process_snapshot_count;
 uint64_t vfs_node_count, vfs_descriptor_count, vfs_used_bytes, vfs_capacity_bytes, vfs_empty_files;
 uint64_t security_event_count;
 uint64_t pci_discovered_count, pci_bound_count, pci_unbound_count, pci_failed_count, pci_driver_count;
 uint64_t acpi_local_apic_address, acpi_mcfg_allocation_count;
 uint64_t acpi_processor_count, acpi_ioapic_count, acpi_interrupt_override_count;
 uint64_t xhci_controller_count, xhci_halted_count;
 uint64_t xhci_controller_count, xhci_halted_count;
 uint32_t memory_available_valid, initramfs_validated, cpu_online_count,
          cpu_topology_complete, uptime_ticks_valid, framebuffer_state_known,
          framebuffer_present, kernel_ready, device_enumeration_complete, device_pci_scan_complete, device_usb_scan_complete, device_acpi_scan_complete, acpi_rsdp_valid, acpi_madt_valid, acpi_mcfg_valid, pci_scan_truncated, process_table_ready, vfs_ready, heap_ready, security_ready;
 DuckNativeServiceProviderDispatch provider_dispatch;
 void *provider_context;
} DuckNativeServiceContext;

const DuckNativeServiceDescriptor *duck_native_service_lookup(uint32_t service_id);
size_t duck_native_service_count(void);
size_t duck_native_service_implemented_count(void);
int duck_native_service_is_implemented(uint32_t service_id);
int duck_native_service_catalog_valid(void);
DuckNativeServiceStatus duck_native_service_call(const DuckNativeServiceContext *,
 const DuckNativeServiceRequest *, DuckNativeServiceResponse *);
const char *duck_native_service_status_name(DuckNativeServiceStatus);
#ifdef __cplusplus
}
#endif
#endif
