#ifndef DAK_COMPONENT_FABRIC_H
#define DAK_COMPONENT_FABRIC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_COMPONENT_FABRIC_MAX_COMPONENTS 64u
#define DAK_COMPONENT_FABRIC_MAX_DEPENDENCIES 8u
#define DAK_COMPONENT_FABRIC_MAX_ID_LENGTH 47u

typedef struct dak_component_descriptor {
    const char *id;
    const char *const *depends_on;
    size_t dependency_count;
} dak_component_descriptor;

typedef enum dak_component_fabric_status {
    DAK_COMPONENT_FABRIC_OK = 0,
    DAK_COMPONENT_FABRIC_INVALID_ARGUMENT,
    DAK_COMPONENT_FABRIC_LIMIT_EXCEEDED,
    DAK_COMPONENT_FABRIC_INVALID_ID,
    DAK_COMPONENT_FABRIC_DUPLICATE_ID,
    DAK_COMPONENT_FABRIC_DUPLICATE_DEPENDENCY,
    DAK_COMPONENT_FABRIC_UNKNOWN_DEPENDENCY,
    DAK_COMPONENT_FABRIC_SELF_DEPENDENCY,
    DAK_COMPONENT_FABRIC_CYCLE
} dak_component_fabric_status;

typedef struct dak_component_plan {
    size_t count;
    size_t ordered_indices[DAK_COMPONENT_FABRIC_MAX_COMPONENTS];
} dak_component_plan;

/*
 * Validate a bounded component catalogue and build a stable dependency order.
 *
 * The function performs no allocation, I/O, loading or execution. The returned
 * indices refer to the caller's original descriptor array. Ready components
 * are selected in input order to keep plans deterministic.
 */
dak_component_fabric_status dak_component_fabric_build_plan(
    const dak_component_descriptor *components,
    size_t component_count,
    dak_component_plan *plan
);

const char *dak_component_fabric_status_string(dak_component_fabric_status status);

#ifdef __cplusplus
}
#endif

#endif
