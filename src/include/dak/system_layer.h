#ifndef DAK_SYSTEM_LAYER_H
#define DAK_SYSTEM_LAYER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SYSTEM_LAYER_SCHEMA "dak.sovereign-system-layer.v1"
#define DAK_SYSTEM_LAYER_VERSION 1u
#define DAK_SYSTEM_LAYER_COUNT 23u
#define DAK_SYSTEM_LAYER_ALL_MASK ((UINT32_C(1) << DAK_SYSTEM_LAYER_COUNT) - UINT32_C(1))
#define DAK_SYSTEM_LAYER_BIT(id) (UINT32_C(1) << ((uint32_t)(id) - UINT32_C(1)))

typedef enum dak_system_layer_id {
    DAK_LAYER_FIRMWARE = 1,
    DAK_LAYER_BOOTSTRAP = 2,
    DAK_LAYER_SCHEDULER_SMP = 3,
    DAK_LAYER_MEMORY = 4,
    DAK_LAYER_HAL_BUS = 5,
    DAK_LAYER_BASE_DRIVERS = 6,
    DAK_LAYER_VFS = 7,
    DAK_LAYER_SERVICE_SUPERVISOR = 8,
    DAK_LAYER_SECURITY = 9,
    DAK_LAYER_DABI64_SYSCALL = 10,
    DAK_LAYER_NETWORK = 11,
    DAK_LAYER_GRAPHICS = 12,
    DAK_LAYER_PACKAGE_MANAGER = 13,
    DAK_LAYER_LIVE_RESCUE = 14,
    DAK_LAYER_PARTITIONER = 15,
    DAK_LAYER_DEPLOYER = 16,
    DAK_LAYER_HARDWARE_DETECTOR = 17,
    DAK_LAYER_OOBE = 18,
    DAK_LAYER_QA_MATRIX = 19,
    DAK_LAYER_STRESS_RECOVERY = 20,
    DAK_LAYER_SECURE_BOOT = 21,
    DAK_LAYER_BUILD_PIPELINE = 22,
    DAK_LAYER_GAME_SESSION_BROKER = 23
} dak_system_layer_id;

typedef enum dak_system_pillar {
    DAK_PILLAR_BOOT_FIRMWARE = 1,
    DAK_PILLAR_KERNEL_EXECUTION = 2,
    DAK_PILLAR_DEVICE_FABRIC = 3,
    DAK_PILLAR_SERVICE_STORAGE = 4,
    DAK_PILLAR_NETWORK_EXPERIENCE = 5,
    DAK_PILLAR_RECOVERY_DELIVERY = 6
} dak_system_pillar;

typedef enum dak_system_maturity {
    DAK_MATURITY_SPECIFIED = 0,
    DAK_MATURITY_POLICY_IMPLEMENTED = 1,
    DAK_MATURITY_HOST_TESTED = 2,
    DAK_MATURITY_BUILD_INTEGRATED = 3,
    DAK_MATURITY_BOOT_TESTED = 4,
    DAK_MATURITY_HARDWARE_QUALIFIED = 5,
    DAK_MATURITY_RELEASE_VERIFIED = 6
} dak_system_maturity;

#define DAK_CAP_FIRMWARE_READ       (UINT64_C(1) << 0)
#define DAK_CAP_BOOT_MEASURE        (UINT64_C(1) << 1)
#define DAK_CAP_CPU_INIT            (UINT64_C(1) << 2)
#define DAK_CAP_MEMORY_MAP          (UINT64_C(1) << 3)
#define DAK_CAP_MEMORY_ALLOC        (UINT64_C(1) << 4)
#define DAK_CAP_SCHEDULER           (UINT64_C(1) << 5)
#define DAK_CAP_DEVICE_ENUM         (UINT64_C(1) << 6)
#define DAK_CAP_DRIVER_BIND         (UINT64_C(1) << 7)
#define DAK_CAP_BLOCK_IO            (UINT64_C(1) << 8)
#define DAK_CAP_FILESYSTEM_MOUNT    (UINT64_C(1) << 9)
#define DAK_CAP_SERVICE_CONTROL     (UINT64_C(1) << 10)
#define DAK_CAP_PROCESS_ISOLATE     (UINT64_C(1) << 11)
#define DAK_CAP_SYSCALL_DISPATCH    (UINT64_C(1) << 12)
#define DAK_CAP_NETWORK_ACCESS      (UINT64_C(1) << 13)
#define DAK_CAP_DISPLAY_PRESENT     (UINT64_C(1) << 14)
#define DAK_CAP_PACKAGE_INSTALL     (UINT64_C(1) << 15)
#define DAK_CAP_RECOVERY_WRITE      (UINT64_C(1) << 16)
#define DAK_CAP_STORAGE_PARTITION   (UINT64_C(1) << 17)
#define DAK_CAP_SYSTEM_DEPLOY       (UINT64_C(1) << 18)
#define DAK_CAP_HARDWARE_INSPECT    (UINT64_C(1) << 19)
#define DAK_CAP_USER_CONFIGURATION  (UINT64_C(1) << 20)
#define DAK_CAP_QA_EXECUTE          (UINT64_C(1) << 21)
#define DAK_CAP_FAULT_INJECT        (UINT64_C(1) << 22)
#define DAK_CAP_SECURE_VERIFY       (UINT64_C(1) << 23)
#define DAK_CAP_BUILD_RELEASE       (UINT64_C(1) << 24)
#define DAK_CAP_GAME_SESSION        (UINT64_C(1) << 25)

#define DAK_EVIDENCE_SOURCE_PRESENT       (UINT32_C(1) << 0)
#define DAK_EVIDENCE_POLICY_TESTS_PASS    (UINT32_C(1) << 1)
#define DAK_EVIDENCE_HOST_TESTS_PASS      (UINT32_C(1) << 2)
#define DAK_EVIDENCE_BUILD_TARGET_LINKED  (UINT32_C(1) << 3)
#define DAK_EVIDENCE_QEMU_BOOT_PASS       (UINT32_C(1) << 4)
#define DAK_EVIDENCE_HARDWARE_REPORT      (UINT32_C(1) << 5)
#define DAK_EVIDENCE_REPRODUCIBLE_BUILD  (UINT32_C(1) << 6)
#define DAK_EVIDENCE_RECOVERY_TESTS_PASS  (UINT32_C(1) << 7)
#define DAK_EVIDENCE_SIGNATURE_VERIFIED   (UINT32_C(1) << 8)

typedef struct dak_system_layer_descriptor {
    uint16_t id;
    uint8_t pillar;
    uint8_t maturity;
    uint32_t dependencies;
    uint64_t required_capabilities;
    const char *key;
    const char *name;
    const char *owner;
    const char *scope;
    const char *limitation;
} dak_system_layer_descriptor;

typedef enum dak_system_layer_result {
    DAK_SYSTEM_LAYER_OK = 0,
    DAK_SYSTEM_LAYER_INVALID_ARGUMENT = -1,
    DAK_SYSTEM_LAYER_NOT_FOUND = -2,
    DAK_SYSTEM_LAYER_INVALID_CATALOG = -3,
    DAK_SYSTEM_LAYER_DEPENDENCY_NOT_READY = -4,
    DAK_SYSTEM_LAYER_CAPABILITY_DENIED = -5,
    DAK_SYSTEM_LAYER_MATURITY_TOO_LOW = -6,
    DAK_SYSTEM_LAYER_INVALID_PROMOTION = -7,
    DAK_SYSTEM_LAYER_EVIDENCE_MISSING = -8
} dak_system_layer_result;

typedef struct dak_system_layer_authorization {
    uint32_t missing_dependencies;
    uint64_t missing_capabilities;
    uint8_t observed_maturity;
    uint8_t required_maturity;
    uint8_t authorized;
    uint8_t reserved;
} dak_system_layer_authorization;

/* Immutable, allocation-free catalogue. The returned descriptors are read-only. */
const dak_system_layer_descriptor *dak_system_layer_catalog(size_t *out_count);
const dak_system_layer_descriptor *dak_system_layer_find(uint16_t id);
const char *dak_system_maturity_name(uint8_t maturity);
const char *dak_system_layer_result_name(dak_system_layer_result result);

/* Validates unique IDs, valid dependency masks and an acyclic dependency graph. */
dak_system_layer_result dak_system_layer_validate_catalog(void);

/* runtime_maturity is indexed by (layer_id - 1), with exactly 23 entries. */
dak_system_layer_result dak_system_layer_dependencies_ready(
    uint16_t id,
    const uint8_t *runtime_maturity,
    size_t maturity_count,
    uint8_t dependency_minimum_maturity,
    uint32_t *out_missing_dependencies
);

/*
 * Checks feature admission without performing the privileged operation.
 * Capabilities are supplied by the trusted kernel/service authority, never by
 * a caller-provided manifest. Missing dependencies and rights are returned.
 */
dak_system_layer_result dak_system_layer_authorize(
    uint16_t id,
    uint8_t observed_maturity,
    uint8_t required_maturity,
    uint8_t dependency_minimum_maturity,
    const uint8_t *runtime_maturity,
    size_t maturity_count,
    uint64_t granted_capabilities,
    dak_system_layer_authorization *out_report
);

/* Promotion is stepwise and evidence-gated; maturity can never be self-asserted. */
dak_system_layer_result dak_system_layer_check_promotion(
    uint16_t id,
    uint8_t current_maturity,
    uint8_t target_maturity,
    uint32_t evidence_flags
);

#ifdef __cplusplus
}
#endif

#endif
