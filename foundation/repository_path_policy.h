#ifndef DAK_REPOSITORY_PATH_POLICY_H
#define DAK_REPOSITORY_PATH_POLICY_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_repository_path_status {
    DAK_REPOSITORY_PATH_VALID = 0,
    DAK_REPOSITORY_PATH_EMPTY,
    DAK_REPOSITORY_PATH_TOO_LONG,
    DAK_REPOSITORY_PATH_ABSOLUTE,
    DAK_REPOSITORY_PATH_TRAVERSAL,
    DAK_REPOSITORY_PATH_INVALID_SEGMENT,
    DAK_REPOSITORY_PATH_INVALID_CHARACTER
} dak_repository_path_status;

/* Validate a UTF-8, slash-separated path relative to a repository root.
 * The caller must still canonicalize the filesystem path and enforce root containment.
 */
dak_repository_path_status dak_repository_path_validate(const char *path);
const char *dak_repository_path_status_name(dak_repository_path_status status);

#ifdef __cplusplus
}
#endif

#endif
