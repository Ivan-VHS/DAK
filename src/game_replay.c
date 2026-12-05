#include "dak/game/replay.h"

#include <string.h>

static uint64_t hash_byte(uint64_t hash, uint8_t value) {
    return (hash ^ (uint64_t)value) * UINT64_C(1099511628211);
}

static uint64_t hash_u32(uint64_t hash, uint32_t value) {
    unsigned shift;
    for (shift = 0u; shift < 32u; shift += 8u) {
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    }
    return hash;
}

static uint64_t hash_u64(uint64_t hash, uint64_t value) {
    unsigned shift;
    for (shift = 0u; shift < 64u; shift += 8u) {
        hash = hash_byte(hash, (uint8_t)(value >> shift));
    }
    return hash;
}

static uint64_t record_checksum(const DakGameReplayRecord *record) {
    uint64_t hash = UINT64_C(14695981039346656037);
    uint32_t index;
    hash = hash_u64(hash, record->sequence);
    hash = hash_u64(hash, record->tick_index);
    hash = hash_u32(hash, record->command_code);
    hash = hash_u32(hash, record->payload_size);
    hash = hash_u64(hash, record->entity_id);
    hash = hash_u32(hash, record->entity_generation);
    for (index = 0u; index < record->payload_size; ++index) {
        hash = hash_byte(hash, record->payload[index]);
    }
    return hash;
}

static int journal_valid(const DakGameReplayJournal *journal) {
    return journal != NULL && journal->initialized == 1u &&
           journal->records != NULL && journal->capacity > 0u &&
           journal->count <= journal->capacity;
}

DakGameReplayStatus dak_game_replay_journal_init(
    DakGameReplayJournal *journal,
    DakGameReplayRecord *records,
    size_t capacity
) {
    if (journal == NULL || records == NULL || capacity == 0u ||
        capacity > SIZE_MAX / sizeof(*records)) {
        return DAK_GAME_REPLAY_INVALID_ARGUMENT;
    }
    memset(records, 0, capacity * sizeof(*records));
    memset(journal, 0, sizeof(*journal));
    journal->records = records;
    journal->capacity = capacity;
    journal->initialized = 1u;
    return DAK_GAME_REPLAY_OK;
}

DakGameReplayStatus dak_game_replay_append(
    DakGameReplayJournal *journal,
    uint64_t sequence,
    uint64_t tick_index,
    uint32_t command_code,
    uint64_t entity_id,
    uint32_t entity_generation,
    const uint8_t *payload,
    uint32_t payload_size
) {
    DakGameReplayRecord record;
    if (!journal_valid(journal) || command_code == 0u ||
        payload_size > DAK_GAME_REPLAY_MAX_PAYLOAD ||
        (payload == NULL && payload_size != 0u) ||
        ((entity_id == 0u) != (entity_generation == 0u))) {
        return DAK_GAME_REPLAY_INVALID_ARGUMENT;
    }
    if (journal->count == journal->capacity) {
        return DAK_GAME_REPLAY_CAPACITY_EXCEEDED;
    }
    if (sequence == 0u || sequence != journal->last_sequence + 1u) {
        return DAK_GAME_REPLAY_SEQUENCE_ERROR;
    }
    if (journal->count != 0u && tick_index < journal->last_tick_index) {
        return DAK_GAME_REPLAY_TICK_REGRESSION;
    }

    memset(&record, 0, sizeof(record));
    record.sequence = sequence;
    record.tick_index = tick_index;
    record.command_code = command_code;
    record.payload_size = payload_size;
    record.entity_id = entity_id;
    record.entity_generation = entity_generation;
    if (payload_size != 0u) {
        memcpy(record.payload, payload, payload_size);
    }
    record.checksum = record_checksum(&record);
    journal->records[journal->count] = record;
    ++journal->count;
    journal->last_sequence = sequence;
    journal->last_tick_index = tick_index;
    return DAK_GAME_REPLAY_OK;
}

DakGameReplayStatus dak_game_replay_validate(
    const DakGameReplayJournal *journal,
    DakGameReplayReport *report_out
) {
    size_t index;
    uint64_t previous_sequence = 0u;
    uint64_t previous_tick = 0u;
    if (!journal_valid(journal) || report_out == NULL) {
        return DAK_GAME_REPLAY_INVALID_ARGUMENT;
    }
    memset(report_out, 0, sizeof(*report_out));
    for (index = 0u; index < journal->count; ++index) {
        const DakGameReplayRecord *record = &journal->records[index];
        if (previous_sequence == UINT64_MAX ||
            record->sequence != previous_sequence + 1u) {
            return DAK_GAME_REPLAY_SEQUENCE_ERROR;
        }
        if (index != 0u && record->tick_index < previous_tick) {
            return DAK_GAME_REPLAY_TICK_REGRESSION;
        }
        if (record->command_code == 0u ||
            record->payload_size > DAK_GAME_REPLAY_MAX_PAYLOAD ||
            ((record->entity_id == 0u) != (record->entity_generation == 0u)) ||
            record->checksum != record_checksum(record)) {
            return DAK_GAME_REPLAY_CHECKSUM_MISMATCH;
        }
        previous_sequence = record->sequence;
        previous_tick = record->tick_index;
        ++report_out->validated_records;
    }
    report_out->final_sequence = previous_sequence;
    report_out->final_tick_index = previous_tick;
    return DAK_GAME_REPLAY_OK;
}

DakGameReplayStatus dak_game_replay_apply(
    const DakGameReplayJournal *journal,
    DakGameReplayApplyFn apply,
    void *user_data,
    DakGameReplayReport *report_out
) {
    DakGameReplayStatus status;
    size_t index;
    if (apply == NULL || report_out == NULL) {
        return DAK_GAME_REPLAY_INVALID_ARGUMENT;
    }
    status = dak_game_replay_validate(journal, report_out);
    if (status != DAK_GAME_REPLAY_OK) {
        return status;
    }
    for (index = 0u; index < journal->count; ++index) {
        if (apply(user_data, &journal->records[index]) == 0) {
            return DAK_GAME_REPLAY_CALLBACK_FAILED;
        }
        ++report_out->applied_records;
    }
    return DAK_GAME_REPLAY_OK;
}

const char *dak_game_replay_status_name(DakGameReplayStatus status) {
    switch (status) {
    case DAK_GAME_REPLAY_OK: return "ok";
    case DAK_GAME_REPLAY_INVALID_ARGUMENT: return "invalid replay journal argument";
    case DAK_GAME_REPLAY_CAPACITY_EXCEEDED: return "replay journal capacity exceeded";
    case DAK_GAME_REPLAY_SEQUENCE_ERROR: return "replay sequence is not contiguous";
    case DAK_GAME_REPLAY_TICK_REGRESSION: return "replay tick regressed";
    case DAK_GAME_REPLAY_CHECKSUM_MISMATCH: return "replay record checksum mismatch";
    case DAK_GAME_REPLAY_CALLBACK_FAILED: return "replay apply callback failed";
    default: return "unknown replay status";
    }
}
