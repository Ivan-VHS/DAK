#ifndef OPLAGE_AUTHENTICODE_H
#define OPLAGE_AUTHENTICODE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPLAGE_AUTHENTICODE_PATH_CAP 1024u

typedef enum oplage_authenticode_result {
    OPLAGE_AUTHENTICODE_OK = 0,
    OPLAGE_AUTHENTICODE_INVALID_ARGUMENT,
    OPLAGE_AUTHENTICODE_NOT_TRUSTED,
    OPLAGE_AUTHENTICODE_PLATFORM_UNAVAILABLE
} oplage_authenticode_result;

/*
 * Verifies a local file with the Windows Authenticode trust policy.
 * The provider suppresses UI and uses cached URL retrieval only.
 * Revocation status is not queried by this operation.
 */
oplage_authenticode_result oplage_authenticode_verify_file_utf8(
    const char *path_utf8,
    int32_t *trust_status,
    char *error_text,
    size_t error_capacity);

const char *oplage_authenticode_result_name(oplage_authenticode_result result);

#ifdef __cplusplus
}
#endif

#endif
