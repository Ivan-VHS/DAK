#ifndef DAK_DEPLOY_GATE_H
#define DAK_DEPLOY_GATE_H

#include <stdbool.h>

typedef enum dak_deploy_action {
    DAK_DEPLOY_INSPECT = 0,
    DAK_DEPLOY_FETCH = 1,
    DAK_DEPLOY_WRITE_MEDIA = 2,
    DAK_DEPLOY_INSTALL_OS = 3,
    DAK_DEPLOY_FLASH_FIRMWARE = 4
} dak_deploy_action;

typedef enum dak_deploy_target_status {
    DAK_DEPLOY_TARGET_EXPERIMENTAL = 0,
    DAK_DEPLOY_TARGET_ADAPTER_PENDING = 1,
    DAK_DEPLOY_TARGET_VERIFIED = 2,
    DAK_DEPLOY_TARGET_BLOCKED = 3
} dak_deploy_target_status;

typedef struct dak_deploy_request {
    dak_deploy_action action;
    dak_deploy_target_status target_status;
    bool signature_verified;
    bool sha256_verified;
    bool exact_device_identity_verified;
    bool recovery_path_verified;
    bool explicit_user_confirmation;
    bool media_writer_adapter_verified;
    bool os_installer_adapter_verified;
} dak_deploy_request;

/* Returns 1 only when the requested operation meets the complete policy gate. */
int dak_deploy_authorize(const dak_deploy_request *request);

#endif
