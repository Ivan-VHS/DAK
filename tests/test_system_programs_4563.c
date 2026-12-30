#include "dak/system_programs.h"
#include <assert.h>
#include <stddef.h>
#include <string.h>
static dak_system_program_request_v1 valid(void)
{
    return (dak_system_program_request_v1){1u, 1u, 10u, 1u, 128u, 0u};
}
int main(void)
{
    dak_system_program_request_v1 r = valid();
    assert(sizeof(r) == 24u);
    assert(dak_system_program_request_validate(&r) == DAK_SYSTEM_PROGRAM_OK);
    r.program_ordinal = 0u;
    assert(dak_system_program_request_validate(&r) == DAK_SYSTEM_PROGRAM_UNKNOWN_PROGRAM);
    r = valid(); r.program_ordinal = 4564u;
    assert(dak_system_program_request_validate(&r) == DAK_SYSTEM_PROGRAM_UNKNOWN_PROGRAM);
    r = valid(); r.abi_major = 2u;
    assert(dak_system_program_request_validate(&r) == DAK_SYSTEM_PROGRAM_UNSUPPORTED_ABI);
    r = valid(); r.request_id = 0u;
    assert(dak_system_program_request_validate(&r) == DAK_SYSTEM_PROGRAM_INVALID_REQUEST_ID);
    r = valid(); r.sequence = 0u;
    assert(dak_system_program_request_validate(&r) == DAK_SYSTEM_PROGRAM_INVALID_SEQUENCE);
    r = valid(); r.argument_bytes = 65536u;
    assert(dak_system_program_request_validate(&r) == DAK_SYSTEM_PROGRAM_OK);
    r.argument_bytes = 65537u;
    assert(dak_system_program_request_validate(&r) == DAK_SYSTEM_PROGRAM_ARGUMENT_BUDGET_EXCEEDED);
    r = valid(); r.reserved = 1u;
    assert(dak_system_program_request_validate(&r) == DAK_SYSTEM_PROGRAM_INVALID_RESERVED);
    assert(dak_system_program_request_validate(NULL) == DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT);
    assert(strcmp(dak_system_program_status_name(DAK_SYSTEM_PROGRAM_OK), "ok") == 0);
    assert(strcmp(dak_system_program_status_name((dak_system_program_status)999), "unknown-status") == 0);
    return 0;
}
