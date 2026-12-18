#ifndef POTREBY_REPLAY_H
#define POTREBY_REPLAY_H

#include <stddef.h>
#include <stdint.h>

#include "potreby/combat.h"

#ifdef __cplusplus
extern "C" {
#endif

#define POTREBY_REPLAY_MAGIC UINT32_C(0x50524C59)
#define POTREBY_REPLAY_VERSION 1U
#define POTREBY_REPLAY_HEADER_BYTES 60U
#define POTREBY_REPLAY_EVENT_BYTES 24U
#define POTREBY_REPLAY_TRAILER_BYTES 4U
#define POTREBY_REPLAY_FIGHTER_ID_CAPACITY 16U
#define POTREBY_REPLAY_NO_PLAYER UINT16_MAX

typedef enum PotrebyReplayStatus {
    POTREBY_REPLAY_OK = 0,
    POTREBY_REPLAY_COMPLETE,
    POTREBY_REPLAY_INVALID_ARGUMENT,
    POTREBY_REPLAY_CAPACITY,
    POTREBY_REPLAY_BUFFER_TOO_SMALL,
    POTREBY_REPLAY_CORRUPT,
    POTREBY_REPLAY_UNSUPPORTED_VERSION,
    POTREBY_REPLAY_DIVERGED,
    POTREBY_REPLAY_MATCH_FINISHED
} PotrebyReplayStatus;

typedef enum PotrebyReplayEventKind {
    POTREBY_REPLAY_EVENT_INPUT = 1,
    POTREBY_REPLAY_EVENT_STEP = 2,
    POTREBY_REPLAY_EVENT_ROUND_TRANSITION = 3
} PotrebyReplayEventKind;

typedef struct PotrebyReplayEvent {
    uint32_t kind;
    uint16_t player_index;
    uint16_t buttons;
    uint64_t sequence;
    uint64_t state_digest;
} PotrebyReplayEvent;

typedef struct PotrebyReplay {
    uint32_t magic;
    uint16_t version;
    uint16_t arena_width_px;
    uint16_t round_seconds;
    uint16_t reserved;
    uint64_t seed;
    char fighter_ids[POTREBY_FIGHTER_COUNT][POTREBY_REPLAY_FIGHTER_ID_CAPACITY];
    PotrebyReplayEvent *events;
    uint32_t event_count;
    uint32_t event_capacity;
    uint64_t last_input_sequence[POTREBY_FIGHTER_COUNT];
    uint64_t last_step_index;
    uint16_t last_round_index;
} PotrebyReplay;

typedef struct PotrebyReplayPlayback {
    uint32_t cursor;
} PotrebyReplayPlayback;

PotrebyReplayStatus potreby_replay_init(
    PotrebyReplay *replay,
    PotrebyReplayEvent *event_storage,
    uint32_t event_capacity,
    const PotrebyMatch *initial_match
);
PotrebyReplayStatus potreby_replay_record_input(
    PotrebyReplay *replay,
    uint8_t player_index,
    uint64_t sequence,
    uint16_t buttons
);
PotrebyReplayStatus potreby_replay_record_step(PotrebyReplay *replay, const PotrebyMatch *match);
PotrebyReplayStatus potreby_replay_record_round_transition(PotrebyReplay *replay, const PotrebyMatch *match);
size_t potreby_replay_encoded_size(const PotrebyReplay *replay);
PotrebyReplayStatus potreby_replay_encode(
    const PotrebyReplay *replay,
    uint8_t *destination,
    size_t destination_capacity,
    size_t *bytes_written_out
);
PotrebyReplayStatus potreby_replay_decode(
    const uint8_t *source,
    size_t source_size,
    PotrebyReplay *replay_out,
    PotrebyReplayEvent *event_storage,
    uint32_t event_capacity
);
PotrebyReplayStatus potreby_replay_playback_start(
    const PotrebyReplay *replay,
    PotrebyMatch *match_out,
    PotrebyReplayPlayback *playback_out
);
PotrebyReplayStatus potreby_replay_playback_step(
    const PotrebyReplay *replay,
    PotrebyReplayPlayback *playback,
    PotrebyMatch *match
);
const char *potreby_replay_status_name(PotrebyReplayStatus status);

#ifdef __cplusplus
}
#endif

#endif
