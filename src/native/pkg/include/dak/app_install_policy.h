#ifndef DAK_APP_INSTALL_POLICY_H
#define DAK_APP_INSTALL_POLICY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_APP_INSTALL_ABI_VERSION 1u
#define DAK_APP_INSTALL_ID_CAPACITY 64u
#define DAK_APP_INSTALL_VERSION_CAPACITY 64u
#define DAK_APP_INSTALL_TARGET_CAPACITY 48u
#define DAK_APP_INSTALL_REPOSITORY_CAPACITY 128u
#define DAK_APP_INSTALL_DIGEST_CAPACITY 65u

typedef enum dak_app_install_status {
    DAK_APP_INSTALL_OK = 0,
    DAK_APP_INSTALL_INVALID_ARGUMENT = 1,
    DAK_APP_INSTALL_INVALID_MANIFEST = 2,
    DAK_APP_INSTALL_UNTRUSTED_REPOSITORY = 3,
    DAK_APP_INSTALL_WRONG_TARGET = 4,
    DAK_APP_INSTALL_SEQUENCE_ROLLBACK = 5,
    DAK_APP_INSTALL_SECURITY_EPOCH = 6,
    DAK_APP_INSTALL_RESOURCE_LIMIT = 7
} dak_app_install_status;

typedef struct dak_app_install_manifest_v1 {
    uint32_t abi_version;
    uint32_t struct_size;
    char package_id[DAK_APP_INSTALL_ID_CAPACITY];
    char version[DAK_APP_INSTALL_VERSION_CAPACITY];
    char target[DAK_APP_INSTALL_TARGET_CAPACITY];
    char repository[DAK_APP_INSTALL_REPOSITORY_CAPACITY];
    char sha256[DAK_APP_INSTALL_DIGEST_CAPACITY];
    uint64_t release_sequence;
    uint64_t payload_size;
    uint32_t security_epoch;
    uint32_t format_version;
} dak_app_install_manifest_v1;

typedef struct dak_app_install_policy_v1 {
    uint32_t abi_version;
    uint32_t struct_size;
    char expected_target[DAK_APP_INSTALL_TARGET_CAPACITY];
    uint64_t installed_sequence;
    uint64_t maximum_payload_size;
    uint32_t minimum_security_epoch;
    uint32_t reserved;
} dak_app_install_policy_v1;

/* Native admission check used by the DAK host broker before any file write.
 * It does not verify signatures or grant approval; the host trust/consent
 * adapters must do both before the broker may stage or publish a package. */
dak_app_install_status dak_app_install_validate_v1(
    const dak_app_install_manifest_v1 *manifest,
    const dak_app_install_policy_v1 *policy);

const char *dak_app_install_status_name_v1(dak_app_install_status status);

#ifdef __cplusplus
}
#endif

#endif