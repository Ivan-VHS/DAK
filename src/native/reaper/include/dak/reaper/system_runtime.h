#ifndef DAK_SYSTEM_RUNTIME_H
#define DAK_SYSTEM_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#include <atomic>
typedef std::atomic<size_t> DakSystemAtomicSize;
extern "C" {
#else
#include <stdatomic.h>
typedef atomic_size_t DakSystemAtomicSize;
#endif

#define DAK_SYSTEM_RUNTIME_ABI 1U
#define DAK_SYSTEM_OPERATION_COUNT 20U
#define DAK_SYSTEM_MAX_DEPENDENCIES 256U
#define DAK_SYSTEM_LOG_MESSAGE_MAX 192U
#define DAK_SYSTEM_ACPI_HEADER_SIZE 36U

typedef enum {
    DAK_SYSTEM_OK = 0,
    DAK_SYSTEM_INVALID_ARGUMENT,
    DAK_SYSTEM_NOT_FOUND,
    DAK_SYSTEM_PERMISSION_DENIED,
    DAK_SYSTEM_ADAPTER_UNAVAILABLE,
    DAK_SYSTEM_PROFILE_DENIED,
    DAK_SYSTEM_INVALID_FORMAT,
    DAK_SYSTEM_OUT_OF_RANGE,
    DAK_SYSTEM_CAPACITY,
    DAK_SYSTEM_DEPENDENCY_CYCLE,
    DAK_SYSTEM_QUEUE_EMPTY,
    DAK_SYSTEM_QUEUE_FULL,
    DAK_SYSTEM_CHECKSUM_INVALID,
    DAK_SYSTEM_SIGNATURE_INVALID,
    DAK_SYSTEM_DIMENSION_MISMATCH,
    DAK_SYSTEM_OVERFLOW
} DakSystemStatus;

typedef enum {
    DAK_SYSTEM_PROFILE_HOSTED = UINT32_C(1) << 0,
    DAK_SYSTEM_PROFILE_KERNEL = UINT32_C(1) << 1,
    DAK_SYSTEM_PROFILE_BOOT = UINT32_C(1) << 2,
    DAK_SYSTEM_PROFILE_HYPERVISOR = UINT32_C(1) << 3,
    DAK_SYSTEM_PROFILE_FREESTANDING = UINT32_C(1) << 4,
    DAK_SYSTEM_PROFILE_SIMULATOR = UINT32_C(1) << 5
} DakSystemProfile;

typedef enum {
    DAK_SYSTEM_EFFECT_PROCESS_CONTROL = UINT64_C(1) << 0,
    DAK_SYSTEM_EFFECT_SERVICE_CONTROL = UINT64_C(1) << 1,
    DAK_SYSTEM_EFFECT_SCHEDULE = UINT64_C(1) << 2,
    DAK_SYSTEM_EFFECT_LOG_WRITE = UINT64_C(1) << 3,
    DAK_SYSTEM_EFFECT_POWER_CONTROL = UINT64_C(1) << 4,
    DAK_SYSTEM_EFFECT_BOOT_CONTROL = UINT64_C(1) << 5,
    DAK_SYSTEM_EFFECT_DEVICE_DISCOVERY = UINT64_C(1) << 6,
    DAK_SYSTEM_EFFECT_DRIVER_CONTROL = UINT64_C(1) << 7,
    DAK_SYSTEM_EFFECT_FIRMWARE_WRITE = UINT64_C(1) << 8,
    DAK_SYSTEM_EFFECT_ACPI_READ = UINT64_C(1) << 9,
    DAK_SYSTEM_EFFECT_NPU_ACCESS = UINT64_C(1) << 10,
    DAK_SYSTEM_EFFECT_DMA = UINT64_C(1) << 11,
    DAK_SYSTEM_EFFECT_AI_COMPUTE = UINT64_C(1) << 12,
    DAK_SYSTEM_EFFECT_MODEL_READ = UINT64_C(1) << 13,
    DAK_SYSTEM_EFFECT_CRYPTO = UINT64_C(1) << 14,
    DAK_SYSTEM_EFFECT_PROCESS_ISOLATION = UINT64_C(1) << 15,
    DAK_SYSTEM_EFFECT_FILESYSTEM_MOUNT = UINT64_C(1) << 16,
    DAK_SYSTEM_EFFECT_NETWORK_NAMESPACE = UINT64_C(1) << 17,
    DAK_SYSTEM_EFFECT_VIRTUALIZATION = UINT64_C(1) << 18,
    DAK_SYSTEM_EFFECT_PACKAGE_INSTALL = UINT64_C(1) << 19,
    DAK_SYSTEM_EFFECT_FILESYSTEM_READ = UINT64_C(1) << 20,
    DAK_SYSTEM_EFFECT_FILESYSTEM_WRITE = UINT64_C(1) << 21,
    DAK_SYSTEM_EFFECT_TOOLCHAIN_EXEC = UINT64_C(1) << 22
} DakSystemEffect;

typedef enum {
    DAK_SYSTEM_ADAPTER_SERVICE_MANAGER = UINT64_C(1) << 0,
    DAK_SYSTEM_ADAPTER_SCHEDULER = UINT64_C(1) << 1,
    DAK_SYSTEM_ADAPTER_JOURNAL = UINT64_C(1) << 2,
    DAK_SYSTEM_ADAPTER_INIT = UINT64_C(1) << 3,
    DAK_SYSTEM_ADAPTER_POWER = UINT64_C(1) << 4,
    DAK_SYSTEM_ADAPTER_BOOT = UINT64_C(1) << 5,
    DAK_SYSTEM_ADAPTER_DEVICE_MANAGER = UINT64_C(1) << 6,
    DAK_SYSTEM_ADAPTER_FIRMWARE = UINT64_C(1) << 7,
    DAK_SYSTEM_ADAPTER_ACPI = UINT64_C(1) << 8,
    DAK_SYSTEM_ADAPTER_NPU = UINT64_C(1) << 9,
    DAK_SYSTEM_ADAPTER_AI_RUNTIME = UINT64_C(1) << 10,
    DAK_SYSTEM_ADAPTER_MODEL_LOADER = UINT64_C(1) << 11,
    DAK_SYSTEM_ADAPTER_HE = UINT64_C(1) << 12,
    DAK_SYSTEM_ADAPTER_CONTAINER = UINT64_C(1) << 13,
    DAK_SYSTEM_ADAPTER_HYPERVISOR = UINT64_C(1) << 14,
    DAK_SYSTEM_ADAPTER_PACKAGE = UINT64_C(1) << 15,
    DAK_SYSTEM_ADAPTER_TOOLCHAIN = UINT64_C(1) << 16
} DakSystemAdapter;

typedef enum {
    DAK_SYSTEM_MATURITY_CONTRACT_ONLY = 0,
    DAK_SYSTEM_MATURITY_VALIDATORS_AVAILABLE = 1
} DakSystemMaturity;

typedef struct {
    const char *id;
    const char *subsystem;
    const char *operation;
    uint64_t required_effects;
    uint64_t required_adapter;
    uint32_t allowed_profiles;
    DakSystemMaturity maturity;
    const char *boundary;
} DakSystemOperation;

typedef struct {
    DakSystemStatus status;
    char message[160];
} DakSystemError;

typedef struct {
    int authorized;
    int dispatchable;
    DakSystemMaturity maturity;
} DakSystemAuthorization;

size_t dak_system_operation_count(void);
const DakSystemOperation *dak_system_operation_at(size_t index);
const DakSystemOperation *dak_system_operation_find(const char *id_or_operation);
DakSystemStatus dak_system_authorize(
    const DakSystemOperation *operation,
    uint32_t runtime_profile,
    uint64_t granted_effects,
    uint64_t available_adapters,
    DakSystemAuthorization *authorization,
    DakSystemError *error
);

DakSystemStatus dak_system_cron_validate(
    const char *expression, DakSystemError *error
);
DakSystemStatus dak_system_dependency_order(
    size_t node_count, const uint8_t *dependencies, size_t dependency_bytes,
    size_t *order, size_t order_capacity, DakSystemError *error
);

typedef struct {
    uint64_t timestamp_ns;
    uint32_t process_id;
    uint8_t priority;
    uint16_t length;
    char message[DAK_SYSTEM_LOG_MESSAGE_MAX];
} DakSystemLogRecord;

/* Single-producer/single-consumer bounded queue. Capacity includes the
 * reserved slot; usable capacity is capacity - 1. */
typedef struct {
    DakSystemLogRecord *records;
    size_t capacity;
    DakSystemAtomicSize head;
    DakSystemAtomicSize tail;
} DakSystemLogRing;

DakSystemStatus dak_system_log_ring_init(
    DakSystemLogRing *ring, DakSystemLogRecord *storage, size_t capacity,
    DakSystemError *error
);
DakSystemStatus dak_system_log_ring_push(
    DakSystemLogRing *ring, const DakSystemLogRecord *record,
    DakSystemError *error
);
DakSystemStatus dak_system_log_ring_pop(
    DakSystemLogRing *ring, DakSystemLogRecord *record,
    DakSystemError *error
);

DakSystemStatus dak_system_acpi_table_validate(
    const uint8_t *table, size_t available_bytes, size_t maximum_table_bytes,
    size_t *table_bytes, DakSystemError *error
);
typedef int (*DakSystemSignatureVerifier)(
    void *context, const uint8_t *image, size_t image_bytes,
    const uint8_t *signature, size_t signature_bytes
);
DakSystemStatus dak_system_firmware_verify(
    const uint8_t *image, size_t image_bytes, size_t maximum_image_bytes,
    const uint8_t *signature, size_t signature_bytes,
    DakSystemSignatureVerifier verifier, void *context,
    DakSystemError *error
);

typedef enum {
    DAK_SYSTEM_TENSOR_F16 = 1,
    DAK_SYSTEM_TENSOR_BF16,
    DAK_SYSTEM_TENSOR_F32,
    DAK_SYSTEM_TENSOR_I8,
    DAK_SYSTEM_TENSOR_I32
} DakSystemTensorType;
typedef struct {
    size_t rows;
    size_t columns;
    size_t storage_bytes;
    DakSystemTensorType element_type;
} DakSystemTensor;
DakSystemStatus dak_system_tensor_matmul_validate(
    const DakSystemTensor *left, const DakSystemTensor *right,
    const DakSystemTensor *output, size_t *output_bytes,
    DakSystemError *error
);

typedef struct {
    uint8_t user_namespace;
    uint8_t mount_namespace;
    uint8_t pid_namespace;
    uint8_t network_namespace;
    uint8_t root_read_only;
    uint8_t no_new_privileges;
    uint8_t seccomp_profile_present;
    uint8_t network_allowed;
    uint64_t memory_limit_bytes;
    uint64_t cpu_quota_us;
    uint32_t process_limit;
} DakSystemContainerPolicy;
DakSystemStatus dak_system_container_policy_validate(
    const DakSystemContainerPolicy *policy, DakSystemError *error
);

typedef struct {
    const char *guest_architecture;
    uint64_t memory_bytes;
    uint32_t page_size_bytes;
    uint32_t virtual_cpu_count;
    uint8_t host_virtualization_available;
    uint8_t device_passthrough;
    uint8_t iommu_available;
} DakSystemVmProfile;
DakSystemStatus dak_system_vm_profile_validate(
    const DakSystemVmProfile *profile, DakSystemError *error
);

typedef int (*DakSystemManifestVerifier)(
    void *context, const uint8_t *canonical_manifest, size_t manifest_bytes,
    const uint8_t *signature, size_t signature_bytes
);
typedef struct {
    const char *name;
    const char *version;
    const char *image_digest_hex;
    const uint8_t *canonical_manifest;
    size_t manifest_bytes;
    const uint8_t *signature;
    size_t signature_bytes;
    uint8_t rollback_protection;
    uint8_t isolated_install_root;
} DakSystemPackageManifest;
DakSystemStatus dak_system_package_manifest_validate(
    const DakSystemPackageManifest *manifest,
    DakSystemManifestVerifier verifier, void *context,
    DakSystemError *error
);

DakSystemStatus dak_system_target_validate(
    const char *target_triple, const char *toolchain_id, const char *sysroot_id,
    DakSystemError *error
);
const char *dak_system_status_name(DakSystemStatus status);

#ifdef __cplusplus
}
#endif

#endif
