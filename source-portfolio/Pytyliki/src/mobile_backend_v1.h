#ifndef PYTYLIKI_MOBILE_BACKEND_V1_H
#define PYTYLIKI_MOBILE_BACKEND_V1_H
#include <stdint.h>
#include "interop.h"
#ifdef __cplusplus
extern "C" {
#endif
#define PYTYLIKI_MOBILE_BACKEND_ABI_V1 1u
#define PYTYLIKI_MOBILE_BACKEND_JSON_SCHEMA "pytyliki.mobile.device.v1"
PYTYLIKI_FFI_API uint32_t pytyliki_mobile_backend_abi_v1(void);
/* Synchronous read-only snapshot JSON. No pointer retained, no network.
 * Capacity includes NUL. required_capacity returns exact bytes including NUL.
 * BUFFER_TOO_SMALL leaves out[0]=NUL when a nonempty output is supplied. */
PYTYLIKI_FFI_API int32_t pytyliki_mobile_device_snapshot_json_v1(
    char *out, uint64_t out_capacity, uint64_t *required_capacity);
#ifdef __cplusplus
}
#endif
#endif
