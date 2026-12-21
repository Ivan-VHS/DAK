#ifndef DAK_NEURO_POLICY_H
#define DAK_NEURO_POLICY_H

#include <stdint.h>

#if defined(_WIN32)
#  if defined(DAK_NEURO_POLICY_BUILD)
#    define DAK_NEURO_API __declspec(dllexport)
#  else
#    define DAK_NEURO_API __declspec(dllimport)
#  endif
#else
#  define DAK_NEURO_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum dak_neuro_decision {
    DAK_NEURO_REJECT = 0,
    DAK_NEURO_ANALYZE = 1,
    DAK_NEURO_REVIEW_ONLY = 2
};

enum dak_neuro_input_flags {
    DAK_NEURO_INPUT_BINARY = 1u << 0,
    DAK_NEURO_INPUT_SYMLINK = 1u << 1,
    DAK_NEURO_INPUT_SECRET = 1u << 2,
    DAK_NEURO_INPUT_GENERATED = 1u << 3
};

enum {
    DAK_NEURO_MAX_PATH_BYTES = 1024,
    DAK_NEURO_MAX_FILE_BYTES = 65536,
    DAK_NEURO_MAX_FILE_COUNT = 256
};

typedef struct dak_neuro_policy_result {
    uint32_t decision;
    uint32_t flags;
    char reason[96];
} dak_neuro_policy_result;

/*
 * Validates one repository-relative source path before it can leave the host.
 * The function is deterministic, allocation-free and safe for concurrent use.
 * Returns 0 when the result is populated; returns -1 for an invalid API call.
 */
DAK_NEURO_API int dak_neuro_policy_check(
    const char *relative_path,
    uint64_t file_size,
    uint32_t file_count,
    uint32_t input_flags,
    dak_neuro_policy_result *result);

DAK_NEURO_API const char *dak_neuro_policy_version(void);

#ifdef __cplusplus
}
#endif

#endif
