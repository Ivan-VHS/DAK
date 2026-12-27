#ifndef PYTYLIKI_WORKFRAME_H
#define PYTYLIKI_WORKFRAME_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_WORKFRAME_SCHEMA "pytyliki.workframe-autoscaling.v1"
#define PL_WORKFRAME_MAX_SPECS 256u
#define PL_WORKFRAME_MAX_NODES 1024u
#define PL_WORKFRAME_MAX_REPLICAS_PER_SPEC 256u
#define PL_WORKFRAME_MAX_LOAD_BPS 10000u
#define PL_WORKFRAME_SCALE_OUT_PERCENT 120u
#define PL_WORKFRAME_SCALE_IN_PERCENT 60u
#define PL_WORKFRAME_KIND_COUNT 60u

typedef struct {
    const char *id;
    const char *label;
    const char *role;
} pl_workframe_kind;

typedef struct {
    const char *template_id;
    const char *kind;
    size_t min_instances;
    size_t max_instances;
    size_t current_instances;
    unsigned target_load_bps;
} pl_workframe_spec;

typedef struct {
    char template_id[64];
    char kind_id[64];
    size_t replica_index;
} pl_workframe_instance;

typedef struct {
    pl_workframe_instance *items;
    size_t length;
    size_t capacity;
} pl_workframe_plan;

typedef struct {
    char message[160];
    size_t index;
} pl_workframe_error;

/* Catalog records are static and immutable; lookup accepts an ID or label. */
const pl_workframe_kind *pl_workframe_catalog(size_t *count);
const pl_workframe_kind *pl_workframe_find(const char *name);

/* Build the minimum replica set into caller-owned storage; no allocation occurs. */
int pl_workframe_autocreate(const pl_workframe_spec *specs,
                            size_t spec_count,
                            size_t budget,
                            pl_workframe_plan *plan,
                            pl_workframe_error *error);

/* One deterministic scale decision with fixed scale-out and scale-in bands. */
int pl_workframe_next_instances(size_t current,
                                unsigned observed_load_bps,
                                unsigned target_load_bps,
                                size_t minimum,
                                size_t maximum,
                                size_t max_step,
                                size_t *desired,
                                pl_workframe_error *error);

/* Reconcile a complete desired graph. A budget/capacity error leaves plan empty. */
int pl_workframe_autoscale(const pl_workframe_spec *specs,
                           const unsigned *observed_loads_bps,
                           size_t spec_count,
                           size_t budget,
                           size_t max_step,
                           pl_workframe_plan *plan,
                           pl_workframe_error *error);

#ifdef __cplusplus
}
#endif

#endif
