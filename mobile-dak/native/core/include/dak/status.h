#ifndef DAK_MOBILE_STATUS_H
#define DAK_MOBILE_STATUS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_status {
    DAK_OK = 0,
    DAK_ERR_NULL = 1,
    DAK_ERR_INVALID = 2,
    DAK_ERR_RANGE = 3,
    DAK_ERR_CAPACITY = 4,
    DAK_ERR_EMPTY = 5,
    DAK_ERR_FULL = 6,
    DAK_ERR_PERMISSION = 7,
    DAK_ERR_STALE = 8,
    DAK_ERR_STATE = 9
} dak_status_t;

const char *dak_status_name(dak_status_t status);

#ifdef __cplusplus
}
#endif
#endif
