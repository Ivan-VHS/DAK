#ifndef DAK_DOWNLOAD_CENTER_H
#define DAK_DOWNLOAD_CENTER_H
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum dak_download_device { DAK_DOWNLOAD_DEVICE_UNKNOWN=0, DAK_DOWNLOAD_DEVICE_DESKTOP, DAK_DOWNLOAD_DEVICE_ANDROID, DAK_DOWNLOAD_DEVICE_IOS, DAK_DOWNLOAD_DEVICE_OTHER } dak_download_device;
typedef enum dak_download_arch { DAK_DOWNLOAD_ARCH_UNKNOWN=0, DAK_DOWNLOAD_ARCH_X86_64, DAK_DOWNLOAD_ARCH_ARM64, DAK_DOWNLOAD_ARCH_OTHER } dak_download_arch;
typedef enum dak_download_artifact { DAK_DOWNLOAD_ARTIFACT_DAK_ISO=1, DAK_DOWNLOAD_ARTIFACT_ANTHEM_APK, DAK_DOWNLOAD_ARTIFACT_ANTHEM_PWA } dak_download_artifact;
typedef enum dak_download_decision { DAK_DOWNLOAD_ALLOW=0, DAK_DOWNLOAD_DENY_INVALID_REQUEST, DAK_DOWNLOAD_DENY_NOT_PUBLISHED, DAK_DOWNLOAD_DENY_NO_CHECKSUM, DAK_DOWNLOAD_DENY_NO_SIGNATURE, DAK_DOWNLOAD_DENY_DEVICE_MISMATCH, DAK_DOWNLOAD_DENY_ARCHITECTURE_MISMATCH, DAK_DOWNLOAD_DENY_BROWSER_UNAVAILABLE } dak_download_decision;
typedef struct dak_download_request {
    dak_download_artifact artifact;
    dak_download_device device;
    dak_download_arch architecture;
    bool published;
    bool checksum_verified;
    bool signature_verified;
    bool browser_available;
} dak_download_request;
/* Download admission only; grants no disk, firmware, bootloader or install authority. */
dak_download_decision dak_download_evaluate(const dak_download_request *request);
const char *dak_download_decision_name(dak_download_decision decision);
#ifdef __cplusplus
}
#endif
#endif
