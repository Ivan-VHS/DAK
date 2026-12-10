#ifndef DAK_KERNEL_DRIVER_PACKAGE_H
#define DAK_KERNEL_DRIVER_PACKAGE_H

#include <stddef.h>
#include <stdint.h>

#include "device.h"
#include "platform_arch.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DRIVER_PACKAGE_ABI_VERSION 1u
#define DAK_DRIVER_PACKAGE_MATCH_MAX 8u
#define DAK_DRIVER_PACKAGE_SIGNATURE_MAX 64u

typedef enum dak_driver_signature_algorithm {
    DAK_DRIVER_SIGNATURE_NONE = 0,
    DAK_DRIVER_SIGNATURE_ED25519 = 1
} dak_driver_signature_algorithm;

typedef enum dak_driver_package_status {
    DAK_DRIVER_PACKAGE_OK = 0,
    DAK_DRIVER_PACKAGE_INVALID_ARGUMENT = -1,
    DAK_DRIVER_PACKAGE_INCOMPATIBLE = -2,
    DAK_DRIVER_PACKAGE_UNTRUSTED = -3,
    DAK_DRIVER_PACKAGE_BUSY = -4,
    DAK_DRIVER_PACKAGE_STAGE_FAILED = -5,
    DAK_DRIVER_PACKAGE_ACTIVATE_FAILED = -6,
    DAK_DRIVER_PACKAGE_SELF_TEST_FAILED = -7,
    DAK_DRIVER_PACKAGE_COMMIT_FAILED = -8,
    DAK_DRIVER_PACKAGE_ROLLBACK_FAILED = -9
} dak_driver_package_status;

typedef struct dak_driver_package_manifest {
    uint32_t struct_size;
    uint32_t manifest_abi;
    uint32_t driver_abi_version;
    uint32_t kernel_abi_min;
    uint32_t kernel_abi_max;
    uint32_t version_major;
    uint32_t version_minor;
    uint32_t version_patch;
    uint32_t signature_algorithm;
    uint32_t signature_length;
    uint32_t match_count;
    dak_architecture architecture;
    char name[DAK_DRIVER_NAME_MAX];
    uint8_t payload_sha256[32];
    uint8_t signature[DAK_DRIVER_PACKAGE_SIGNATURE_MAX];
    dak_driver_match matches[DAK_DRIVER_PACKAGE_MATCH_MAX];
} dak_driver_package_manifest;

typedef struct dak_driver_package_target {
    dak_architecture architecture;
    uint32_t kernel_abi_version;
    dak_device_id device_id;
} dak_driver_package_target;

typedef int (*dak_driver_package_verify_fn)(
    void *context,
    const dak_driver_package_manifest *manifest,
    const void *payload,
    size_t payload_length
);
typedef int (*dak_driver_package_stage_fn)(
    void *context,
    const dak_driver_package_manifest *manifest,
    const void *payload,
    size_t payload_length
);
typedef int (*dak_driver_package_activate_fn)(
    void *context, const char *driver_name);
typedef int (*dak_driver_package_self_test_fn)(
    void *context, const char *driver_name, const dak_device_id *device_id);
typedef int (*dak_driver_package_commit_fn)(
    void *context, const char *driver_name);
typedef int (*dak_driver_package_rollback_fn)(
    void *context, const char *driver_name);

typedef struct dak_driver_package_ops {
    void *context;
    dak_driver_package_verify_fn verify_signature_and_digest;
    dak_driver_package_stage_fn stage;
    dak_driver_package_activate_fn activate;
    dak_driver_package_self_test_fn self_test;
    dak_driver_package_commit_fn commit;
    dak_driver_package_rollback_fn rollback;
} dak_driver_package_ops;

typedef enum dak_driver_package_transaction_state {
    DAK_DRIVER_PACKAGE_IDLE = 0,
    DAK_DRIVER_PACKAGE_VALIDATING = 1,
    DAK_DRIVER_PACKAGE_STAGED = 2,
    DAK_DRIVER_PACKAGE_ACTIVATED = 3,
    DAK_DRIVER_PACKAGE_TESTED = 4,
    DAK_DRIVER_PACKAGE_COMMITTED = 5,
    DAK_DRIVER_PACKAGE_ROLLED_BACK = 6,
    DAK_DRIVER_PACKAGE_DEGRADED = 7
} dak_driver_package_transaction_state;

typedef struct dak_driver_package_manager {
    dak_driver_package_ops ops;
    uint64_t generation;
    dak_driver_package_transaction_state state;
    dak_driver_package_status last_status;
    uint8_t in_transaction;
} dak_driver_package_manager;

void dak_driver_package_manager_init(
    dak_driver_package_manager *manager,
    const dak_driver_package_ops *ops
);

/* Compatibility check is independent of signature validity. */
int dak_driver_package_compatible(
    const dak_driver_package_manifest *manifest,
    const dak_driver_package_target *target
);

/*
 * Runs verify -> stage -> activate -> self-test -> commit. Any failure after
 * verification invokes rollback. The crypto and storage backends are injected;
 * this policy core never downloads, executes or trusts unsigned package bytes.
 */
dak_driver_package_status dak_driver_package_install(
    dak_driver_package_manager *manager,
    const dak_driver_package_manifest *manifest,
    const void *payload,
    size_t payload_length,
    const dak_driver_package_target *target
);

#ifdef __cplusplus
}
#endif

#endif
