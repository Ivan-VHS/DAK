#ifndef DAK_AUDIO_GAME_AUDIO_H
#define DAK_AUDIO_GAME_AUDIO_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_AUDIO_ABI_MAJOR 1U
#define DAK_GAME_AUDIO_ABI_MINOR 0U
#define DAK_GAME_AUDIO_BUS_COUNT 5U
#define DAK_GAME_AUDIO_MAX_CHANNELS 8U
#define DAK_GAME_AUDIO_MAX_VOICES 64U
#define DAK_GAME_AUDIO_COMMAND_CAPACITY 128U
#define DAK_GAME_AUDIO_MAX_BLOCK_FRAMES 2048U
#define DAK_GAME_AUDIO_EFFECT_LINES 5U
#define DAK_GAME_AUDIO_MAX_SAMPLE_RATE 192000U

typedef enum DakGameAudioStatus {
    DAK_GAME_AUDIO_OK = 0,
    DAK_GAME_AUDIO_INVALID_ARGUMENT,
    DAK_GAME_AUDIO_ABI_MISMATCH,
    DAK_GAME_AUDIO_NOT_INITIALIZED,
    DAK_GAME_AUDIO_UNSUPPORTED_PROFILE,
    DAK_GAME_AUDIO_FORMAT_MISMATCH,
    DAK_GAME_AUDIO_QUEUE_FULL,
    DAK_GAME_AUDIO_CAPACITY,
    DAK_GAME_AUDIO_ATOMIC_NOT_LOCK_FREE,
    DAK_GAME_AUDIO_SEQUENCE_EXHAUSTED,
    DAK_GAME_AUDIO_EFFECT_MEMORY_REQUIRED,
    DAK_GAME_AUDIO_BUFFER_TOO_SMALL
} DakGameAudioStatus;

typedef enum DakGameAudioBus {
    DAK_GAME_AUDIO_BUS_MUSIC = 0,
    DAK_GAME_AUDIO_BUS_SFX = 1,
    DAK_GAME_AUDIO_BUS_VOICE = 2,
    DAK_GAME_AUDIO_BUS_AMBIENCE = 3,
    DAK_GAME_AUDIO_BUS_UI = 4
} DakGameAudioBus;

typedef enum DakGameAudioProfileId {
    DAK_GAME_AUDIO_PROFILE_ARCADE_8BIT_MONO = 1,
    DAK_GAME_AUDIO_PROFILE_HANDHELD_16BIT = 2,
    DAK_GAME_AUDIO_PROFILE_DISC_ERA_32K = 3,
    DAK_GAME_AUDIO_PROFILE_CD_ERA_44K = 4,
    DAK_GAME_AUDIO_PROFILE_EARLY_3D_48K = 5,
    DAK_GAME_AUDIO_PROFILE_MODERN_CONSOLE_51 = 6,
    DAK_GAME_AUDIO_PROFILE_MODERN_PC_96K = 7,
    DAK_GAME_AUDIO_PROFILE_NATIVE_STUDIO_96K = 8
} DakGameAudioProfileId;

typedef struct DakGameAudioProfile {
    uint32_t profile_id;
    uint32_t sample_rate_hz;
    uint32_t channels;
    uint32_t bit_depth;
    uint32_t bandwidth_hz;
    uint32_t nominal_period_frames;
    float noise_floor;
} DakGameAudioProfile;

/* Immutable decoded PCM view. The owner keeps both the descriptor and samples
 * alive until the voice has stopped and the audio callback has consumed STOP. */
typedef struct DakGameAudioClip {
    const float *samples;
    uint64_t frame_count;
    uint32_t sample_rate_hz;
    uint32_t channels;             /* 1 or 2 */
    uint64_t loop_start_frame;
    uint64_t loop_end_frame;       /* exclusive; 0 means frame_count */
    uint32_t loop;
    uint32_t reserved;
} DakGameAudioClip;

typedef struct DakGameAudioBusParams {
    float gain;                    /* 0..4 */
    float lowpass_hz;              /* 0 disables; otherwise 20..bandwidth */
    float highpass_hz;             /* 0 disables; otherwise 10..bandwidth */
    float saturation;              /* 0..1 */
    float compressor_threshold;    /* 0.01..1; 1 with ratio 1 disables */
    float compressor_ratio;        /* 1..20 */
    float delay_ms;                /* 0..1000 */
    float delay_feedback;          /* 0..0.95 */
    float delay_wet;               /* 0..1 */
    float reverb_wet;              /* 0..1 */
    float reverb_decay;             /* 0.1..0.98 */
} DakGameAudioBusParams;

typedef struct DakGameAudioConfig {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t profile_id;
    uint32_t sample_rate_hz;
    uint32_t output_channels;
    uint32_t max_block_frames;
    uint32_t max_voices;
    uint32_t effect_memory_frames;
    float master_gain;
    float *effect_memory;          /* caller-owned; NULL only when effects are unused */
    size_t effect_memory_floats;
} DakGameAudioConfig;

typedef struct DakGameAudioPlayParams {
    uint32_t bus;
    uint32_t priority;             /* 0..255; higher voices may steal lower ones */
    float gain;                    /* 0..4 */
    float pan;                     /* -1 left .. +1 right */
    float pitch;                   /* 0.25..4 */
} DakGameAudioPlayParams;

typedef struct DakGameAudioVoice {
    const DakGameAudioClip *clip;
    uint64_t voice_id;
    double cursor;
    double step;
    float gain;
    float left_gain;
    float right_gain;
    uint32_t bus;
    uint32_t priority;
    uint32_t active;
    uint32_t reserved;
} DakGameAudioVoice;

typedef enum DakGameAudioCommandKind {
    DAK_GAME_AUDIO_COMMAND_PLAY = 1,
    DAK_GAME_AUDIO_COMMAND_STOP = 2,
    DAK_GAME_AUDIO_COMMAND_STOP_ALL = 3,
    DAK_GAME_AUDIO_COMMAND_SET_BUS = 4,
    DAK_GAME_AUDIO_COMMAND_SET_MASTER = 5
} DakGameAudioCommandKind;

typedef struct DakGameAudioCommand {
    uint32_t kind;
    uint32_t bus;
    uint64_t voice_id;
    const DakGameAudioClip *clip;
    DakGameAudioPlayParams play;
    DakGameAudioBusParams bus_params;
    float master_gain;
} DakGameAudioCommand;

typedef struct DakGameAudioBusState {
    DakGameAudioBusParams params;
    float lowpass_state[DAK_GAME_AUDIO_MAX_CHANNELS];
    float highpass_input[DAK_GAME_AUDIO_MAX_CHANNELS];
    float highpass_state[DAK_GAME_AUDIO_MAX_CHANNELS];
    float compressor_envelope[DAK_GAME_AUDIO_MAX_CHANNELS];
    float current_gain;
    uint32_t line_position[DAK_GAME_AUDIO_EFFECT_LINES];
} DakGameAudioBusState;

typedef struct DakGameAudioEngine {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t initialized;
    uint32_t sample_rate_hz;
    uint32_t output_channels;
    uint32_t max_block_frames;
    uint32_t max_voices;
    uint32_t profile_id;
    uint32_t profile_bit_depth;
    uint32_t profile_bandwidth_hz;
    uint32_t effect_memory_frames;
    float master_gain;
    float master_gain_target;
    float master_filter_state[DAK_GAME_AUDIO_MAX_CHANNELS];
    float lfe_filter_state;
    uint32_t dither_state;
    float *effect_memory;
    size_t effect_memory_floats;
    uint64_t next_voice_id;
    atomic_uint command_read;
    atomic_uint command_write;
    DakGameAudioCommand commands[DAK_GAME_AUDIO_COMMAND_CAPACITY];
    DakGameAudioVoice voices[DAK_GAME_AUDIO_MAX_VOICES];
    DakGameAudioBusState buses[DAK_GAME_AUDIO_BUS_COUNT];
} DakGameAudioEngine;

const char *dak_game_audio_status_name(DakGameAudioStatus status);
DakGameAudioStatus dak_game_audio_profile_get(uint32_t profile_id,
                                               DakGameAudioProfile *profile_out);
size_t dak_game_audio_effect_memory_required(uint32_t output_channels,
                                              uint32_t effect_memory_frames);
DakGameAudioStatus dak_game_audio_init(DakGameAudioEngine *engine,
                                       const DakGameAudioConfig *config);
DakGameAudioStatus dak_game_audio_shutdown(DakGameAudioEngine *engine);
DakGameAudioStatus dak_game_audio_play(DakGameAudioEngine *engine,
                                       const DakGameAudioClip *clip,
                                       const DakGameAudioPlayParams *params,
                                       uint64_t *voice_id_out);
DakGameAudioStatus dak_game_audio_stop(DakGameAudioEngine *engine,
                                       uint64_t voice_id);
DakGameAudioStatus dak_game_audio_stop_all(DakGameAudioEngine *engine);
DakGameAudioStatus dak_game_audio_set_bus(DakGameAudioEngine *engine,
                                          uint32_t bus,
                                          const DakGameAudioBusParams *params);
DakGameAudioStatus dak_game_audio_set_master_gain(DakGameAudioEngine *engine,
                                                   float gain);
/* Single-consumer, allocation-free render entry point for the platform audio callback. */
DakGameAudioStatus dak_game_audio_render_f32(DakGameAudioEngine *engine,
                                              float *output_interleaved,
                                              uint32_t frames);

#ifdef __cplusplus
}
#endif

#endif

