#include "dak/deploy_gate.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    dak_deploy_request request;
    (void)memset(&request, 0, sizeof(request));

    request.action = DAK_DEPLOY_INSPECT;
    request.target_status = DAK_DEPLOY_TARGET_BLOCKED;
    assert(dak_deploy_authorize(&request) == 1);

    request.action = DAK_DEPLOY_FETCH;
    request.target_status = DAK_DEPLOY_TARGET_ADAPTER_PENDING;
    request.signature_verified = true;
    request.sha256_verified = true;
    assert(dak_deploy_authorize(&request) == 1);

    request.action = DAK_DEPLOY_WRITE_MEDIA;
    request.target_status = DAK_DEPLOY_TARGET_ADAPTER_PENDING;
    request.exact_device_identity_verified = true;
    request.recovery_path_verified = true;
    request.explicit_user_confirmation = true;
    request.media_writer_adapter_verified = true;
    assert(dak_deploy_authorize(&request) == 0);

    request.target_status = DAK_DEPLOY_TARGET_VERIFIED;
    request.media_writer_adapter_verified = false;
    assert(dak_deploy_authorize(&request) == 0);

    request.media_writer_adapter_verified = true;
    assert(dak_deploy_authorize(&request) == 1);

    request.action = DAK_DEPLOY_FLASH_FIRMWARE;
    assert(dak_deploy_authorize(&request) == 0);

    request.action = (dak_deploy_action)99;
    assert(dak_deploy_authorize(&request) == 0);
    assert(dak_deploy_authorize(0) == 0);

    return 0;
}
