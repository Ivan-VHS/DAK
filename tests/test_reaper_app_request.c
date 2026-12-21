#include "app_request.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static DakReaperAppRequestV1 process_request(void) {
    return (DakReaperAppRequestV1) {
        .version = DAK_REAPER_APP_REQUEST_VERSION,
        .operation = DAK_REAPER_APP_OPERATION_PROCESS_ADMIT,
        .request_id = 1u,
        .capability_id = 7u
    };
}

static DakReaperAppRequestV1 memory_request(void) {
    return (DakReaperAppRequestV1) {
        .version = DAK_REAPER_APP_REQUEST_VERSION,
        .operation = DAK_REAPER_APP_OPERATION_MEMORY_MAP_ADMIT,
        .request_id = 2u,
        .capability_id = 9u,
        .virtual_address = UINT64_C(0x4000),
        .physical_address = UINT64_C(0x8000),
        .length = UINT64_C(0x8000),
        .page_size = 4096u,
        .permissions = DAK_REAPER_APP_PERMISSION_READ |
                       DAK_REAPER_APP_PERMISSION_WRITE
    };
}

static void accepts_well_formed_requests(void) {
    DakReaperAppValidation validation = { DAK_REAPER_APP_STATUS_INVALID_ARGUMENT, 1u };
    DakReaperAppRequestV1 process = process_request();
    DakReaperAppRequestV1 memory = memory_request();

    assert(dak_reaper_app_request_validate(&process, sizeof process, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_VALID && validation.reserved == 0u);
    assert(dak_reaper_app_request_validate(&memory, sizeof memory, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_VALID);
}

static void rejects_invalid_headers_and_authority(void) {
    DakReaperAppValidation validation;
    DakReaperAppRequestV1 request = process_request();

    request.version = 2u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_VERSION);

    request = process_request();
    request.request_id = 0u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_IDENTITY);

    request = process_request();
    request.capability_id = 0u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_MISSING_CAPABILITY);

    request = process_request();
    request.flags = 1u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_RESERVED_BITS);

    request = process_request();
    request.reserved = 1u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_RESERVED_BITS);
}

static void rejects_malformed_operation_payloads(void) {
    DakReaperAppValidation validation;
    DakReaperAppRequestV1 request = process_request();

    request.virtual_address = UINT64_C(0x1000);
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_PROCESS_FIELDS);

    request = process_request();
    request.operation = 99u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_OPERATION);

    request = memory_request();
    request.length = 0u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_MEMORY_RANGE);
}

static void enforces_page_alignment_and_w_x(void) {
    DakReaperAppValidation validation;
    DakReaperAppRequestV1 request = memory_request();

    request.virtual_address += 1u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_ALIGNMENT);

    request = memory_request();
    request.physical_address += 1u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_ALIGNMENT);

    request = memory_request();
    request.length = 4097u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_ALIGNMENT);

    request = memory_request();
    request.page_size = 3000u;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_ALIGNMENT);

    request = memory_request();
    request.permissions = DAK_REAPER_APP_PERMISSION_WRITE |
                          DAK_REAPER_APP_PERMISSION_EXECUTE;
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_FORBIDDEN_WX);
}

static void rejects_overflow_and_bad_storage(void) {
    DakReaperAppValidation validation;
    DakReaperAppRequestV1 request = memory_request();

    request.virtual_address = UINT64_MAX - UINT64_C(0x0fff);
    request.length = UINT64_C(0x2000);
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_MEMORY_RANGE);

    request = memory_request();
    request.physical_address = UINT64_MAX - UINT64_C(0x0fff);
    request.length = UINT64_C(0x2000);
    assert(!dak_reaper_app_request_validate(&request, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_MEMORY_RANGE);

    request = process_request();
    assert(!dak_reaper_app_request_validate(&request, sizeof request - 1u, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_SIZE);
    assert(!dak_reaper_app_request_validate(NULL, sizeof request, &validation));
    assert(validation.status == DAK_REAPER_APP_STATUS_INVALID_ARGUMENT);
    assert(!dak_reaper_app_request_validate(&request, sizeof request, NULL));
}

int main(void) {
    accepts_well_formed_requests();
    rejects_invalid_headers_and_authority();
    rejects_malformed_operation_payloads();
    enforces_page_alignment_and_w_x();
    rejects_overflow_and_bad_storage();
    puts("DAK_REAPER_APP_REQUEST:PASS");
    return 0;
}
