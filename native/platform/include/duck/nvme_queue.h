#ifndef DUCK_NVME_QUEUE_H
#define DUCK_NVME_QUEUE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_NVME_QUEUE_MAX_DEPTH 256u
#define DUCK_NVME_MIN_QUEUE_DEPTH 2u
#define DUCK_NVME_MAX_TRANSFER_BYTES (1024u * 1024u)
#define DUCK_NVME_IDENTIFY_BYTES 4096u

#define DUCK_NVME_OPCODE_FLUSH 0x00u
#define DUCK_NVME_OPCODE_WRITE 0x01u
#define DUCK_NVME_OPCODE_READ  0x02u
#define DUCK_NVME_OPCODE_IDENTIFY 0x06u

typedef enum duck_nvme_status {
    DUCK_NVME_OK = 0,
    DUCK_NVME_INVALID_ARGUMENT = -1,
    DUCK_NVME_NOT_INITIALIZED = -2,
    DUCK_NVME_QUEUE_FULL = -3,
    DUCK_NVME_QUEUE_EMPTY = -4,
    DUCK_NVME_DUPLICATE_COMMAND_ID = -5,
    DUCK_NVME_STALE_COMMAND_ID = -6,
    DUCK_NVME_INVALID_COMMAND = -7,
    DUCK_NVME_RANGE_ERROR = -8,
    DUCK_NVME_ALIGNMENT_ERROR = -9,
    DUCK_NVME_COMPLETION_FULL = -10
} duck_nvme_status;

typedef struct duck_nvme_command {
    uint16_t command_id;
    uint8_t opcode;
    uint8_t flags;
    uint32_t namespace_id;
    uint64_t starting_lba;
    uint32_t block_count;
    uint32_t data_bytes;
    uint64_t data_physical;
    uint64_t metadata_physical;
} duck_nvme_command;

typedef struct duck_nvme_completion {
    uint16_t command_id;
    uint16_t status;
    uint32_t result;
    uint64_t sequence;
} duck_nvme_completion;

typedef struct duck_nvme_pending {
    uint64_t sequence;
    uint16_t command_id;
    uint8_t active;
    uint8_t submitted;
    uint8_t completed;
} duck_nvme_pending;

/*
 * The queue owns bounded software rings and command-ID lifetime. Hardware
 * integration supplies DMA-coherent doorbell/ring memory and calls the
 * submit/dequeue/complete API under the controller's queue lock.
 * This core never maps DMA addresses or touches PCI BARs by itself.
 */
typedef struct duck_nvme_queue {
    duck_nvme_command submissions[DUCK_NVME_QUEUE_MAX_DEPTH];
    duck_nvme_completion completions[DUCK_NVME_QUEUE_MAX_DEPTH];
    duck_nvme_pending pending[DUCK_NVME_QUEUE_MAX_DEPTH];
    uint64_t namespace_blocks;
    uint64_t next_sequence;
    uint32_t namespace_id;
    uint32_t block_size;
    uint16_t depth;
    uint16_t submission_head;
    uint16_t submission_tail;
    uint16_t submission_count;
    uint16_t completion_head;
    uint16_t completion_tail;
    uint16_t completion_count;
    uint16_t pending_count;
    uint8_t initialized;
} duck_nvme_queue;

duck_nvme_status duck_nvme_queue_init(
    duck_nvme_queue *queue,
    uint16_t depth,
    uint32_t namespace_id,
    uint32_t block_size,
    uint64_t namespace_blocks
);

duck_nvme_status duck_nvme_queue_submit(
    duck_nvme_queue *queue,
    const duck_nvme_command *command,
    uint64_t *out_sequence
);

/* Driver-side operation: dequeue a command for hardware submission. */
duck_nvme_status duck_nvme_queue_take_submission(
    duck_nvme_queue *queue,
    duck_nvme_command *out_command,
    uint64_t *out_sequence
);

/* Driver-side operation: publish one hardware completion by command ID. */
duck_nvme_status duck_nvme_queue_complete(
    duck_nvme_queue *queue,
    uint16_t command_id,
    uint16_t status,
    uint32_t result
);

/* Service-side operation: consume a completion and release its command ID. */
duck_nvme_status duck_nvme_queue_take_completion(
    duck_nvme_queue *queue,
    duck_nvme_completion *out_completion
);

uint16_t duck_nvme_queue_pending_count(const duck_nvme_queue *queue);
const char *duck_nvme_status_name(duck_nvme_status status);

#ifdef __cplusplus
}
#endif

#endif
