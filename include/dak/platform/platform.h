#ifndef DAK_PLATFORM_PLATFORM_H
#define DAK_PLATFORM_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

#include "capability_ledger.h"
#include "firewall.h"
#include "frame_allocator.h"
#include "config_store.h"
#include "service_registry.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PLATFORM_ABI_VERSION 1u
#define DAK_PLATFORM_MAX_DOMAINS 24u
#define DAK_PLATFORM_METRIC_CAPACITY 7u
#define DAK_PLATFORM_SNAPSHOT_BYTES 128u
#define DAK_PLATFORM_MAX_SAFE_INTEGER UINT64_C(4503599627370495)
#define DAK_PLATFORM_PROVIDER_OBJECT_GENERATION UINT64_C(1)

#define DAK_PLATFORM_OBJECT_BOOT UINT64_C(0x4455434B424F4F54)
#define DAK_PLATFORM_OBJECT_MEMORY UINT64_C(0x4455434B4D454D31)
#define DAK_PLATFORM_OBJECT_NETWORK UINT64_C(0x4455434B4E455431)
#define DAK_PLATFORM_OBJECT_SERVICES UINT64_C(0x4455434B53525631)
#define DAK_PLATFORM_OBJECT_CONFIGURATION UINT64_C(0x4455434B43464731)

typedef enum DakPlatformDomainV1 {
    DAK_PLATFORM_DOMAIN_INVALID = 0,
    DAK_PLATFORM_DOMAIN_BOOT = 1,
    DAK_PLATFORM_DOMAIN_KERNEL = 2,
    DAK_PLATFORM_DOMAIN_MEMORY = 3,
    DAK_PLATFORM_DOMAIN_PROCESS = 4,
    DAK_PLATFORM_DOMAIN_SERVICES = 5,
    DAK_PLATFORM_DOMAIN_CONFIGURATION = 6,
    DAK_PLATFORM_DOMAIN_FILESYSTEM = 7,
    DAK_PLATFORM_DOMAIN_DEVICE = 8,
    DAK_PLATFORM_DOMAIN_GRAPHICS = 9,
    DAK_PLATFORM_DOMAIN_DESKTOP = 10,
    DAK_PLATFORM_DOMAIN_NETWORK = 11,
    DAK_PLATFORM_DOMAIN_SECURITY = 12,
    DAK_PLATFORM_DOMAIN_COMPATIBILITY = 13,
    DAK_PLATFORM_DOMAIN_GAMING = 14,
    DAK_PLATFORM_DOMAIN_RENDERING = 15,
    DAK_PLATFORM_DOMAIN_AUDIO = 16,
    DAK_PLATFORM_DOMAIN_INPUT = 17,
    DAK_PLATFORM_DOMAIN_POWER = 18,
    DAK_PLATFORM_DOMAIN_OBSERVABILITY = 19,
    DAK_PLATFORM_DOMAIN_PACKAGES = 20,
    DAK_PLATFORM_DOMAIN_VIRTUALIZATION = 21,
    DAK_PLATFORM_DOMAIN_TOOLCHAIN = 22,
    DAK_PLATFORM_DOMAIN_ACCESSIBILITY = 23,
    DAK_PLATFORM_DOMAIN_REALTIME = 24
} DakPlatformDomainV1;

typedef enum DakPlatformStatusV1 {
    DAK_PLATFORM_OK = 0,
    DAK_PLATFORM_INVALID_ARGUMENT = -1,
    DAK_PLATFORM_ABI_MISMATCH = -2,
    DAK_PLATFORM_UNSUPPORTED_DOMAIN = -3,
    DAK_PLATFORM_PROVIDER_UNAVAILABLE = -4,
    DAK_PLATFORM_INVALID_PROVIDER_STATE = -5,
    DAK_PLATFORM_INVALID_SNAPSHOT = -6,
    DAK_PLATFORM_ACCESS_DENIED = -7,
    DAK_PLATFORM_QUOTA_EXCEEDED = -8,
    DAK_PLATFORM_SEQUENCE_ERROR = -9,
    DAK_PLATFORM_LEDGER_FAILURE = -10,
    DAK_PLATFORM_OVERFLOW = -11
} DakPlatformStatusV1;

typedef enum DakPlatformFirmwareV1 {
    DAK_PLATFORM_FIRMWARE_BIOS = 1u,
    DAK_PLATFORM_FIRMWARE_UEFI = 2u
} DakPlatformFirmwareV1;

typedef enum DakPlatformBootStageV1 {
    DAK_PLATFORM_BOOT_STAGE_KERNEL = 1u,
    DAK_PLATFORM_BOOT_STAGE_USERSPACE = 2u
} DakPlatformBootStageV1;

/*
 * Evidence copied by the boot owner after handoff and initramfs validation.
 * It contains no physical pointers and cannot itself authorize a boot action.
 */
typedef struct DakPlatformBootEvidenceV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t architecture_x86_64;
    uint32_t firmware;
    uint32_t completed_stage;
    uint32_t handoff_valid;
    uint32_t initramfs_valid;
    uint32_t secure_boot_enabled;
    uint64_t initramfs_entry_count;
} DakPlatformBootEvidenceV1;

/* Fixed-width, pointer-free result suitable for copying through DABI64. */
typedef struct DakPlatformSnapshotV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t domain;
    uint32_t metric_count;
    uint64_t generation;
    uint64_t metrics[DAK_PLATFORM_METRIC_CAPACITY];
} DakPlatformSnapshotV1;

typedef void (*DakPlatformLockFn)(void *context);

typedef struct DakPlatformProvidersV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t generation;
    void *lock_context;
    DakPlatformLockFn lock;
    DakPlatformLockFn unlock;
    const DakPlatformBootEvidenceV1 *boot;
    const DAK_frame_allocator *memory;
    const dak_net_firewall *network;
    const DakServiceRegistryV1 *services;
    const DakConfigStoreV1 *configuration;
} DakPlatformProvidersV1;

typedef struct DakPlatformCapabilityBindingV1 {
    uint32_t domain;
    uint32_t active;
    dak_capability_handle handle;
} DakPlatformCapabilityBindingV1;

/*
 * Kernel-owned call authority. The syscall dispatcher fills caller and the
 * capability bindings from current-task state. User arguments never carry
 * caller identities or capability handles.
 */
typedef struct DakPlatformAuthorityV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    dak_capability_ledger *ledger;
    dak_capability_principal caller;
    uint64_t monotonic_now;
    uint32_t binding_count;
    uint32_t reserved;
    DakPlatformCapabilityBindingV1 bindings[DAK_PLATFORM_MAX_DOMAINS];
} DakPlatformAuthorityV1;

typedef struct DakPlatformTicketV1 {
    uint32_t abi_version;
    uint32_t domain;
    dak_capability_ticket ledger_ticket;
} DakPlatformTicketV1;

/* Native read-only provider functions. Mutating operations are intentionally absent. */
DakPlatformStatusV1 dak_platform_provider_validate(
    const DakPlatformProvidersV1 *providers
);
DakPlatformStatusV1 dak_platform_snapshot_validate(
    const DakPlatformSnapshotV1 *snapshot
);
DakPlatformStatusV1 dak_platform_provider_read_snapshot(
    const DakPlatformProvidersV1 *providers,
    DakPlatformDomainV1 domain,
    DakPlatformSnapshotV1 *snapshot
);

/* Kernel capability bridge. Caller identity and handles are trusted kernel data. */
uint64_t dak_platform_domain_object_id(DakPlatformDomainV1 domain);
DakPlatformStatusV1 dak_platform_authority_validate(
    const DakPlatformAuthorityV1 *authority
);
DakPlatformStatusV1 dak_platform_authorize_read(
    const DakPlatformAuthorityV1 *authority,
    DakPlatformDomainV1 domain,
    uint64_t sequence,
    DakPlatformTicketV1 *ticket
);
DakPlatformStatusV1 dak_platform_commit_read(
    const DakPlatformAuthorityV1 *authority,
    DakPlatformTicketV1 ticket,
    uint64_t actual_bytes
);
DakPlatformStatusV1 dak_platform_abort_read(
    const DakPlatformAuthorityV1 *authority,
    DakPlatformTicketV1 ticket
);

const char *dak_platform_status_name(DakPlatformStatusV1 status);

#ifdef __cplusplus
}
#endif

#if defined(__cplusplus)
static_assert(sizeof(DakPlatformSnapshotV1) == 80u, "platform snapshot v1 layout changed");
#else
_Static_assert(sizeof(DakPlatformSnapshotV1) == 80u, "platform snapshot v1 layout changed");
#endif

#endif
