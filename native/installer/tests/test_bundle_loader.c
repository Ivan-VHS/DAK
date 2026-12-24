#include "dak/installer/bundle_loader.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_bundle_artifact artifact(dak_bundle_product product,
                                    dak_bundle_artifact_kind kind,
                                    dak_bundle_platform platform,
                                    const char *arch) {
    dak_bundle_artifact value = {0};
    value.api_version = DAK_BUNDLE_LOADER_API_VERSION;
    value.product = product;
    value.kind = kind;
    value.platform = platform;
    (void)snprintf(value.artifact_id, sizeof(value.artifact_id), "test-bundle");
    (void)snprintf(value.version, sizeof(value.version), "1.0.0");
    (void)snprintf(value.architecture, sizeof(value.architecture), "%s", arch);
    (void)snprintf(value.sha256, sizeof(value.sha256),
                   "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");
    value.size_bytes = 4096u;
    return value;
}

static dak_bundle_target target(dak_bundle_platform platform, const char *arch) {
    dak_bundle_target value = {0};
    value.platform = platform;
    (void)snprintf(value.architecture, sizeof(value.architecture), "%s", arch);
    (void)snprintf(value.profile_id, sizeof(value.profile_id), "test-profile");
    return value;
}

int main(void) {
    dak_bundle_artifact iso = artifact(DAK_BUNDLE_PRODUCT_DAK,
        DAK_BUNDLE_KIND_ISO, DAK_BUNDLE_PLATFORM_PC, "x86_64");
    dak_bundle_artifact apk = artifact(DAK_BUNDLE_PRODUCT_ANTHEM,
        DAK_BUNDLE_KIND_APK, DAK_BUNDLE_PLATFORM_ANDROID, "android-multiabi");
    dak_bundle_artifact aab = artifact(DAK_BUNDLE_PRODUCT_ANTHEM,
        DAK_BUNDLE_KIND_AAB, DAK_BUNDLE_PLATFORM_ANDROID, "android-multiabi");
    dak_bundle_artifact pwa = artifact(DAK_BUNDLE_PRODUCT_ANTHEM,
        DAK_BUNDLE_KIND_PWA, DAK_BUNDLE_PLATFORM_WEB, "browser");
    dak_bundle_target pc = target(DAK_BUNDLE_PLATFORM_PC, "x86_64");
    dak_bundle_target android = target(DAK_BUNDLE_PLATFORM_ANDROID, "arm64-v8a");
    dak_bundle_target browser = target(DAK_BUNDLE_PLATFORM_IOS, "browser");
    dak_bundle_target unsupported = target(DAK_BUNDLE_PLATFORM_ANDROID, "armeabi-v7a");
    dak_bundle_verification verified = {true, true, true};
    dak_installer_image image = {0};

    assert(dak_bundle_check_compatibility(&iso, &pc) == DAK_BUNDLE_DOWNLOAD_ONLY);
    assert(dak_bundle_check_compatibility(&apk, &android) == DAK_BUNDLE_DOWNLOAD_ONLY);
    assert(dak_bundle_check_compatibility(&aab, &android) == DAK_BUNDLE_STORE_ONLY);
    assert(dak_bundle_check_compatibility(&pwa, &browser) == DAK_BUNDLE_PWA_ONLY);
    assert(dak_bundle_check_compatibility(&apk, &unsupported) == DAK_BUNDLE_TARGET_MISMATCH);

    assert(dak_bundle_bind_installer_image(&iso, &pc, &verified, &image) ==
           DAK_BUNDLE_PROFILE_UNQUALIFIED);
    pc.profile_qualified = true;
    assert(dak_bundle_bind_installer_image(&iso, &pc, &verified, &image) ==
           DAK_BUNDLE_BACKEND_UNAVAILABLE);
    pc.installer_backend_ready = true;
    verified.release_provenance_verified = false;
    assert(dak_bundle_bind_installer_image(&iso, &pc, &verified, &image) ==
           DAK_BUNDLE_UNTRUSTED);
    verified.release_provenance_verified = true;
    assert(dak_bundle_bind_installer_image(&iso, &pc, &verified, &image) ==
           DAK_BUNDLE_OK);
    assert(image.signature_verified && image.image_bytes == iso.size_bytes);
    iso.sha256[0] = 'Z';
    assert(dak_bundle_check_compatibility(&iso, &pc) == DAK_BUNDLE_INVALID_ARTIFACT);

    puts("DAK bundle-loader C11 contracts passed.");
    return 0;
}
