#include "duck_nvme.h"

#include <stddef.h>

_Static_assert(sizeof(duck_nvme_command) == DUCK_NVME_SQ_ENTRY_BYTES, "NVMe command must be 64 bytes");
_Static_assert(sizeof(duck_nvme_completion) == DUCK_NVME_CQ_ENTRY_BYTES, "NVMe completion must be 16 bytes");

static int is_power_of_two_u16(uint16_t value)
{
    return value != 0u && (value & (uint16_t)(value - 1u)) == 0u;
}

static void copy_bytes(void *destination, const void *source, size_t length)
{
    uint8_t *out = (uint8_t *)destination;
    const uint8_t *in = (const uint8_t *)source;
    size_t index;
    for (index = 0u; index < length; ++index) out[index] = in[index];
}

duck_nvme_status duck_nvme_queue_init(
    duck_nvme_queue *queue, duck_nvme_command *submission,
    volatile duck_nvme_completion *completion, uint16_t depth
)
{
    uint16_t index;
    if (queue == NULL || submission == NULL || completion == NULL ||
        depth < 2u || depth > DUCK_NVME_MAX_DEPTH || !is_power_of_two_u16(depth) ||
        ((uintptr_t)submission & (uintptr_t)63u) != 0u ||
        ((uintptr_t)completion & (uintptr_t)15u) != 0u)
        return DUCK_NVME_INVALID_ARGUMENT;
    queue->submission = submission;
    queue->completion = completion;
    queue->depth = depth;
    queue->submission_tail = 0u;
    queue->completion_head = 0u;
    queue->outstanding = 0u;
    queue->next_command_id = 1u;
    queue->completion_phase = 1u;
    queue->initialized = 1u;
    for (index = 0u; index < depth; ++index) {
        copy_bytes(&submission[index], &(duck_nvme_command){{0u}}, sizeof(submission[index]));
        completion[index].status = 0u;
    }
    return DUCK_NVME_OK;
}

duck_nvme_status duck_nvme_submit(
    duck_nvme_queue *queue, const duck_nvme_command *command, uint16_t *command_id
)
{
    duck_nvme_command local;
    if (command_id != NULL) *command_id = 0u;
    if (queue == NULL || command == NULL || command_id == NULL || queue->initialized == 0u)
        return DUCK_NVME_INVALID_ARGUMENT;
    if (queue->outstanding >= queue->depth - 1u) return DUCK_NVME_QUEUE_FULL;
    local = *command;
    local.cdw[0] = (local.cdw[0] & UINT32_C(0x0000ffff)) | ((uint32_t)queue->next_command_id << 16u);
    copy_bytes(&queue->submission[queue->submission_tail], &local, sizeof(local));
    *command_id = queue->next_command_id++;
    if (queue->next_command_id == 0u) queue->next_command_id = 1u;
    queue->submission_tail = (uint16_t)((queue->submission_tail + 1u) % queue->depth);
    ++queue->outstanding;
    return DUCK_NVME_OK;
}

duck_nvme_status duck_nvme_poll_completion(
    duck_nvme_queue *queue, duck_nvme_completion *completion
)
{
    duck_nvme_completion value;
    uint16_t status;
    if (queue == NULL || completion == NULL || queue->initialized == 0u)
        return DUCK_NVME_INVALID_ARGUMENT;
    status = queue->completion[queue->completion_head].status;
    if ((status & 1u) != queue->completion_phase) return DUCK_NVME_COMPLETION_EMPTY;
    value.result = queue->completion[queue->completion_head].result;
    value.reserved = queue->completion[queue->completion_head].reserved;
    value.submission_head = queue->completion[queue->completion_head].submission_head;
    value.submission_queue_id = queue->completion[queue->completion_head].submission_queue_id;
    value.command_id = queue->completion[queue->completion_head].command_id;
    value.status = status;
    if (value.command_id == 0u || queue->outstanding == 0u ||
        value.submission_head >= queue->depth) return DUCK_NVME_BAD_COMPLETION;
    *completion = value;
    --queue->outstanding;
    ++queue->completion_head;
    if (queue->completion_head == queue->depth) {
        queue->completion_head = 0u;
        queue->completion_phase ^= 1u;
    }
    return DUCK_NVME_OK;
}

duck_nvme_status duck_nvme_build_prp(
    uint64_t physical_start, uint64_t length,
    const uint64_t *continuation_pages, size_t continuation_count,
    uint64_t *prp_list, size_t prp_list_capacity,
    uint64_t prp_list_device_address, duck_nvme_prp *out
)
{
    uint64_t offset, first_span, remaining;
    size_t index;
    if (out != NULL) {
        out->prp1 = 0u;
        out->prp2 = 0u;
        out->list_entries = 0u;
    }
    if (out == NULL || physical_start == 0u || length == 0u ||
        (continuation_count != 0u && continuation_pages == NULL))
        return DUCK_NVME_PRP_INVALID;
    offset = physical_start & (DUCK_NVME_PAGE_SIZE - 1u);
    first_span = DUCK_NVME_PAGE_SIZE - offset;
    if (physical_start > UINT64_MAX - (length - 1u)) return DUCK_NVME_PRP_INVALID;
    out->prp1 = physical_start;
    if (length <= first_span) return DUCK_NVME_OK;
    remaining = length - first_span;
    if (continuation_count == 0u) return DUCK_NVME_PRP_INVALID;
    for (index = 0u; index < continuation_count; ++index) {
        if (continuation_pages[index] == 0u ||
            (continuation_pages[index] & (DUCK_NVME_PAGE_SIZE - 1u)) != 0u)
            return DUCK_NVME_PRP_INVALID;
    }
    if (remaining <= DUCK_NVME_PAGE_SIZE) {
        if (continuation_count != 1u) return DUCK_NVME_PRP_INVALID;
        out->prp2 = continuation_pages[0];
        return DUCK_NVME_OK;
    }
    {
        const uint64_t required_pages =
            remaining / DUCK_NVME_PAGE_SIZE +
            ((remaining % DUCK_NVME_PAGE_SIZE) != 0u ? 1u : 0u);
        if (required_pages > (uint64_t)continuation_count)
            return DUCK_NVME_PRP_INVALID;
        if (prp_list == NULL || prp_list_device_address == 0u ||
            (prp_list_device_address & (DUCK_NVME_PAGE_SIZE - 1u)) != 0u ||
            prp_list_capacity < (size_t)required_pages ||
            required_pages > DUCK_NVME_PAGE_SIZE / sizeof(uint64_t))
            return DUCK_NVME_PRP_CAPACITY;
        for (index = 0u; index < (size_t)required_pages; ++index)
            prp_list[index] = continuation_pages[index];
        out->prp2 = prp_list_device_address;
        out->list_entries = (uint32_t)required_pages;
    }
    return DUCK_NVME_OK;
}
