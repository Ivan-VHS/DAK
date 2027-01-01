#ifndef DAK_SETTINGS_CONTRACT_H
#define DAK_SETTINGS_CONTRACT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SETTINGS_SCOPE_COUNT 4U

typedef enum dak_settings_scope {
    DAK_SETTINGS_SCOPE_POLICY = 0,
    DAK_SETTINGS_SCOPE_SYSTEM = 1,
    DAK_SETTINGS_SCOPE_USER_SESSION = 2,
    DAK_SETTINGS_SCOPE_APP_PROFILE = 3
} dak_settings_scope_t;

typedef struct dak_settings_candidate {
    dak_settings_scope_t scope;
    bool present;
    bool valid;
} dak_settings_candidate_t;

typedef struct dak_settings_resolution {
    bool found;
    dak_settings_scope_t scope;
    size_t candidate_index;
} dak_settings_resolution_t;

/*
 * Resolve one value using Policy > System > User/Session > App/Profile.
 *
 * A malformed candidate set is rejected as a whole. In particular, a
 * present-but-invalid higher-priority value must not silently fall through
 * to a lower-priority value and bypass policy.
 *
 * An empty candidate set is valid and returns found=false.
 */
bool dak_settings_resolve(
    const dak_settings_candidate_t *candidates,
    size_t candidate_count,
    dak_settings_resolution_t *out_resolution
);

/* Inclusive range check; inverted bounds are always invalid. */
bool dak_settings_integer_in_range(int64_t value, int64_t minimum, int64_t maximum);

#ifdef __cplusplus
}
#endif

#endif
