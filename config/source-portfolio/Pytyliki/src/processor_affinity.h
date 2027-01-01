#ifndef PYTYLIKI_PROCESSOR_AFFINITY_H
#define PYTYLIKI_PROCESSOR_AFFINITY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_TR_AFFINITY_TOKEN_BYTES 256u
typedef union {
    void *pointer_alignment;
    uint64_t integer_alignment;
    long double floating_alignment;
    unsigned char bytes[PL_TR_AFFINITY_TOKEN_BYTES];
} pl_tr_affinity_storage;
typedef struct {
    uint32_t magic;
    uint32_t platform;
    uint32_t active;
    pl_tr_affinity_storage storage;
} pl_tr_affinity_lease;

#define PL_TR_AFFINITY_MAX_PROCESSORS 64u
typedef struct {
    uint32_t processor_group_count;
    uint32_t current_group;
    uint32_t processor_count;
    uint32_t logical_processors[PL_TR_AFFINITY_MAX_PROCESSORS];
} pl_tr_affinity_info;

/* Read only the calling thread's effective OS-permitted processor set. */
int pl_tr_affinity_query_current(pl_tr_affinity_info *out);

/* Initialize before the first apply; restore is performed by the same thread. */
void pl_tr_affinity_lease_init(pl_tr_affinity_lease *lease);

/* These APIs affect only the calling thread, never the system-wide CPU set. */
int pl_tr_affinity_preview(uint32_t processor_group,
                           uint32_t logical_processor);
int pl_tr_affinity_apply_current(uint32_t processor_group,
                                 uint32_t logical_processor,
                                 pl_tr_affinity_lease *lease);
int pl_tr_affinity_restore_current(pl_tr_affinity_lease *lease);

#ifdef __cplusplus
}
#endif
#endif
