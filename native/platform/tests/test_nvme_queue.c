#include "duck/nvme_queue.h"

#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

static duck_nvme_command read_command(uint16_t id, uint64_t lba)
{
    duck_nvme_command command;
    (void)memset(&command, 0, sizeof(command));
    command.command_id = id;
    command.opcode = DUCK_NVME_OPCODE_READ;
    command.namespace_id = 1u;
    command.starting_lba = lba;
    command.block_count = 2u;
    command.data_bytes = 1024u;
    command.data_physical = UINT64_C(0x200000);
    return command;
}

static int test_basic_round_trip(void)
{
    duck_nvme_queue queue;
    duck_nvme_command submitted;
    duck_nvme_completion completion;
    uint64_t sequence = 0u;
    uint64_t submitted_sequence = 0u;

    CHECK(duck_nvme_queue_init(&queue, 8u, 1u, 512u, 4096u) == DUCK_NVME_OK);
    CHECK(duck_nvme_queue_submit(&queue, &(duck_nvme_command){0}, &sequence) ==
          DUCK_NVME_INVALID_COMMAND);
    submitted = read_command(7u, 12u);
    CHECK(duck_nvme_queue_submit(&queue, &submitted, &sequence) == DUCK_NVME_OK);
    CHECK(sequence == 1u);
    CHECK(duck_nvme_queue_take_submission(&queue, &submitted, &submitted_sequence) ==
          DUCK_NVME_OK);
    CHECK(submitted.command_id == 7u);
    CHECK(submitted_sequence == sequence);
    CHECK(duck_nvme_queue_complete(&queue, 7u, 0u, 0x1234u) == DUCK_NVME_OK);
    CHECK(duck_nvme_queue_complete(&queue, 7u, 0u, 0u) == DUCK_NVME_STALE_COMMAND_ID);
    CHECK(duck_nvme_queue_take_completion(&queue, &completion) == DUCK_NVME_OK);
    CHECK(completion.command_id == 7u);
    CHECK(completion.sequence == sequence);
    CHECK(completion.result == 0x1234u);
    CHECK(duck_nvme_queue_pending_count(&queue) == 0u);
    CHECK(duck_nvme_queue_take_completion(&queue, &completion) == DUCK_NVME_QUEUE_EMPTY);
    return 0;
}

static int test_admission_and_bounds(void)
{
    duck_nvme_queue queue;
    duck_nvme_command command;
    uint64_t sequence = 0u;

    CHECK(duck_nvme_queue_init(&queue, 4u, 1u, 512u, 1024u) == DUCK_NVME_OK);
    command = read_command(1u, 1023u);
    CHECK(duck_nvme_queue_submit(&queue, &command, &sequence) == DUCK_NVME_RANGE_ERROR);

    command = read_command(2u, 0u);
    command.data_physical += 1u;
    CHECK(duck_nvme_queue_submit(&queue, &command, &sequence) == DUCK_NVME_ALIGNMENT_ERROR);

    command = read_command(3u, 0u);
    command.block_count = 0u;
    CHECK(duck_nvme_queue_submit(&queue, &command, &sequence) == DUCK_NVME_ALIGNMENT_ERROR);

    command = read_command(4u, 0u);
    command.block_count = 3u;
    command.data_bytes = 1536u;
    CHECK(duck_nvme_queue_submit(&queue, &command, &sequence) == DUCK_NVME_OK);
    CHECK(duck_nvme_queue_submit(&queue, &command, &sequence) ==
          DUCK_NVME_DUPLICATE_COMMAND_ID);
    return 0;
}

static int test_capacity_and_wraparound(void)
{
    duck_nvme_queue queue;
    duck_nvme_command command;
    duck_nvme_command taken;
    duck_nvme_completion completion;
    uint64_t sequence = 0u;
    uint64_t taken_sequence = 0u;
    uint16_t id;

    CHECK(duck_nvme_queue_init(&queue, 2u, 1u, 512u, 100u) == DUCK_NVME_OK);
    for (id = 1u; id <= 2u; ++id) {
        command = read_command(id, (uint64_t)id);
        CHECK(duck_nvme_queue_submit(&queue, &command, &sequence) == DUCK_NVME_OK);
    }
    command = read_command(3u, 3u);
    CHECK(duck_nvme_queue_submit(&queue, &command, &sequence) == DUCK_NVME_QUEUE_FULL);

    for (id = 1u; id <= 2u; ++id) {
        CHECK(duck_nvme_queue_take_submission(&queue, &taken, &taken_sequence) ==
              DUCK_NVME_OK);
        CHECK(taken.command_id == id);
        CHECK(duck_nvme_queue_complete(&queue, id, 0u, 0u) == DUCK_NVME_OK);
        CHECK(duck_nvme_queue_take_completion(&queue, &completion) == DUCK_NVME_OK);
        CHECK(completion.command_id == id);
    }

    command = read_command(3u, 3u);
    CHECK(duck_nvme_queue_submit(&queue, &command, &sequence) == DUCK_NVME_OK);
    CHECK(duck_nvme_queue_pending_count(&queue) == 1u);
    return 0;
}

int main(void)
{
    CHECK(test_basic_round_trip() == 0);
    CHECK(test_admission_and_bounds() == 0);
    CHECK(test_capacity_and_wraparound() == 0);
    (void)puts("Duck NVMe queue contracts: PASS");
    return 0;
}
