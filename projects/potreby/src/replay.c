#include "potreby/replay.h"

#include <string.h>

static const uint8_t replay_magic_bytes[8] = {'P', 'O', 'T', 'R', 'P', 'L', 'Y', '1'};
#define POTREBY_REPLAY_BUTTON_MASK UINT16_C(63)

static int match_compatible(const PotrebyReplay *replay, const PotrebyMatch *match) {
    return replay != NULL && match != NULL && match->magic == POTREBY_MATCH_MAGIC &&
        match->fighters[0].definition != NULL && match->fighters[1].definition != NULL &&
        replay->seed == match->seed &&
        replay->arena_width_px == match->arena_width_px &&
        replay->round_seconds == match->round_duration_frames / POTREBY_FRAME_RATE_HZ &&
        strcmp(replay->fighter_ids[0], match->fighters[0].definition->id) == 0 &&
        strcmp(replay->fighter_ids[1], match->fighters[1].definition->id) == 0;
}

/*
 * The selectable roster is the authority for replay eligibility. Keep this
 * lookup data-driven so adding a fighter cannot silently disable its replays.
 * The on-disk v1 header reserves a fixed 16-byte ID field.
 */
static int supported_fighter(const char *id) {
    const PotrebyFighterDefinition *fighter;
    if (id == NULL) return 0;
    fighter = potreby_fighter_find(id);
    return fighter != NULL &&
        strlen(fighter->id) < POTREBY_REPLAY_FIGHTER_ID_CAPACITY;
}

static uint32_t crc32_bytes(const uint8_t *bytes, size_t length) {
    uint32_t crc = UINT32_C(0xFFFFFFFF);
    for (size_t index = 0U; index < length; ++index) {
        crc ^= bytes[index];
        for (uint8_t bit = 0U; bit < 8U; ++bit) {
            const uint32_t mask = (uint32_t)(0U - (crc & 1U));
            crc = (crc >> 1U) ^ (UINT32_C(0xEDB88320) & mask);
        }
    }
    return ~crc;
}

static void write_u16(uint8_t *out, uint16_t value) {
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8U);
}
static void write_u32(uint8_t *out, uint32_t value) {
    for (uint32_t i = 0U; i < 4U; ++i) out[i] = (uint8_t)(value >> (i * 8U));
}
static void write_u64(uint8_t *out, uint64_t value) {
    for (uint32_t i = 0U; i < 8U; ++i) out[i] = (uint8_t)(value >> (i * 8U));
}
static uint16_t read_u16(const uint8_t *in) {
    return (uint16_t)((uint16_t)in[0] | ((uint16_t)in[1] << 8U));
}
static uint32_t read_u32(const uint8_t *in) {
    uint32_t value = 0U;
    for (uint32_t i = 0U; i < 4U; ++i) value |= (uint32_t)in[i] << (i * 8U);
    return value;
}
static uint64_t read_u64(const uint8_t *in) {
    uint64_t value = 0U;
    for (uint32_t i = 0U; i < 8U; ++i) value |= (uint64_t)in[i] << (i * 8U);
    return value;
}

static int event_valid(const PotrebyReplayEvent *event, uint64_t *last_input, uint64_t *last_step, uint16_t *last_round) {
    if (event->kind == POTREBY_REPLAY_EVENT_INPUT) {
        if (event->player_index >= POTREBY_FIGHTER_COUNT || event->sequence == 0U ||
            event->sequence <= last_input[event->player_index] ||
            (event->buttons & (uint16_t)~POTREBY_REPLAY_BUTTON_MASK) != 0U ||
            event->state_digest != 0U) return 0;
        last_input[event->player_index] = event->sequence;
        return 1;
    }
    if (event->kind == POTREBY_REPLAY_EVENT_STEP) {
        if (event->player_index != POTREBY_REPLAY_NO_PLAYER || event->buttons != 0U ||
            event->sequence <= *last_step) return 0;
        *last_step = event->sequence;
        return 1;
    }
    if (event->kind == POTREBY_REPLAY_EVENT_ROUND_TRANSITION) {
        if (event->player_index != POTREBY_REPLAY_NO_PLAYER || event->buttons != 0U ||
            event->sequence != (uint64_t)(*last_round + 1U) ||
            *last_round == UINT16_MAX) return 0;
        *last_round = (uint16_t)event->sequence;
        return 1;
    }
    return 0;
}

static int replay_valid(const PotrebyReplay *replay) {
    uint64_t last_input[POTREBY_FIGHTER_COUNT] = {0U, 0U};
    uint64_t last_step = 0U;
    uint16_t last_round = 1U;
    if (replay == NULL || replay->magic != POTREBY_REPLAY_MAGIC ||
        replay->version != POTREBY_REPLAY_VERSION ||
        replay->arena_width_px < POTREBY_MIN_ARENA_WIDTH_PX ||
        replay->arena_width_px > POTREBY_MAX_ARENA_WIDTH_PX ||
        replay->round_seconds == 0U || replay->round_seconds > POTREBY_MAX_ROUND_SECONDS ||
        replay->event_count > replay->event_capacity ||
        (replay->event_count > 0U && replay->events == NULL) ||
        memchr(replay->fighter_ids[0], '\0', POTREBY_REPLAY_FIGHTER_ID_CAPACITY) == NULL ||
        memchr(replay->fighter_ids[1], '\0', POTREBY_REPLAY_FIGHTER_ID_CAPACITY) == NULL ||
        !supported_fighter(replay->fighter_ids[0]) || !supported_fighter(replay->fighter_ids[1]) ||
        strcmp(replay->fighter_ids[0], replay->fighter_ids[1]) == 0) return 0;
    for (uint32_t i = 0U; i < replay->event_count; ++i) {
        if (!event_valid(&replay->events[i], last_input, &last_step, &last_round)) return 0;
    }
    return 1;
}

static void event_write(uint8_t *out, const PotrebyReplayEvent *event) {
    write_u32(out, event->kind);
    write_u16(out + 4U, event->player_index);
    write_u16(out + 6U, event->buttons);
    write_u64(out + 8U, event->sequence);
    write_u64(out + 16U, event->state_digest);
}
static void event_read(const uint8_t *in, PotrebyReplayEvent *event) {
    event->kind = read_u32(in);
    event->player_index = read_u16(in + 4U);
    event->buttons = read_u16(in + 6U);
    event->sequence = read_u64(in + 8U);
    event->state_digest = read_u64(in + 16U);
}

PotrebyReplayStatus potreby_replay_init(
    PotrebyReplay *replay,
    PotrebyReplayEvent *event_storage,
    uint32_t event_capacity,
    const PotrebyMatch *initial_match
) {
    if (replay == NULL || event_storage == NULL || event_capacity == 0U ||
        initial_match == NULL || initial_match->magic != POTREBY_MATCH_MAGIC ||
        initial_match->frame_index != 0U || initial_match->step_index != 0U ||
        initial_match->round_index != 1U ||
        initial_match->fighters[0].definition == NULL ||
        initial_match->fighters[1].definition == NULL ||
        initial_match->fighters[0].definition->id == NULL ||
        initial_match->fighters[1].definition->id == NULL ||
        initial_match->fighters[0].definition == initial_match->fighters[1].definition) {
        return POTREBY_REPLAY_INVALID_ARGUMENT;
    }
    if (!supported_fighter(initial_match->fighters[0].definition->id) ||
        !supported_fighter(initial_match->fighters[1].definition->id)) return POTREBY_REPLAY_INVALID_ARGUMENT;
    memset(replay, 0, sizeof(*replay));
    replay->magic = POTREBY_REPLAY_MAGIC;
    replay->version = POTREBY_REPLAY_VERSION;
    replay->arena_width_px = initial_match->arena_width_px;
    replay->round_seconds = (uint16_t)(initial_match->round_duration_frames / POTREBY_FRAME_RATE_HZ);
    replay->seed = initial_match->seed;
    (void)memcpy(replay->fighter_ids[0], initial_match->fighters[0].definition->id,
        strlen(initial_match->fighters[0].definition->id) + 1U);
    (void)memcpy(replay->fighter_ids[1], initial_match->fighters[1].definition->id,
        strlen(initial_match->fighters[1].definition->id) + 1U);
    replay->events = event_storage;
    replay->event_capacity = event_capacity;
    replay->last_round_index = 1U;
    return POTREBY_REPLAY_OK;
}

PotrebyReplayStatus potreby_replay_record_input(
    PotrebyReplay *replay, uint8_t player_index, uint64_t sequence, uint16_t buttons
) {
    PotrebyReplayEvent *event;
    if (!replay_valid(replay) || player_index >= POTREBY_FIGHTER_COUNT || sequence == 0U ||
        sequence <= replay->last_input_sequence[player_index] ||
        (buttons & (uint16_t)~POTREBY_REPLAY_BUTTON_MASK) != 0U) return POTREBY_REPLAY_INVALID_ARGUMENT;
    if (replay->event_count >= replay->event_capacity) return POTREBY_REPLAY_CAPACITY;
    event = &replay->events[replay->event_count++];
    *event = (PotrebyReplayEvent){POTREBY_REPLAY_EVENT_INPUT, player_index, buttons, sequence, 0U};
    replay->last_input_sequence[player_index] = sequence;
    return POTREBY_REPLAY_OK;
}

PotrebyReplayStatus potreby_replay_record_step(PotrebyReplay *replay, const PotrebyMatch *match) {
    PotrebyReplayEvent *event;
    if (!replay_valid(replay) || !match_compatible(replay, match) ||
        match->step_index != replay->last_step_index + 1U) return POTREBY_REPLAY_INVALID_ARGUMENT;
    if (replay->event_count >= replay->event_capacity) return POTREBY_REPLAY_CAPACITY;
    event = &replay->events[replay->event_count++];
    *event = (PotrebyReplayEvent){POTREBY_REPLAY_EVENT_STEP, POTREBY_REPLAY_NO_PLAYER,
        0U, match->step_index, potreby_match_state_digest(match)};
    replay->last_step_index = match->step_index;
    return POTREBY_REPLAY_OK;
}

PotrebyReplayStatus potreby_replay_record_round_transition(PotrebyReplay *replay, const PotrebyMatch *match) {
    PotrebyReplayEvent *event;
    if (!replay_valid(replay) || !match_compatible(replay, match) ||
        match->state != POTREBY_ROUND_FIGHTING ||
        match->round_index != (uint16_t)(replay->last_round_index + 1U) ||
        replay->last_round_index == UINT16_MAX) return POTREBY_REPLAY_INVALID_ARGUMENT;
    if (replay->event_count >= replay->event_capacity) return POTREBY_REPLAY_CAPACITY;
    event = &replay->events[replay->event_count++];
    *event = (PotrebyReplayEvent){POTREBY_REPLAY_EVENT_ROUND_TRANSITION, POTREBY_REPLAY_NO_PLAYER,
        0U, match->round_index, potreby_match_state_digest(match)};
    replay->last_round_index = match->round_index;
    return POTREBY_REPLAY_OK;
}

size_t potreby_replay_encoded_size(const PotrebyReplay *replay) {
    if (!replay_valid(replay) ||
        (size_t)replay->event_count > (SIZE_MAX - POTREBY_REPLAY_HEADER_BYTES -
            POTREBY_REPLAY_TRAILER_BYTES) / POTREBY_REPLAY_EVENT_BYTES) return 0U;
    return POTREBY_REPLAY_HEADER_BYTES + (size_t)replay->event_count * POTREBY_REPLAY_EVENT_BYTES +
        POTREBY_REPLAY_TRAILER_BYTES;
}

PotrebyReplayStatus potreby_replay_encode(
    const PotrebyReplay *replay, uint8_t *destination, size_t destination_capacity, size_t *bytes_written_out
) {
    size_t required;
    size_t offset;
    if (bytes_written_out == NULL || !replay_valid(replay)) return POTREBY_REPLAY_INVALID_ARGUMENT;
    *bytes_written_out = 0U;
    required = potreby_replay_encoded_size(replay);
    if (required == 0U) return POTREBY_REPLAY_INVALID_ARGUMENT;
    if (destination == NULL || destination_capacity < required) return POTREBY_REPLAY_BUFFER_TOO_SMALL;
    (void)memcpy(destination, replay_magic_bytes, sizeof(replay_magic_bytes));
    write_u16(destination + 8U, POTREBY_REPLAY_VERSION);
    write_u16(destination + 10U, POTREBY_REPLAY_HEADER_BYTES);
    write_u32(destination + 12U, replay->event_count);
    write_u64(destination + 16U, replay->seed);
    write_u16(destination + 24U, replay->arena_width_px);
    write_u16(destination + 26U, replay->round_seconds);
    (void)memcpy(destination + 28U, replay->fighter_ids[0], POTREBY_REPLAY_FIGHTER_ID_CAPACITY);
    (void)memcpy(destination + 44U, replay->fighter_ids[1], POTREBY_REPLAY_FIGHTER_ID_CAPACITY);
    offset = POTREBY_REPLAY_HEADER_BYTES;
    for (uint32_t i = 0U; i < replay->event_count; ++i) {
        event_write(destination + offset, &replay->events[i]);
        offset += POTREBY_REPLAY_EVENT_BYTES;
    }
    write_u32(destination + offset, crc32_bytes(destination, offset));
    *bytes_written_out = required;
    return POTREBY_REPLAY_OK;
}

PotrebyReplayStatus potreby_replay_decode(
    const uint8_t *source, size_t source_size, PotrebyReplay *replay_out,
    PotrebyReplayEvent *event_storage, uint32_t event_capacity
) {
    uint32_t count;
    size_t expected_size;
    size_t offset;
    if (source == NULL || replay_out == NULL) return POTREBY_REPLAY_INVALID_ARGUMENT;
    if (source_size < POTREBY_REPLAY_HEADER_BYTES + POTREBY_REPLAY_TRAILER_BYTES) return POTREBY_REPLAY_CORRUPT;
    if (memcmp(source, replay_magic_bytes, sizeof(replay_magic_bytes)) != 0) return POTREBY_REPLAY_CORRUPT;
    if (read_u16(source + 8U) != POTREBY_REPLAY_VERSION) return POTREBY_REPLAY_UNSUPPORTED_VERSION;
    if (read_u16(source + 10U) != POTREBY_REPLAY_HEADER_BYTES) return POTREBY_REPLAY_CORRUPT;
    count = read_u32(source + 12U);
    if ((size_t)count > (SIZE_MAX - POTREBY_REPLAY_HEADER_BYTES - POTREBY_REPLAY_TRAILER_BYTES) /
        POTREBY_REPLAY_EVENT_BYTES) return POTREBY_REPLAY_CORRUPT;
    expected_size = POTREBY_REPLAY_HEADER_BYTES + (size_t)count * POTREBY_REPLAY_EVENT_BYTES +
        POTREBY_REPLAY_TRAILER_BYTES;
    if (source_size != expected_size) return POTREBY_REPLAY_CORRUPT;
    if (count > event_capacity || (count > 0U && event_storage == NULL)) return POTREBY_REPLAY_CAPACITY;
    if (read_u32(source + source_size - POTREBY_REPLAY_TRAILER_BYTES) !=
        crc32_bytes(source, source_size - POTREBY_REPLAY_TRAILER_BYTES)) return POTREBY_REPLAY_CORRUPT;

    memset(replay_out, 0, sizeof(*replay_out));
    replay_out->magic = POTREBY_REPLAY_MAGIC;
    replay_out->version = POTREBY_REPLAY_VERSION;
    replay_out->arena_width_px = read_u16(source + 24U);
    replay_out->round_seconds = read_u16(source + 26U);
    replay_out->seed = read_u64(source + 16U);
    (void)memcpy(replay_out->fighter_ids[0], source + 28U, POTREBY_REPLAY_FIGHTER_ID_CAPACITY);
    (void)memcpy(replay_out->fighter_ids[1], source + 44U, POTREBY_REPLAY_FIGHTER_ID_CAPACITY);
    replay_out->events = event_storage;
    replay_out->event_capacity = event_capacity;
    replay_out->event_count = 0U;
    replay_out->last_round_index = 1U;
    if (!replay_valid(replay_out)) return POTREBY_REPLAY_CORRUPT;

    offset = POTREBY_REPLAY_HEADER_BYTES;
    for (uint32_t i = 0U; i < count; ++i) {
        event_read(source + offset, &event_storage[i]);
        if (!event_valid(&event_storage[i], replay_out->last_input_sequence,
            &replay_out->last_step_index, &replay_out->last_round_index)) return POTREBY_REPLAY_CORRUPT;
        ++replay_out->event_count;
        offset += POTREBY_REPLAY_EVENT_BYTES;
    }
    if (!replay_valid(replay_out)) return POTREBY_REPLAY_CORRUPT;
    return POTREBY_REPLAY_OK;
}

PotrebyReplayStatus potreby_replay_playback_start(
    const PotrebyReplay *replay, PotrebyMatch *match_out, PotrebyReplayPlayback *playback_out
) {
    if (!replay_valid(replay) || match_out == NULL || playback_out == NULL) return POTREBY_REPLAY_INVALID_ARGUMENT;
    if (potreby_match_init_seeded(match_out, replay->fighter_ids[0], replay->fighter_ids[1],
        replay->arena_width_px, replay->round_seconds, replay->seed) != POTREBY_OK) {
        return POTREBY_REPLAY_INVALID_ARGUMENT;
    }
    playback_out->cursor = 0U;
    return POTREBY_REPLAY_OK;
}

PotrebyReplayStatus potreby_replay_playback_step(
    const PotrebyReplay *replay, PotrebyReplayPlayback *playback, PotrebyMatch *match
) {
    const PotrebyReplayEvent *event;
    if (!replay_valid(replay) || playback == NULL || !match_compatible(replay, match)) {
        return POTREBY_REPLAY_INVALID_ARGUMENT;
    }
    if (playback->cursor >= replay->event_count) return POTREBY_REPLAY_COMPLETE;
    event = &replay->events[playback->cursor];
    if (event->kind == POTREBY_REPLAY_EVENT_INPUT) {
        if (potreby_match_submit_input(match, (uint8_t)event->player_index,
            event->sequence, event->buttons) != POTREBY_OK) return POTREBY_REPLAY_MATCH_FINISHED;
    } else if (event->kind == POTREBY_REPLAY_EVENT_STEP) {
        if (potreby_match_step(match) != POTREBY_OK) return POTREBY_REPLAY_MATCH_FINISHED;
        if (potreby_match_state_digest(match) != event->state_digest) return POTREBY_REPLAY_DIVERGED;
    } else if (event->kind == POTREBY_REPLAY_EVENT_ROUND_TRANSITION) {
        if (potreby_match_next_round(match) != POTREBY_OK) return POTREBY_REPLAY_MATCH_FINISHED;
        if (potreby_match_state_digest(match) != event->state_digest) return POTREBY_REPLAY_DIVERGED;
    } else {
        return POTREBY_REPLAY_CORRUPT;
    }
    ++playback->cursor;
    return POTREBY_REPLAY_OK;
}

const char *potreby_replay_status_name(PotrebyReplayStatus status) {
    switch (status) {
        case POTREBY_REPLAY_OK: return "ok";
        case POTREBY_REPLAY_COMPLETE: return "complete";
        case POTREBY_REPLAY_INVALID_ARGUMENT: return "invalid argument";
        case POTREBY_REPLAY_CAPACITY: return "replay event capacity exhausted";
        case POTREBY_REPLAY_BUFFER_TOO_SMALL: return "encoded replay buffer is too small";
        case POTREBY_REPLAY_CORRUPT: return "replay is corrupt";
        case POTREBY_REPLAY_UNSUPPORTED_VERSION: return "unsupported replay version";
        case POTREBY_REPLAY_DIVERGED: return "state digest diverged";
        case POTREBY_REPLAY_MATCH_FINISHED: return "match cannot accept replay event";
        default: return "unknown replay status";
    }
}
