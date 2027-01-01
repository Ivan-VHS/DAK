#ifndef DAK_PHANTOM_MESH_H
#define DAK_PHANTOM_MESH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MESH_REPLICA_CAPACITY 16u
#define DAK_MESH_REPLICA_ID_CAPACITY 64u

typedef enum dak_mesh_status {
    DAK_MESH_OK = 0,
    DAK_MESH_INVALID_ARGUMENT = -1,
    DAK_MESH_CAPACITY_EXCEEDED = -2,
    DAK_MESH_CONFLICT = -3,
    DAK_MESH_OVERFLOW = -4
} dak_mesh_status;

typedef struct dak_mesh_lww_register {
    uint64_t lamport;
    char replica_id[DAK_MESH_REPLICA_ID_CAPACITY];
    int64_t value;
    uint8_t deleted;
} dak_mesh_lww_register;

typedef struct dak_mesh_pn_component {
    char replica_id[DAK_MESH_REPLICA_ID_CAPACITY];
    uint64_t positive;
    uint64_t negative;
} dak_mesh_pn_component;

typedef struct dak_mesh_pn_counter {
    size_t count;
    dak_mesh_pn_component components[DAK_MESH_REPLICA_CAPACITY];
} dak_mesh_pn_counter;

/* Deterministic register merge. Equal actor/clock with different payload is a conflict. */
dak_mesh_status dak_mesh_lww_merge(
    const dak_mesh_lww_register *left,
    const dak_mesh_lww_register *right,
    dak_mesh_lww_register *out_register
);

/* Merge per-replica PN components by component-wise maximum; output is caller-owned. */
dak_mesh_status dak_mesh_pn_counter_merge(
    const dak_mesh_pn_counter *left,
    const dak_mesh_pn_counter *right,
    dak_mesh_pn_counter *out_counter
);

/* Returns a checked signed value; overflow is rejected, never wrapped. */
dak_mesh_status dak_mesh_pn_counter_value(
    const dak_mesh_pn_counter *counter,
    int64_t *out_value
);

#ifdef __cplusplus
}
#endif
#endif
