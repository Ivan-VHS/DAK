#include "duck/nvme_queue.h"

#include <string.h>

static int power_of_two(uint16_t value)
{
    return value >= DUCK_NVME_MIN_QUEUE_DEPTH &&
        value <= DUCK_NVME_QUEUE_MAX_DEPTH &&
        (value & (uint16_t)(value - 1u)) == 0u;
}

static uint16_t next_index(uint16_t value, uint16_t depth)
{
    return (uint16_t)((value + 1u) & (uint16_t)(depth - 1u));
}

static duck_nvme_pending *find_pending(duck_nvme_queue *queue, uint16_t id)
{
    uint16_t index;

    for (index = 0u; index < queue->depth; ++index) {
        if (queue->pending[index].active != 0u &&
            queue->pending[index].command_id == id) {
            return &queue->pending[index];
        }
    }
    return NULL;
}

static duck_nvme_pending *free_pending(duck_nvme_queue *queue)
{
    uint16_t index;

    for (index = 0u; index < queue->depth; ++index) {
        if (queue->pending[index].active == 0u) {
            return &queue->pending[index];
        }
    }
    return NULL;
}

static duck_nvme_status validate_command(
    const duck_nvme_queue *queue,
    const duck_nvme_command *command
)
{
    uint64_t byte_count;
    uint64_t lba_end;

    if (command->command_id == 0u || command->flags != 0u) {
        return DUCK_NVME_INVALID_COMMAND;
    }
    if (command->opcode == DUCK_NVME_OPCODE_IDENTIFY) {
        if (command->namespace_id != 0u || command->starting_lba != 0u ||
            command->block_count != 0u ||
            command->data_bytes != DUCK_NVME_IDENTIFY_BYTES ||
            command->data_physical == 0u ||
            (command->data_physical & UINT64_C(0xfff)) != 0u ||
            command->metadata_physical != 0u) {
            return DUCK_NVME_INVALID_COMMAND;
        }
        return DUCK_NVME_OK;
    }
    if (command->namespace_id != queue->namespace_id) {
        return DUCK_NVME_INVALID_COMMAND;
    }
    if (command->opcode == DUCK_NVME_OPCODE_FLUSH) {
        if (command->starting_lba != 0u || command->block_count != 0u ||
            command->data_bytes != 0u || command->data_physical != 0u ||
            command->metadata_physical != 0u) {
            return DUCK_NVME_INVALID_COMMAND;
        }
        return DUCK_NVME_OK;
    }
    if (command->opcode != DUCK_NVME_OPCODE_READ &&
        command->opcode != DUCK_NVME_OPCODE_WRITE) {
        return DUCK_NVME_INVALID_COMMAND;
    }
    if (command->block_count == 0u || command->metadata_physical != 0u ||
        command->data_physical == 0u ||
        (command->data_physical & UINT64_C(0xfff)) != 0u) {
        return DUCK_NVME_ALIGNMENT_ERROR;
    }
    if ((uint64_t)command->block_count >
        UINT64_MAX / (uint64_t)queue->block_size) {
        return DUCK_NVME_RANGE_ERROR;
    }
    byte_count = (uint64_t)command->block_count * queue->block_size;
    if (byte_count > DUCK_NVME_MAX_TRANSFER_BYTES ||
        byte_count != command->data_bytes) {
        return DUCK_NVME_RANGE_ERROR;
    }
    if (command->starting_lba > UINT64_MAX - command->block_count) {
        return DUCK_NVME_RANGE_ERROR;
    }
    lba_end = command->starting_lba + command->block_count;
    if (lba_end > queue->namespace_blocks) {
        return DUCK_NVME_RANGE_ERROR;
    }
    if (command->data_physical > UINT64_MAX - byte_count) {
        return DUCK_NVME_RANGE_ERROR;
    }
    return DUCK_NVME_OK;
}

duck_nvme_status duck_nvme_queue_init(
    duck_nvme_queue *queue,
    uint16_t depth,
    uint32_t namespace_id,
    uint32_t block_size,
    uint64_t namespace_blocks
)
{
    if (queue == NULL) {
        return DUCK_NVME_INVALID_ARGUMENT;
    }
    if (!power_of_two(depth) || block_size < 512u ||
        block_size > 4096u || (block_size & (block_size - 1u)) != 0u ||
        namespace_id == 0u || namespace_blocks == 0u) {
        return DUCK_NVME_INVALID_ARGUMENT;
    }

    (void)memset(queue, 0, sizeof(*queue));
    queue->namespace_id = namespace_id;
    queue->block_size = block_size;
    queue->namespace_blocks = namespace_blocks;
    queue->depth = depth;
    queue->next_sequence = 1u;
    queue->initialized = 1u;
    return DUCK_NVME_OK;
}

duck_nvme_status duck_nvme_queue_submit(
    duck_nvme_queue *queue,
    const duck_nvme_command *command,
    uint64_t *out_sequence
)
{
    duck_nvme_pending *pending;
    duck_nvme_status status;

    if (queue == NULL || command == NULL || out_sequence == NULL) {
        return DUCK_NVME_INVALID_ARGUMENT;
    }
    if (queue->initialized == 0u) {
        return DUCK_NVME_NOT_INITIALIZED;
    }
    if (queue->submission_count >= queue->depth ||
        queue->pending_count >= queue->depth) {
        return DUCK_NVME_QUEUE_FULL;
    }
    if (find_pending(queue, command->command_id) != NULL) {
        return DUCK_NVME_DUPLICATE_COMMAND_ID;
    }
    status = validate_command(queue, command);
    if (status != DUCK_NVME_OK) {
        return status;
    }
    pending = free_pending(queue);
    if (pending == NULL) {
        return DUCK_NVME_QUEUE_FULL;
    }
    if (queue->next_sequence == UINT64_MAX) {
        return DUCK_NVME_RANGE_ERROR;
    }

    queue->submissions[queue->submission_tail] = *command;
    queue->submission_tail = next_index(queue->submission_tail, queue->depth);
    ++queue->submission_count;

    pending->sequence = queue->next_sequence;
    pending->command_id = command->command_id;
    pending->active = 1u;
    pending->completed = 0u;
    ++queue->pending_count;

    *out_sequence = queue->next_sequence;
    ++queue->next_sequence;
    return DUCK_NVME_OK;
}

duck_nvme_status duck_nvme_queue_take_submission(
    duck_nvme_queue *queue,
    duck_nvme_command *out_command,
    uint64_t *out_sequence
)
{
    duck_nvme_pending *pending;
    const duck_nvme_command *command;

    if (queue == NULL || out_command == NULL || out_sequence == NULL) {
        return DUCK_NVME_INVALID_ARGUMENT;
    }
    if (queue->initialized == 0u) {
        return DUCK_NVME_NOT_INITIALIZED;
    }
    if (queue->submission_count == 0u) {
        return DUCK_NVME_QUEUE_EMPTY;
    }

    command = &queue->submissions[queue->submission_head];
    pending = find_pending(queue, command->command_id);
    if (pending == NULL) {
        return DUCK_NVME_STALE_COMMAND_ID;
    }
    *out_command = *command;
    *out_sequence = pending->sequence;
    pending->submitted = 1u;
    queue->submission_head = next_index(queue->submission_head, queue->depth);
    --queue->submission_count;
    return DUCK_NVME_OK;
}

duck_nvme_status duck_nvme_queue_complete(
    duck_nvme_queue *queue,
    uint16_t command_id,
    uint16_t status,
    uint32_t result
)
{
    duck_nvme_pending *pending;
    duck_nvme_completion *completion;

    if (queue == NULL || command_id == 0u) {
        return DUCK_NVME_INVALID_ARGUMENT;
    }
    if (queue->initialized == 0u) {
        return DUCK_NVME_NOT_INITIALIZED;
    }
    pending = find_pending(queue, command_id);
    if (pending == NULL || pending->submitted == 0u || pending->completed != 0u) {
        return DUCK_NVME_STALE_COMMAND_ID;
    }
    if (queue->completion_count >= queue->depth) {
        return DUCK_NVME_COMPLETION_FULL;
    }

    completion = &queue->completions[queue->completion_tail];
    completion->command_id = command_id;
    completion->status = status;
    completion->result = result;
    completion->sequence = pending->sequence;
    queue->completion_tail = next_index(queue->completion_tail, queue->depth);
    ++queue->completion_count;
    pending->completed = 1u;
    return DUCK_NVME_OK;
}

duck_nvme_status duck_nvme_queue_take_completion(
    duck_nvme_queue *queue,
    duck_nvme_completion *out_completion
)
{
    duck_nvme_pending *pending;
    const duck_nvme_completion *completion;

    if (queue == NULL || out_completion == NULL) {
        return DUCK_NVME_INVALID_ARGUMENT;
    }
    if (queue->initialized == 0u) {
        return DUCK_NVME_NOT_INITIALIZED;
    }
    if (queue->completion_count == 0u) {
        return DUCK_NVME_QUEUE_EMPTY;
    }

    completion = &queue->completions[queue->completion_head];
    pending = find_pending(queue, completion->command_id);
    if (pending == NULL || pending->completed == 0u ||
        pending->sequence != completion->sequence) {
        return DUCK_NVME_STALE_COMMAND_ID;
    }

    *out_completion = *completion;
    queue->completion_head = next_index(queue->completion_head, queue->depth);
    --queue->completion_count;
    pending->active = 0u;
    pending->submitted = 0u;
    pending->completed = 0u;
    pending->sequence = 0u;
    pending->command_id = 0u;
    --queue->pending_count;
    return DUCK_NVME_OK;
}

uint16_t duck_nvme_queue_pending_count(const duck_nvme_queue *queue)
{
    if (queue == NULL || queue->initialized == 0u) {
        return 0u;
    }
    return queue->pending_count;
}

const char *duck_nvme_status_name(duck_nvme_status status)
{
    switch (status) {
        case DUCK_NVME_OK: return "ok";
        case DUCK_NVME_INVALID_ARGUMENT: return "invalid-argument";
        case DUCK_NVME_NOT_INITIALIZED: return "not-initialized";
        case DUCK_NVME_QUEUE_FULL: return "queue-full";
        case DUCK_NVME_QUEUE_EMPTY: return "queue-empty";
        case DUCK_NVME_DUPLICATE_COMMAND_ID: return "duplicate-command-id";
        case DUCK_NVME_STALE_COMMAND_ID: return "stale-command-id";
        case DUCK_NVME_INVALID_COMMAND: return "invalid-command";
        case DUCK_NVME_RANGE_ERROR: return "range-error";
        case DUCK_NVME_ALIGNMENT_ERROR: return "alignment-error";
        case DUCK_NVME_COMPLETION_FULL: return "completion-full";
        default: return "unknown-status";
    }
}
