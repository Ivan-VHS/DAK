#include "dak/system_programs.h"
_Static_assert(sizeof(dak_system_program_request_v1) == 24u, "system-program request ABI must remain 24 bytes");
dak_system_program_status dak_system_program_request_validate(const dak_system_program_request_v1 *r)
{
    if (r == 0) return DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT;
    if (r->abi_major != DAK_SYSTEM_PROGRAM_ABI_MAJOR) return DAK_SYSTEM_PROGRAM_UNSUPPORTED_ABI;
    if (r->program_ordinal == 0u || r->program_ordinal > DAK_SYSTEM_PROGRAM_CATALOG_COUNT) return DAK_SYSTEM_PROGRAM_UNKNOWN_PROGRAM;
    if (r->request_id == 0u || r->request_id > DAK_SYSTEM_PROGRAM_MAX_REQUEST_ID) return DAK_SYSTEM_PROGRAM_INVALID_REQUEST_ID;
    if (r->sequence == 0u || r->sequence > DAK_SYSTEM_PROGRAM_MAX_SEQUENCE) return DAK_SYSTEM_PROGRAM_INVALID_SEQUENCE;
    if (r->argument_bytes > DAK_SYSTEM_PROGRAM_MAX_ARGUMENT_BYTES) return DAK_SYSTEM_PROGRAM_ARGUMENT_BUDGET_EXCEEDED;
    if (r->reserved != 0u) return DAK_SYSTEM_PROGRAM_INVALID_RESERVED;
    return DAK_SYSTEM_PROGRAM_OK;
}
const char *dak_system_program_status_name(dak_system_program_status s)
{
    switch (s) {
    case DAK_SYSTEM_PROGRAM_OK: return "ok";
    case DAK_SYSTEM_PROGRAM_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_SYSTEM_PROGRAM_UNSUPPORTED_ABI: return "unsupported-abi";
    case DAK_SYSTEM_PROGRAM_UNKNOWN_PROGRAM: return "unknown-program";
    case DAK_SYSTEM_PROGRAM_INVALID_REQUEST_ID: return "invalid-request-id";
    case DAK_SYSTEM_PROGRAM_INVALID_SEQUENCE: return "invalid-sequence";
    case DAK_SYSTEM_PROGRAM_ARGUMENT_BUDGET_EXCEEDED: return "argument-budget-exceeded";
    case DAK_SYSTEM_PROGRAM_INVALID_RESERVED: return "invalid-reserved";
    default: return "unknown-status";
    }
}
