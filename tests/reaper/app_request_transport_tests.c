#include "app_request.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static DakReaperAppRequestV1 process_request(void) {
    DakReaperAppRequestV1 request;
    memset(&request, 0, sizeof request);
    request.version = DAK_REAPER_APP_REQUEST_VERSION;
    request.operation = DAK_REAPER_APP_OPERATION_PROCESS_ADMIT;
    request.request_id = 101U;
    request.capability_id = 7U;
    return request;
}
static DakReaperAppRequestV1 memory_request(void) {
    DakReaperAppRequestV1 request;
    memset(&request, 0, sizeof request);
    request.version = DAK_REAPER_APP_REQUEST_VERSION;
    request.operation = DAK_REAPER_APP_OPERATION_MEMORY_MAP_ADMIT;
    request.request_id = 102U;
    request.capability_id = 7U;
    request.virtual_address = UINT64_C(0x1000);
    request.physical_address = UINT64_C(0x2000);
    request.length = UINT64_C(0x1000);
    request.page_size = 4096U;
    request.permissions = DAK_REAPER_APP_PERMISSION_READ | DAK_REAPER_APP_PERMISSION_WRITE;
    return request;
}
int main(void) {
    DakReaperAppValidation validation;
    DakReaperAppRequestV1 request = process_request();
    assert(dak_reaper_app_request_validate(&request, sizeof request, &validation) == 1);
    assert(validation.status == DAK_REAPER_APP_STATUS_VALID);

    assert(dak_reaper_app_request_validate(&request, sizeof request - 1U, &validation) == 0);
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_SIZE);

    request = process_request();
    request.version++;
    assert(dak_reaper_app_request_validate(&request, sizeof request, &validation) == 0);
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_VERSION);

    request = process_request();
    request.capability_id = 0U;
    assert(dak_reaper_app_request_validate(&request, sizeof request, &validation) == 0);
    assert(validation.status == DAK_REAPER_APP_STATUS_MISSING_CAPABILITY);

    request = memory_request();
    assert(dak_reaper_app_request_validate(&request, sizeof request, &validation) == 1);
    assert(validation.status == DAK_REAPER_APP_STATUS_VALID);

    request.permissions |= DAK_REAPER_APP_PERMISSION_EXECUTE;
    assert(dak_reaper_app_request_validate(&request, sizeof request, &validation) == 0);
    assert(validation.status == DAK_REAPER_APP_STATUS_FORBIDDEN_WX);

    request = memory_request();
    request.virtual_address++;
    assert(dak_reaper_app_request_validate(&request, sizeof request, &validation) == 0);
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_ALIGNMENT);

    request = memory_request();
    request.flags = 1U;
    assert(dak_reaper_app_request_validate(&request, sizeof request, &validation) == 0);
    assert(validation.status == DAK_REAPER_APP_STATUS_RESERVED_BITS);

    puts("DAK Reaper app request validator: 8 assertions passed");
    return 0;
}
