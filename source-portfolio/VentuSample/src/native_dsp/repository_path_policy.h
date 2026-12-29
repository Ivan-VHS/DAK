#ifndef VENTUSAMPLE_REPOSITORY_PATH_POLICY_H
#define VENTUSAMPLE_REPOSITORY_PATH_POLICY_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum ventu_repository_path_status {
    VENTU_REPOSITORY_PATH_VALID = 0,
    VENTU_REPOSITORY_PATH_EMPTY,
    VENTU_REPOSITORY_PATH_TOO_LONG,
    VENTU_REPOSITORY_PATH_ABSOLUTE,
    VENTU_REPOSITORY_PATH_TRAVERSAL,
    VENTU_REPOSITORY_PATH_INVALID_SEGMENT,
    VENTU_REPOSITORY_PATH_INVALID_CHARACTER
} ventu_repository_path_status;

ventu_repository_path_status ventu_repository_path_validate(const char *path);
const char *ventu_repository_path_status_name(ventu_repository_path_status status);

#ifdef __cplusplus
}
#endif

#endif
