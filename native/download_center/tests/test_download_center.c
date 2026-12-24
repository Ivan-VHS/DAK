#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/download_center.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    dak_download_request r = {DAK_DOWNLOAD_ARTIFACT_DAK_ISO,
        DAK_DOWNLOAD_DEVICE_DESKTOP, DAK_DOWNLOAD_ARCH_X86_64,
        true, true, false, false};
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_ALLOW);
    r.architecture = DAK_DOWNLOAD_ARCH_ARM64;
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_DENY_ARCHITECTURE_MISMATCH);
    r.architecture = DAK_DOWNLOAD_ARCH_X86_64;
    r.device = DAK_DOWNLOAD_DEVICE_ANDROID;
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_DENY_DEVICE_MISMATCH);

    r.artifact = DAK_DOWNLOAD_ARTIFACT_ANTHEM_APK;
    r.architecture = DAK_DOWNLOAD_ARCH_ARM64;
    r.signature_verified = false;
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_DENY_NO_SIGNATURE);
    r.signature_verified = true;
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_ALLOW);
    r.architecture = DAK_DOWNLOAD_ARCH_OTHER;
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_DENY_ARCHITECTURE_MISMATCH);

    r.artifact = DAK_DOWNLOAD_ARTIFACT_ANTHEM_PWA;
    r.device = DAK_DOWNLOAD_DEVICE_IOS;
    r.architecture = DAK_DOWNLOAD_ARCH_UNKNOWN;
    r.browser_available = true;
    r.checksum_verified = false;
    r.signature_verified = false;
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_ALLOW);
    r.browser_available = false;
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_DENY_BROWSER_UNAVAILABLE);
    r.browser_available = true;
    r.published = false;
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_DENY_NOT_PUBLISHED);

    assert(dak_download_evaluate(NULL) == DAK_DOWNLOAD_DENY_INVALID_REQUEST);
    r.artifact = (dak_download_artifact)99;
    assert(dak_download_evaluate(&r) == DAK_DOWNLOAD_DENY_INVALID_REQUEST);
    puts("DAK download center C11 contracts passed");
    return 0;
}
