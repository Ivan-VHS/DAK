#ifndef DAK_VM_H
#define DAK_VM_H

#include <stdatomic.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_VM_PAGE_SIZE UINT64_C(4096)
#define DAK_VM_MAX_REGIONS 64u
#define DAK_VM_MAX_MAPPINGS 1024u
#define DAK_VM_MAX_FRAMES 2048u
#define DAK_VM_USER_MIN UINT64_C(0x0000000000001000)
#define DAK_VM_USER_MAX UINT64_C(0x0000800000000000)

#define DAK_VM_PROT_READ  (UINT32_C(1) << 0)
#define DAK_VM_PROT_WRITE (UINT32_C(1) << 1)
#define DAK_VM_PROT_EXEC  (UINT32_C(1) << 2)
#define DAK_VM_PROT_USER  (UINT32_C(1) << 3)
#define DAK_VM_PROT_MASK  (DAK_VM_PROT_READ | DAK_VM_PROT_WRITE | \
                           DAK_VM_PROT_EXEC | DAK_VM_PROT_USER)

#define DAK_VM_REGION_PRIVATE UINT32_C(1)
#define DAK_VM_REGION_SHARED  UINT32_C(2)
#define DAK_VM_REGION_GUARD   UINT32_C(4)

#define DAK_VM_MAPPING_COW UINT32_C(1)

#define DAK_VM_PF_PRESENT    (UINT64_C(1) << 0)
#define DAK_VM_PF_WRITE      (UINT64_C(1) << 1)
#define DAK_VM_PF_USER       (UINT64_C(1) << 2)
#define DAK_VM_PF_RESERVED   (UINT64_C(1) << 3)
#define DAK_VM_PF_INSTRUCTION (UINT64_C(1) << 4)
#define DAK_VM_PF_KNOWN_MASK UINT64_C(0x1f)

typedef enum dak_vm_status {
    DAK_VM_OK = 0,
    DAK_VM_INVALID_ARGUMENT = -1,
    DAK_VM_INVALID_RANGE = -2,
    DAK_VM_PERMISSION_DENIED = -3,
    DAK_VM_NOT_MAPPED = -4,
    DAK_VM_ALREADY_MAPPED = -5,
    DAK_VM_OUT_OF_MEMORY = -6,
    DAK_VM_CAPACITY_EXHAUSTED = -7,
    DAK_VM_PROVIDER_ERROR = -8,
    DAK_VM_BUSY = -9,
    DAK_VM_CORRUPT = -10,
    DAK_VM_UNSUPPORTED_FAULT = -11
} dak_vm_status;

typedef struct dak_vm_memory_ops {
    void *context;
    /* Must return one aligned, zero-filled physical page or fail without side effects. */
    int (*allocate_zeroed_page)(void *context, uint64_t *physical_address);
    void (*release_page)(void *context, uint64_t physical_address);
    /* Copies exactly one page from source physical address to destination. */
    int (*copy_page)(void *context, uint64_t destination, uint64_t source);
} dak_vm_memory_ops;

typedef struct dak_vm_space_ops {
    void *context;
    /* On failure, page-table state must remain unchanged. */
    int (*map_page)(void *context, uint64_t virtual_address,
                    uint64_t physical_address, uint32_t protection);
    int (*unmap_page)(void *context, uint64_t virtual_address,
                      uint64_t *physical_address);
    int (*protect_page)(void *context, uint64_t virtual_address,
                        uint32_t protection);
    /* Replaces one existing mapping. On failure, the original mapping remains. */
    int (*replace_page)(void *context, uint64_t virtual_address,
                        uint64_t old_physical, uint64_t new_physical,
                        uint32_t protection);
} dak_vm_space_ops;

typedef struct dak_vm_frame_record {
    uint64_t physical_address;
    uint32_t references;
    uint8_t used;
    uint8_t reserved[3];
} dak_vm_frame_record;

typedef struct dak_vm_region {
    uint64_t start;
    uint64_t end;
    uint32_t protection;
    uint32_t type;
    uint32_t id;
    uint8_t used;
    uint8_t reserved[3];
} dak_vm_region;

typedef struct dak_vm_mapping {
    uint64_t virtual_address;
    uint64_t physical_address;
    uint32_t protection;
    uint32_t region_id;
    uint32_t state;
    /* Used only to roll back a partially completed clone operation. */
    uint32_t rollback_protection;
    uint8_t rollback_state;
    uint8_t rollback_valid;
    uint8_t used;
    uint8_t reserved;
} dak_vm_mapping;

typedef struct dak_vm_stats {
    uint64_t frames_allocated;
    uint64_t frames_released;
    uint64_t resident_frames;
    uint64_t shared_references;
    uint64_t demand_faults;
    uint64_t cow_faults;
    uint64_t cow_copy_faults;
    uint64_t oom_events;
    uint64_t rejected_faults;
} dak_vm_stats;

typedef struct dak_vm_manager {
    atomic_flag lock;
    dak_vm_memory_ops memory;
    dak_vm_frame_record frames[DAK_VM_MAX_FRAMES];
    dak_vm_stats stats;
    uint32_t frame_slots_used;
    uint8_t initialized;
    uint8_t reserved[3];
} dak_vm_manager;

typedef struct dak_vm_space {
    dak_vm_manager *manager;
    dak_vm_space_ops ops;
    dak_vm_region regions[DAK_VM_MAX_REGIONS];
    dak_vm_mapping mappings[DAK_VM_MAX_MAPPINGS];
    uint64_t generation;
    uint32_t region_count;
    uint32_t mapping_count;
    uint32_t next_region_id;
    uint8_t initialized;
    uint8_t reserved[3];
} dak_vm_space;

dak_vm_status dak_vm_manager_init(
    dak_vm_manager *manager,
    const dak_vm_memory_ops *memory_ops
);

dak_vm_status dak_vm_space_init(
    dak_vm_space *space,
    dak_vm_manager *manager,
    const dak_vm_space_ops *space_ops,
    uint64_t generation
);

dak_vm_status dak_vm_space_add_region(
    dak_vm_space *space,
    uint64_t start,
    uint64_t end,
    uint32_t protection,
    uint32_t type,
    uint32_t *region_id
);

dak_vm_status dak_vm_space_remove_region(
    dak_vm_space *space,
    uint32_t region_id
);

/*
 * Handles a hardware-style x86 page-fault error code.
 * Non-present faults allocate zero-filled pages on first access.
 * Present+write faults are accepted only for manager-created COW mappings.
 */
dak_vm_status dak_vm_resolve_page_fault(
    dak_vm_space *space,
    uint64_t fault_address,
    uint64_t error_code
);

/*
 * Clones region and resident-page metadata. Private writable pages become
 * read-only COW mappings in both spaces; shared regions remain shared.
 * The operation rolls back all page-table and reference-count changes on error.
 */
dak_vm_status dak_vm_space_clone_cow(
    dak_vm_space *parent,
    dak_vm_space *child
);

dak_vm_status dak_vm_space_destroy(dak_vm_space *space);

dak_vm_status dak_vm_manager_get_stats(
    dak_vm_manager *manager,
    dak_vm_stats *stats
);

const char *dak_vm_status_name(dak_vm_status status);

#ifdef __cplusplus
}
#endif

#endif
