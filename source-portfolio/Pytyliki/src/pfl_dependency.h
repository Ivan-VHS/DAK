#ifndef PYTYLIKI_PFL_DEPENDENCY_H
#define PYTYLIKI_PFL_DEPENDENCY_H

#include <stddef.h>
#include <stdint.h>

#include "trace.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PL_PFL_SCHEMA "pytyliki.pfl-dependency.v1"
#define PL_PFL_MAX_NODES 256u
#define PL_PFL_MAX_INPUTS 2u
#define PL_PFL_UNIT_MAX PL_TRACE_UNIT_MAX

typedef enum {
    PL_PFL_VALUE_NUMBER = 1,
    PL_PFL_VALUE_BOOL = 2
} pl_pfl_value_kind;

typedef struct {
    pl_pfl_value_kind kind;
    union {
        double number;
        int boolean;
    } as;
} pl_pfl_value;

typedef enum {
    PL_PFL_NODE_MEASUREMENT = 1,
    PL_PFL_NODE_CONSTANT = 2,
    PL_PFL_NODE_EXPRESSION = 3
} pl_pfl_node_kind;

typedef enum {
    PL_PFL_OP_ADD = 1,
    PL_PFL_OP_SUBTRACT = 2,
    PL_PFL_OP_MULTIPLY = 3,
    PL_PFL_OP_DIVIDE = 4,
    PL_PFL_OP_GREATER = 5,
    PL_PFL_OP_GREATER_EQUAL = 6,
    PL_PFL_OP_LESS = 7,
    PL_PFL_OP_LESS_EQUAL = 8,
    PL_PFL_OP_EQUAL = 9,
    PL_PFL_OP_AND = 10,
    PL_PFL_OP_OR = 11,
    PL_PFL_OP_NOT = 12
} pl_pfl_operation;

typedef enum {
    PL_PFL_OK = 0,
    PL_PFL_INVALID_ARGUMENT = 1,
    PL_PFL_LIMIT_EXCEEDED = 2,
    PL_PFL_DUPLICATE_ID = 3,
    PL_PFL_NODE_NOT_FOUND = 4,
    PL_PFL_TYPE_MISMATCH = 5,
    PL_PFL_UNIT_MISMATCH = 6,
    PL_PFL_GRAPH_SEALED = 7,
    PL_PFL_NOT_READY = 8,
    PL_PFL_DIVISION_BY_ZERO = 9,
    PL_PFL_NONFINITE_RESULT = 10,
    PL_PFL_GENERATION_OVERFLOW = 11,
    PL_PFL_INVARIANT_FAILED = 12,
    PL_PFL_BUFFER_TOO_SMALL = 13,
    PL_PFL_PROVENANCE_MISMATCH = 14
} pl_pfl_status;

typedef struct {
    uint64_t id;
    pl_pfl_node_kind kind;
    pl_pfl_operation operation;
    size_t input_count;
    uint64_t inputs[PL_PFL_MAX_INPUTS];
    char unit[PL_PFL_UNIT_MAX];
    pl_pfl_value value;
    uint64_t generation;
    uint64_t input_generations[PL_PFL_MAX_INPUTS];
    int evaluated;
    int has_provenance;
    pl_trace_record provenance;
    pl_pfl_value pending_value;
    pl_trace_record pending_provenance;
    int has_pending;
} pl_pfl_node;

typedef struct {
    pl_pfl_node *nodes;
    size_t count;
    size_t capacity;
    uint64_t generation;
    int sealed;
    int has_pending;
} pl_pfl_graph;

typedef struct {
    uint64_t node_id;
    size_t layer;
    pl_pfl_node_kind kind;
} pl_pfl_plan_entry;

typedef struct {
    uint64_t node_id;
    uint64_t observed_generation;
    int active;
} pl_pfl_watch;

/* Graph storage and all returned arrays are owned by the caller. */
pl_pfl_status pl_pfl_graph_init(
    pl_pfl_graph *graph, pl_pfl_node *storage, size_t capacity
);

/* Add immutable constants and traced measurement inputs before first evaluate. */
pl_pfl_status pl_pfl_add_constant(
    pl_pfl_graph *graph, uint64_t id,
    const pl_pfl_value *value, const char *unit
);

pl_pfl_status pl_pfl_add_measurement(
    pl_pfl_graph *graph, uint64_t id, const pl_trace_record *record
);

/* Expressions may only depend on nodes already in the graph; cycles are rejected
   by construction and node insertion order is a deterministic topological order. */
pl_pfl_status pl_pfl_add_expression(
    pl_pfl_graph *graph, uint64_t id, pl_pfl_operation operation,
    uint64_t input_a, uint64_t input_b
);

/* Stage one or more new measurement records. Published values do not change
   until evaluate succeeds for the complete pending generation. */
pl_pfl_status pl_pfl_update_measurement(
    pl_pfl_graph *graph, uint64_t id, const pl_trace_record *record
);

/* Evaluate affected nodes atomically in dependency order. No threads are started. */
pl_pfl_status pl_pfl_evaluate(pl_pfl_graph *graph);

/* Read a published value. The provenance output is optional and is populated
   only for direct measurement nodes; derived provenance is inspected via explain. */
pl_pfl_status pl_pfl_read(
    const pl_pfl_graph *graph, uint64_t id,
    pl_pfl_value *value, uint64_t *generation,
    pl_trace_record *provenance, int *has_provenance
);

/* Return the target's upstream provenance cone in dependency-first order. */
pl_pfl_status pl_pfl_explain(
    const pl_pfl_graph *graph, uint64_t target_id,
    uint64_t *node_ids, size_t capacity, size_t *written
);

/* Return all transitive downstream consumers in dependency-first order. */
pl_pfl_status pl_pfl_dependents(
    const pl_pfl_graph *graph, uint64_t source_id,
    uint64_t *node_ids, size_t capacity, size_t *written
);

/* Structural readiness layers only; this does not authorize concurrent effects. */
pl_pfl_status pl_pfl_plan_layers(
    const pl_pfl_graph *graph,
    pl_pfl_plan_entry *entries, size_t capacity,
    size_t *written, size_t *layer_count
);

/* A watch is a caller-owned polling cursor, not a hidden thread or callback.
   The value output is required; generation and changed outputs are optional.
   A successful read advances the cursor when a new generation is observed. */
pl_pfl_status pl_pfl_watch_open(
    const pl_pfl_graph *graph, uint64_t node_id, pl_pfl_watch *watch
);
/* `changed` is required; `generation` is optional. The cursor advances only when changed is true. */
pl_pfl_status pl_pfl_watch_read(
    const pl_pfl_graph *graph, pl_pfl_watch *watch,
    pl_pfl_value *value, uint64_t *generation, int *changed
);

/* Check an already-computed boolean invariant. This never mutates hardware. */
pl_pfl_status pl_pfl_require_true(
    const pl_pfl_graph *graph, uint64_t node_id
);

const char *pl_pfl_status_name(pl_pfl_status status);

#ifdef __cplusplus
}
#endif

#endif
