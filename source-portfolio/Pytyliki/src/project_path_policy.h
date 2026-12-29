#ifndef PYTYLIKI_PROJECT_PATH_POLICY_H
#define PYTYLIKI_PROJECT_PATH_POLICY_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum pl_project_path_status {
    PL_PROJECT_PATH_VALID = 0,
    PL_PROJECT_PATH_EMPTY,
    PL_PROJECT_PATH_TOO_LONG,
    PL_PROJECT_PATH_ABSOLUTE,
    PL_PROJECT_PATH_TRAVERSAL,
    PL_PROJECT_PATH_INVALID_CHARACTER,
    PL_PROJECT_PATH_INVALID_SEGMENT
} pl_project_path_status;

/*
 * Validate a repository-relative path before a host application opens it.
 *
 * This is a lexical policy only. The host must still resolve the path and
 * verify that the final filesystem object remains beneath its repository root.
 */
pl_project_path_status pl_project_path_validate(const char *path);
const char *pl_project_path_status_name(pl_project_path_status status);

#ifdef __cplusplus
}
#endif

#endif
