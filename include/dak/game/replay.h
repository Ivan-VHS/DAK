#ifndef DAK_GAME_REPLAY_H
#define DAK_GAME_REPLAY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_REPLAY_ABI_VERSION 1u
#define DAK_GAME_REPLAY_MAX_PAYLOAD 32u

typedef enum {
    DAK_GAME_REPLAY_OK = 0,
    DAK_GAME_REPLAY_INVALID_ARGUMENT = 1,
    DAK_GAME_REPLAY_CAPACITY_EXCEEDED = 2,
    DAK_GAME_REPLAY_SEQUENCE_ERROR = 3,
    DAK_GAME_REPLAY_TICK_REGRESSION = 4,
    DAK_GAME_REPLAY_CHECKSUM_MISMATCH = 5,
    DAK_GAME_REPLAY_CALLBACK_FAILED = 6
} DakGameReplayStatus;

typedef struct {
    uint64_t sequence;
    uint64_t tick_index;
    uint32_t command_code;
    uint32_t payload_size;
    uint64_t entity_id;
    uint32_t entity_generation;
    uint8_t payload[DAK_GAME_REPLAY_MAX_PAYLOAD];
    uint64_t checksum;
} DakGameReplayRecord;

typedef struct {
    DakGameReplayRecord *records;
    size_t capacity;
    size_t count;
    uint64_t last_sequence;
    uint64_t last_tick_index;
    uint32_t initialized;
    uint32_t reserved;
} DakGameReplayJournal;

typedef int (*DakGameReplayApplyFn)(
    void *user_data,
    const DakGameReplayRecord *record
);

typedef struct {
    size_t validated_records;
    size_t applied_records;
    uint64_t final_sequence;
    uint64_t final_tick_index;
} DakGameReplayReport;

DakGameReplayStatus dak_game_replay_journal_init(
    DakGameReplayJournal *journal,
    DakGameReplayRecord *records,
    size_t capacity
);
DakGameReplayStatus dak_game_replay_append(
    DakGameReplayJournal *journal,
    uint64_t sequence,
    uint64_t tick_index,
    uint32_t command_code,
    uint64_t entity_id,
    uint32_t entity_generation,
    const uint8_t *payload,
    uint32_t payload_size
);
DakGameReplayStatus dak_game_replay_validate(
    const DakGameReplayJournal *journal,
    DakGameReplayReport *report_out
);
DakGameReplayStatus dak_game_replay_apply(
    const DakGameReplayJournal *journal,
    DakGameReplayApplyFn apply,
    void *user_data,
    DakGameReplayReport *report_out
);
const char *dak_game_replay_status_name(DakGameReplayStatus status);

#ifdef __cplusplus
}
#endif

#endif
