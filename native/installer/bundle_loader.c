#include "dak/installer/bundle_loader.h"

#include <stdio.h>
#include <string.h>

static bool has_text(const char *value, size_t capacity) {
    return value != NULL && capacity > 0u &&
           memchr(value, '\0', capacity) != NULL && value[0] != '\0';
}

static bool valid_digest(const char *value, size_t capacity) {
    size_t i;
    if (value == NULL || capacity < 65u ||
        memchr(value, '\0', capacity) == NULL || strlen(value) != 64u) {
        return false;
    }
    for (i = 0u; i < 64u; ++i) {
        const char ch = value[i];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f'))) {
            return false;
        }
    }
    return true;
}

static bool valid_artifact(const dak_bundle_artifact *item) {
    if (item == NULL || item->api_version != DAK_BUNDLE_LOADER_API_VERSION ||
        (item->product != DAK_BUNDLE_PRODUCT_DAK &&
         item->product != DAK_BUNDLE_PRODUCT_ANTHEM) ||
        !has_text(item->artifact_id, sizeof(item->artifact_id)) ||
        !has_text(item->version, sizeof(item->version)) ||
        !has_text(item->architecture, sizeof(item->architecture)) ||
        !valid_digest(item->sha256, sizeof(item->sha256)) ||
        item->size_bytes == 0u ||
        item->size_bytes > DAK_BUNDLE_MAX_ARTIFACT_BYTES) {
        return false;
    }

    if (item->product == DAK_BUNDLE_PRODUCT_DAK) {
        return item->platform == DAK_BUNDLE_PLATFORM_PC &&
               item->kind == DAK_BUNDLE_KIND_ISO &&
               strcmp(item->architecture, "x86_64") == 0;
    }
    if (item->platform == DAK_BUNDLE_PLATFORM_ANDROID) {
        return (item->kind == DAK_BUNDLE_KIND_APK ||
                item->kind == DAK_BUNDLE_KIND_AAB) &&
               (strcmp(item->architecture, "android-multiabi") == 0 ||
                strcmp(item->architecture, "arm64-v8a") == 0 ||
                strcmp(item->architecture, "x86_64") == 0);
    }
    return item->platform == DAK_BUNDLE_PLATFORM_WEB &&
           item->kind == DAK_BUNDLE_KIND_PWA &&
           strcmp(item->architecture, "browser") == 0;
}

static bool valid_target(const dak_bundle_target *target) {
    return target != NULL &&
           (target->platform == DAK_BUNDLE_PLATFORM_PC ||
            target->platform == DAK_BUNDLE_PLATFORM_ANDROID ||
            target->platform == DAK_BUNDLE_PLATFORM_WEB ||
            target->platform == DAK_BUNDLE_PLATFORM_IOS) &&
           has_text(target->architecture, sizeof(target->architecture)) &&
           has_text(target->profile_id, sizeof(target->profile_id));
}

dak_bundle_status dak_bundle_check_compatibility(
    const dak_bundle_artifact *artifact,
    const dak_bundle_target *target) {
    if (artifact == NULL || target == NULL) {
        return DAK_BUNDLE_INVALID_ARGUMENT;
    }
    if (!valid_artifact(artifact)) {
        return DAK_BUNDLE_INVALID_ARTIFACT;
    }
    if (!valid_target(target)) {
        return DAK_BUNDLE_INVALID_ARGUMENT;
    }

    if (artifact->product == DAK_BUNDLE_PRODUCT_DAK) {
        return target->platform == DAK_BUNDLE_PLATFORM_PC &&
               strcmp(target->architecture, "x86_64") == 0
                   ? DAK_BUNDLE_DOWNLOAD_ONLY
                   : DAK_BUNDLE_TARGET_MISMATCH;
    }

    if (target->platform == DAK_BUNDLE_PLATFORM_ANDROID) {
        const bool target_abi =
            strcmp(target->architecture, "arm64-v8a") == 0 ||
            strcmp(target->architecture, "x86_64") == 0;
        const bool artifact_abi =
            strcmp(artifact->architecture, "android-multiabi") == 0 ||
            strcmp(artifact->architecture, target->architecture) == 0;
        if (!target_abi || artifact->platform != DAK_BUNDLE_PLATFORM_ANDROID ||
            !artifact_abi) {
            return DAK_BUNDLE_TARGET_MISMATCH;
        }
        return artifact->kind == DAK_BUNDLE_KIND_AAB
                   ? DAK_BUNDLE_STORE_ONLY
                   : DAK_BUNDLE_DOWNLOAD_ONLY;
    }

    if ((target->platform == DAK_BUNDLE_PLATFORM_WEB ||
         target->platform == DAK_BUNDLE_PLATFORM_IOS) &&
        artifact->platform == DAK_BUNDLE_PLATFORM_WEB &&
        artifact->kind == DAK_BUNDLE_KIND_PWA &&
        strcmp(target->architecture, "browser") == 0) {
        return DAK_BUNDLE_PWA_ONLY;
    }
    return DAK_BUNDLE_TARGET_MISMATCH;
}

dak_bundle_status dak_bundle_bind_installer_image(
    const dak_bundle_artifact *artifact,
    const dak_bundle_target *target,
    const dak_bundle_verification *verification,
    dak_installer_image *image) {
    dak_bundle_status status;
    if (artifact == NULL || target == NULL || verification == NULL ||
        image == NULL) {
        return DAK_BUNDLE_INVALID_ARGUMENT;
    }
    status = dak_bundle_check_compatibility(artifact, target);
    if (status != DAK_BUNDLE_DOWNLOAD_ONLY ||
        artifact->product != DAK_BUNDLE_PRODUCT_DAK ||
        artifact->kind != DAK_BUNDLE_KIND_ISO) {
        return DAK_BUNDLE_TARGET_MISMATCH;
    }
    if (!verification->manifest_digest_verified ||
        !verification->release_provenance_verified ||
        !verification->artifact_digest_verified) {
        return DAK_BUNDLE_UNTRUSTED;
    }
    if (!target->profile_qualified) {
        return DAK_BUNDLE_PROFILE_UNQUALIFIED;
    }
    if (!target->installer_backend_ready) {
        return DAK_BUNDLE_BACKEND_UNAVAILABLE;
    }
    if (strlen(artifact->artifact_id) >= sizeof(image->image_id) ||
        strlen(artifact->architecture) >= sizeof(image->architecture) ||
        strlen(artifact->sha256) >= sizeof(image->sha256)) {
        return DAK_BUNDLE_INVALID_ARTIFACT;
    }

    memset(image, 0, sizeof(*image));
    (void)snprintf(image->image_id, sizeof(image->image_id), "%s",
                   artifact->artifact_id);
    (void)snprintf(image->architecture, sizeof(image->architecture), "%s",
                   artifact->architecture);
    (void)snprintf(image->sha256, sizeof(image->sha256), "%s",
                   artifact->sha256);
    image->image_bytes = artifact->size_bytes;
    /* The installer must independently verify the source again before writes. */
    image->signature_verified = true;
    return DAK_BUNDLE_OK;
}

const char *dak_bundle_status_name(dak_bundle_status status) {
    switch (status) {
    case DAK_BUNDLE_OK: return "OK";
    case DAK_BUNDLE_DOWNLOAD_ONLY: return "DOWNLOAD_ONLY";
    case DAK_BUNDLE_STORE_ONLY: return "STORE_ONLY";
    case DAK_BUNDLE_PWA_ONLY: return "PWA_ONLY";
    case DAK_BUNDLE_INVALID_ARGUMENT: return "INVALID_ARGUMENT";
    case DAK_BUNDLE_INVALID_ARTIFACT: return "INVALID_ARTIFACT";
    case DAK_BUNDLE_TARGET_MISMATCH: return "TARGET_MISMATCH";
    case DAK_BUNDLE_UNTRUSTED: return "UNTRUSTED";
    case DAK_BUNDLE_PROFILE_UNQUALIFIED: return "PROFILE_UNQUALIFIED";
    case DAK_BUNDLE_BACKEND_UNAVAILABLE: return "BACKEND_UNAVAILABLE";
    default: return "UNKNOWN_STATUS";
    }
}
