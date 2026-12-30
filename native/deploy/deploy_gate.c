#include "dak/deploy_gate.h"

int dak_deploy_authorize(const dak_deploy_request *request)
{
    if (request == 0) {
        return 0;
    }

    if (request->action < DAK_DEPLOY_INSPECT || request->action > DAK_DEPLOY_FLASH_FIRMWARE) {
        return 0;
    }

    if (request->target_status < DAK_DEPLOY_TARGET_EXPERIMENTAL ||
        request->target_status > DAK_DEPLOY_TARGET_BLOCKED) {
        return 0;
    }

    if (request->action == DAK_DEPLOY_INSPECT) {
        return 1;
    }

    if (request->target_status == DAK_DEPLOY_TARGET_BLOCKED ||
        !request->signature_verified || !request->sha256_verified) {
        return 0;
    }

    if (request->action == DAK_DEPLOY_FETCH) {
        return 1;
    }

    if (request->target_status != DAK_DEPLOY_TARGET_VERIFIED ||
        !request->exact_device_identity_verified ||
        !request->recovery_path_verified ||
        !request->explicit_user_confirmation) {
        return 0;
    }

    if (request->action == DAK_DEPLOY_WRITE_MEDIA) {
        return request->media_writer_adapter_verified ? 1 : 0;
    }

    if (request->action == DAK_DEPLOY_INSTALL_OS) {
        return request->os_installer_adapter_verified ? 1 : 0;
    }

    /* Firmware flashing has no implementation or qualified adapter in v1. */
    return 0;
}
