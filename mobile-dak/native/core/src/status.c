#include <dak/status.h>

const char *dak_status_name(dak_status_t status)
{
    switch (status) {
    case DAK_OK: return "ok";
    case DAK_ERR_NULL: return "null";
    case DAK_ERR_INVALID: return "invalid";
    case DAK_ERR_RANGE: return "range";
    case DAK_ERR_CAPACITY: return "capacity";
    case DAK_ERR_EMPTY: return "empty";
    case DAK_ERR_FULL: return "full";
    case DAK_ERR_PERMISSION: return "permission";
    case DAK_ERR_STALE: return "stale";
    case DAK_ERR_STATE: return "state";
    default: return "unknown";
    }
}
