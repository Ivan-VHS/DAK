#ifndef DUCK_NVME_H
#define DUCK_NVME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_NVME_MAX_DEPTH 1024u
#define DUCK_NVME_PAGE_SIZE UINT64_C(4096)
#define DUCK_NVME_SQ_ENTRY_BYTES 64u
#define DUCK_NVME_CQ_ENTRY_BYTES 16u

typedef struct duck_nvme_command {
    uint32_t cdw[16];
} duck_nvme_command;

typedef struct duck_nvme_completion {
    uint32_t result;
    uint32_t reserved;
    uint16_t submission_head;
    uint16_t submission_queue_id;
    uint16_t command_id;
    uint16_t status;
} duck_nvme_completion;

typedef struct duck_nvme_queue {
    duck_nvme_command *submission;
    volatile duck_nvme_completion *completion;
    uint16_t depth;
    uint16_t submission_tail;
    uint16_t completion_head;
    uint16_t outstanding;
    uint16_t next_command_id;
    uint8_t completion_phase;
    uint8_t initialized;
} duck_nvme_queue;

typedef enum duck_nvme_status {
    DUCK_NVME_OK = 0,
    DUCK_NVME_INVALID_ARGUMENT = 1,
    DUCK_NVME_QUEUE_FULL = 2,
    DUCK_NVME_COMPLETION_EMPTY = 3,
    DUCK_NVME_BAD_COMPLETION = 4,
    DUCK_NVME_PRP_INVALID = 5,
    DUCK_NVME_PRP_CAPACITY = 6
} duck_nvme_status;

typedef struct duck_nvme_prp {
    uint64_t prp1;
    uint64_t prp2;
    uint32_t list_entries;
} duck_nvme_prp;

duck_nvme_status duck_nvme_queue_init(
    duck_nvme_queue *queue, duck_nvme_command *submission,
    volatile duck_nvme_completion *completion, uint16_t depth
);
duck_nvme_status duck_nvme_submit(
    duck_nvme_queue *queue, const duck_nvme_command *command, uint16_t *command_id
);
duck_nvme_status duck_nvme_poll_completion(
    duck_nvme_queue *queue, duck_nvme_completion *completion
);
duck_nvme_status duck_nvme_build_prp(
    uint64_t physical_start, uint64_t length,
    const uint64_t *continuation_pages, size_t continuation_count,
    uint64_t *prp_list, size_t prp_list_capacity,
    uint64_t prp_list_device_address, duck_nvme_prp *out
);

#ifdef __cplusplus
}
#endif

#endif
