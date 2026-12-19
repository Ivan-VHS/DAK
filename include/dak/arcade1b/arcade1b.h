#ifndef DAK_ARCADE1B_ARCADE1B_H
#define DAK_ARCADE1B_ARCADE1B_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_ARCADE1B_ABI_MAJOR 1U
#define DAK_ARCADE1B_ABI_MINOR 0U
#define DAK_ARCADE1B_TICK_HZ 60U
#define DAK_ARCADE1B_ACTION_CAPACITY 10U
#define DAK_ARCADE1B_Q16_ONE INT32_C(65536)
#define DAK_ARCADE1B_LEGACY_MULTIPLIER_Q16 INT32_C(88474)
#define DAK_ARCADE1B_SNAPSHOT_MAGIC UINT32_C(0x31425844)

#if defined(_WIN32) && defined(DAK_ARCADE1B_BUILD_DLL)
#define DAK_ARCADE1B_API __declspec(dllexport)
#elif defined(_WIN32) && defined(DAK_ARCADE1B_USE_DLL)
#define DAK_ARCADE1B_API __declspec(dllimport)
#else
#define DAK_ARCADE1B_API
#endif

typedef enum DakArcade1BResult {
    DAK_ARCADE1B_OK = 0,
    DAK_ARCADE1B_INVALID_ARGUMENT = 1,
    DAK_ARCADE1B_ABI_MISMATCH = 2,
    DAK_ARCADE1B_QUEUE_FULL = 3,
    DAK_ARCADE1B_SNAPSHOT_CORRUPT = 4,
    DAK_ARCADE1B_GAME_OVER = 5,
    DAK_ARCADE1B_NUMERIC_OVERFLOW = 6
} DakArcade1BResult;

typedef enum DakArcade1BGameKind {
    DAK_ARCADE1B_PENDULUM_LATCH = 1,
    DAK_ARCADE1B_PHASE_SHIFT = 2,
    DAK_ARCADE1B_PULSE_VAULT = 3
} DakArcade1BGameKind;

typedef enum DakArcade1BGamePhase {
    DAK_ARCADE1B_LOOP_A = 0,
    DAK_ARCADE1B_FEVER = 1,
    DAK_ARCADE1B_LOOP_B = 2
} DakArcade1BGamePhase;

typedef enum DakArcade1BAction {
    DAK_ARCADE1B_PUNCH = 1,
    DAK_ARCADE1B_KICK = 2,
    DAK_ARCADE1B_BLOCK = 3
} DakArcade1BAction;

enum {
    DAK_ARCADE1B_PRESS_ACTION = 1U << 0,
    DAK_ARCADE1B_COMPLETE_LOOP = 1U << 1,
    DAK_ARCADE1B_ON_BEAT = 1U << 2,
    DAK_ARCADE1B_NEAR_OBSTACLE = 1U << 3
};

enum {
    DAK_ARCADE1B_HELD_ACTION = 1U << 0,
    DAK_ARCADE1B_HELD_GHOST = 1U << 1
};

enum {
    DAK_ARCADE1B_INVERT_POLARITY = 1U << 0,
    DAK_ARCADE1B_REVERSE_DIRECTION = 1U << 1,
    DAK_ARCADE1B_BLIND_PULSE = 1U << 2
};

#pragma pack(push, 4)
typedef struct DakArcade1BFrameInput {
    uint32_t pressed_this_frame;
    uint32_t held;
    uint32_t dt_ticks;
    uint32_t hold_duration_ticks;
} DakArcade1BFrameInput;

typedef struct DakArcade1BLoopModifiers {
    int32_t speed_scale_q16;
    int32_t window_scale_q16;
    uint32_t flags;
    uint32_t reserved;
} DakArcade1BLoopModifiers;

typedef struct DakArcade1BGameStatus {
    uint64_t score;
    uint32_t combo;
    uint32_t fuel_or_timer;
    uint32_t lockout_remaining;
    uint32_t loop_index;
    int32_t player_hp;
    int32_t opponent_hp;
    uint8_t phase;
    uint8_t has_just_shield;
    uint8_t completed_loop;
    uint8_t game_over;
} DakArcade1BGameStatus;

typedef struct DakArcade1BProfile {
    uint32_t base_hp;
    uint32_t opponent_hp;
    uint32_t multiplier_q16;
    uint32_t regen_per_loop;
    uint32_t lifesteal_permille;
    uint32_t fuel_refill_units;
    uint32_t ghost_burnout_ticks;
    uint32_t pulse_anti_spam_ticks;
    uint32_t pulse_lockout_ticks;
    uint32_t light_damage_min;
    uint32_t light_damage_max;
    uint32_t heavy_damage_min;
    uint32_t heavy_damage_max;
} DakArcade1BProfile;

typedef struct DakArcade1BState {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t game_kind;
    uint32_t phase;
    uint64_t seed;
    uint64_t tick_index;
    DakArcade1BGameStatus status;
    int32_t pendulum_speed_q16;
    int32_t pendulum_direction;
    uint32_t pendulum_held_ticks;
    uint32_t phase_layer;
    uint32_t ghost_active;
    uint32_t ghost_meter;
    uint32_t pulse_latches;
    uint32_t pulse_master_lock;
    uint64_t pulse_last_action_tick;
    uint32_t pulse_seen_action;
    uint32_t action_queue[DAK_ARCADE1B_ACTION_CAPACITY];
    uint32_t queue_count;
    uint32_t queue_cursor;
    uint32_t rng_state;
    uint32_t guard_active;
    uint32_t reserved;
    int32_t multiplier_q16;
    DakArcade1BProfile profile;
} DakArcade1BState;

typedef struct DakArcade1BSnapshot {
    uint32_t magic;
    uint32_t version;
    uint32_t struct_size;
    uint32_t crc32;
    DakArcade1BState state;
} DakArcade1BSnapshot;
#pragma pack(pop)

DAK_ARCADE1B_API const char *dak_arcade1b_result_name(DakArcade1BResult result);
DAK_ARCADE1B_API void dak_arcade1b_legacy_profile(DakArcade1BProfile *profile_out);
DAK_ARCADE1B_API DakArcade1BResult dak_arcade1b_state_init(
    DakArcade1BState *state,
    DakArcade1BGameKind game_kind,
    uint64_t seed,
    const DakArcade1BProfile *profile
);
DAK_ARCADE1B_API DakArcade1BResult dak_arcade1b_queue_action(
    DakArcade1BState *state, DakArcade1BAction action
);
DAK_ARCADE1B_API DakArcade1BResult dak_arcade1b_queue_reset(DakArcade1BState *state);
DAK_ARCADE1B_API DakArcade1BResult dak_arcade1b_step(
    DakArcade1BState *state,
    const DakArcade1BFrameInput *input,
    const DakArcade1BLoopModifiers *modifiers
);
DAK_ARCADE1B_API uint32_t dak_arcade1b_crc32(const void *data, size_t size);
DAK_ARCADE1B_API DakArcade1BResult dak_arcade1b_snapshot_capture(
    const DakArcade1BState *state, DakArcade1BSnapshot *snapshot_out
);
DAK_ARCADE1B_API DakArcade1BResult dak_arcade1b_snapshot_restore(
    DakArcade1BState *state, const DakArcade1BSnapshot *snapshot
);
DAK_ARCADE1B_API uint64_t dak_arcade1b_xxhash64(
    const void *data, size_t size, uint64_t seed
);
DAK_ARCADE1B_API DakArcade1BResult dak_arcade1b_state_digest64(
    const DakArcade1BState *state, uint64_t *digest_out
);
DAK_ARCADE1B_API DakArcade1BResult dak_arcade1b_state_digest(
    const DakArcade1BState *state, uint32_t *digest_out
);

#ifdef __cplusplus
}
#endif

#endif
