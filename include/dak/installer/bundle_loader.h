#ifndef DAK_INSTALLER_BUNDLE_LOADER_H
#define DAK_INSTALLER_BUNDLE_LOADER_H

#include "dak/installer/installer.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_BUNDLE_LOADER_API_VERSION 1u
#define DAK_BUNDLE_ID_BYTES 64u
#define DAK_BUNDLE_VERSION_BYTES 32u
#define DAK_BUNDLE_ARCH_BYTES 32u
#define DAK_BUNDLE_PROFILE_BYTES 64u
#define DAK_BUNDLE_MAX_ARTIFACT_BYTES (UINT64_C(16) * 1024u * 1024u * 1024u)

typedef enum dak_bundle_product {
    DAK_BUNDLE_PRODUCT_DAK = 1,
    DAK_BUNDLE_PRODUCT_ANTHEM = 2
} dak_bundle_product;

typedef enum dak_bundle_platform {
    DAK_BUNDLE_PLATFORM_PC = 1,
    DAK_BUNDLE_PLATFORM_ANDROID = 2,
    DAK_BUNDLE_PLATFORM_WEB = 3,
    DAK_BUNDLE_PLATFORM_IOS = 4
} dak_bundle_platform;

typedef enum dak_bundle_artifact_kind {
    DAK_BUNDLE_KIND_ISO = 1,
    DAK_BUNDLE_KIND_APK = 2,
    DAK_BUNDLE_KIND_AAB = 3,
    DAK_BUNDLE_KIND_PWA = 4
} dak_bundle_artifact_kind;

typedef enum dak_bundle_status {
    DAK_BUNDLE_OK = 0,
    DAK_BUNDLE_DOWNLOAD_ONLY = 1,
    DAK_BUNDLE_STORE_ONLY = 2,
    DAK_BUNDLE_PWA_ONLY = 3,
    DAK_BUNDLE_INVALID_ARGUMENT = -1,
    DAK_BUNDLE_INVALID_ARTIFACT = -2,
    DAK_BUNDLE_TARGET_MISMATCH = -3,
    DAK_BUNDLE_UNTRUSTED = -4,
    DAK_BUNDLE_PROFILE_UNQUALIFIED = -5,
    DAK_BUNDLE_BACKEND_UNAVAILABLE = -6
} dak_bundle_status;

typedef struct dak_bundle_artifact {
    uint32_t api_version;
    dak_bundle_product product;
    dak_bundle_platform platform;
    dak_bundle_artifact_kind kind;
    char artifact_id[DAK_BUNDLE_ID_BYTES];
    char version[DAK_BUNDLE_VERSION_BYTES];
    char architecture[DAK_BUNDLE_ARCH_BYTES];
    char sha256[DAK_INSTALLER_DIGEST_BYTES];
    uint64_t size_bytes;
} dak_bundle_artifact;

typedef struct dak_bundle_target {
    dak_bundle_platform platform;
    char architecture[DAK_BUNDLE_ARCH_BYTES];
    char profile_id[DAK_BUNDLE_PROFILE_BYTES];
    bool profile_qualified;
    bool installer_backend_ready;
} dak_bundle_target;

typedef struct dak_bundle_verification {
    bool manifest_digest_verified;
    bool release_provenance_verified;
    bool artifact_digest_verified;
} dak_bundle_verification;

/* Compatibility describes delivery only; it never performs installation. */
dak_bundle_status dak_bundle_check_compatibility(
    const dak_bundle_artifact *artifact,
    const dak_bundle_target *target
);

/*
 * Creates the existing installer-core image descriptor only for an explicitly
 * qualified PC profile with a ready backend and independent verification.
 * dak_installer_execute() must still re-verify the source before any write.
 */
dak_bundle_status dak_bundle_bind_installer_image(
    const dak_bundle_artifact *artifact,
    const dak_bundle_target *target,
    const dak_bundle_verification *verification,
    dak_installer_image *image
);

const char *dak_bundle_status_name(dak_bundle_status status);

#ifdef __cplusplus
}
#endif

#endif
