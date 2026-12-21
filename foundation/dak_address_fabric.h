#ifndef DAK_ADDRESS_FABRIC_H
#define DAK_ADDRESS_FABRIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ADDRESS_FABRIC_LEVELS 128u
#define DAK_ADDRESS_FABRIC_INDEX_BITS 9u
#define DAK_ADDRESS_FABRIC_PATH_BITS \
    (DAK_ADDRESS_FABRIC_LEVELS * DAK_ADDRESS_FABRIC_INDEX_BITS)
#define DAK_ADDRESS_FABRIC_FANOUT 512u
#define DAK_ADDRESS_FABRIC_PAGE_SIZE 4096u
#define DAK_ADDRESS_FABRIC_OFFSET_BITS 12u
#define DAK_ADDRESS_FABRIC_LOGICAL_ADDRESS_BITS \
    (DAK_ADDRESS_FABRIC_PATH_BITS + DAK_ADDRESS_FABRIC_OFFSET_BITS)
#define DAK_ADDRESS_FABRIC_OFFSET_MASK (DAK_ADDRESS_FABRIC_PAGE_SIZE - 1u)

#define DAK_ADDRESS_READ  (UINT64_C(1) << 0)
#define DAK_ADDRESS_WRITE (UINT64_C(1) << 1)
#define DAK_ADDRESS_EXEC  (UINT64_C(1) << 2)
#define DAK_ADDRESS_USER  (UINT64_C(1) << 3)

#define DAK_ADDRESS_PERMISSION_MASK \
    (DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC)
#define DAK_ADDRESS_FLAGS_MASK \
    (DAK_ADDRESS_PERMISSION_MASK | DAK_ADDRESS_USER)

typedef struct dak_address_path {
    uint16_t index[DAK_ADDRESS_FABRIC_LEVELS];
    uint16_t offset;
} dak_address_path;

typedef struct dak_address_fabric_node dak_address_fabric_node;

typedef void *(*dak_address_node_allocate_fn)(void *context, size_t size, size_t alignment);
typedef void (*dak_address_node_release_fn)(void *context, void *node);

typedef struct dak_address_fabric_ops {
    void *context;
    dak_address_node_allocate_fn allocate_node;
    dak_address_node_release_fn release_node;
} dak_address_fabric_ops;

typedef struct dak_address_fabric {
    dak_address_fabric_node *root;
    uint64_t physical_address_mask;
    uint64_t mapping_count;
    uint64_t node_count;
    uint64_t node_limit;
    uint8_t physical_address_bits;
    uint8_t initialized;
    uint8_t reserved[6];
    dak_address_fabric_ops ops;
} dak_address_fabric;

typedef enum dak_address_fabric_status {
    DAK_ADDRESS_FABRIC_OK = 0,
    DAK_ADDRESS_FABRIC_INVALID_ARGUMENT = -1,
    DAK_ADDRESS_FABRIC_INVALID_PATH = -2,
    DAK_ADDRESS_FABRIC_INVALID_ADDRESS = -3,
    DAK_ADDRESS_FABRIC_INVALID_FLAGS = -4,
    DAK_ADDRESS_FABRIC_NOT_MAPPED = -5,
    DAK_ADDRESS_FABRIC_ALREADY_MAPPED = -6,
    DAK_ADDRESS_FABRIC_OUT_OF_MEMORY = -7,
    DAK_ADDRESS_FABRIC_CORRUPT = -8
} dak_address_fabric_status;

/* The fabric is zero-initialized before first use. node_limit bounds live
 * Patricia/radix nodes, not virtual-address depth. */
dak_address_fabric_status dak_address_fabric_init(
    dak_address_fabric *fabric,
    uint8_t physical_address_bits,
    uint64_t node_limit,
    const dak_address_fabric_ops *ops
);

/* Frees fabric metadata only. Physical frames remain caller-owned. */
void dak_address_fabric_destroy(dak_address_fabric *fabric);

/* Compatibility mapping: the mapping binding is zero. */
dak_address_fabric_status dak_address_fabric_map(
    dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t physical_address,
    uint64_t flags
);

/* Bind a logical key to a frame and a backend-owned token (for example a CPU
 * virtual mapping-window address). The binding is opaque to the fabric. */
dak_address_fabric_status dak_address_fabric_map_bound(
    dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t physical_address,
    uint64_t flags,
    uint64_t binding
);

dak_address_fabric_status dak_address_fabric_unmap(
    dak_address_fabric *fabric,
    const dak_address_path *path
);

dak_address_fabric_status dak_address_fabric_protect(
    dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t flags
);

/* Lookup returns the physical address plus in-page offset. binding and flags
 * are optional outputs. */
dak_address_fabric_status dak_address_fabric_lookup(
    const dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t *physical_address,
    uint64_t *effective_flags,
    uint64_t *binding);

/* Legacy translate entry point. */
dak_address_fabric_status dak_address_fabric_translate(
    const dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t *physical_address,
    uint64_t *effective_flags
);

#ifdef __cplusplus
}
#endif

#endif
