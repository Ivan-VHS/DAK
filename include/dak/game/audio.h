#ifndef DAK_GAME_AUDIO_H
#define DAK_GAME_AUDIO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_AUDIO_ABI_MAJOR 1U
#define DAK_GAME_AUDIO_ABI_MINOR 0U
#define DAK_GAME_AUDIO_MAX_VOICES 32U
#define DAK_GAME_AUDIO_MAX_ASSETS 128U
#define DAK_GAME_AUDIO_MAX_QUEUE_CAPACITY 1024U
#define DAK_GAME_AUDIO_MAX_CHANNELS 2U
#define DAK_GAME_AUDIO_MAX_CLIP_SECONDS 600U
#define DAK_GAME_AUDIO_BUS_COUNT 4U
#define DAK_GAME_AUDIO_MAX_BLOCK_FRAMES 4096U

typedef enum DakGameAudioBus {
    DAK_GAME_AUDIO_BUS_MUSIC = 0,
    DAK_GAME_AUDIO_BUS_AMBIENCE = 1,
    DAK_GAME_AUDIO_BUS_COMBAT = 2,
    DAK_GAME_AUDIO_BUS_UI = 3
} DakGameAudioBus;

typedef enum DakGameAudioStatus {
    DAK_GAME_AUDIO_OK = 0,
    DAK_GAME_AUDIO_INVALID_ARGUMENT,
    DAK_GAME_AUDIO_ABI_MISMATCH,
    DAK_GAME_AUDIO_CAPACITY,
    DAK_GAME_AUDIO_NOT_FOUND,
    DAK_GAME_AUDIO_QUEUE_FULL,
    DAK_GAME_AUDIO_STALE_SEQUENCE,
    DAK_GAME_AUDIO_INVALID_STATE
} DakGameAudioStatus;

typedef struct DakGameAudioConfig {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t sample_rate_hz;
    uint32_t voice_capacity;
    uint32_t command_capacity;
    uint32_t reserved;
} DakGameAudioConfig;

typedef struct DakGameAudioClip {
    uint32_t struct_size;
    uint32_t sample_rate_hz;
    uint64_t asset_id;
    const int16_t *samples;
    uint64_t frame_count;
    uint16_t channels;
    uint16_t reserved;
} DakGameAudioClip;

typedef struct DakGameAudioCue {
    uint32_t struct_size;
    uint32_t volume_permille;
    uint64_t sequence;
    uint64_t tick_index;
    uint64_t asset_id;
    uint32_t entity_index;
    uint32_t entity_generation;
    int32_t pan_permille;
    uint8_t priority;
    uint8_t bus_id;
    uint8_t loop;
    uint8_t reserved;
} DakGameAudioCue;

typedef struct DakGameAudioStats {
    uint32_t struct_size;
    uint32_t active_voices;
    uint64_t cues_started;
    uint64_t cues_dropped;
    uint64_t voices_stolen;
    uint64_t frames_rendered;
} DakGameAudioStats;

typedef struct DakGameAudioEngine DakGameAudioEngine;

DakGameAudioConfig dak_game_audio_default_config(void);
DakGameAudioEngine *dak_game_audio_create(const DakGameAudioConfig *config);
/* Stop and join the host output callback before destroying the engine. */
void dak_game_audio_destroy(DakGameAudioEngine *engine);
/* Register immutable caller-owned PCM before the first enqueue/render call. */
DakGameAudioStatus dak_game_audio_register_clip(DakGameAudioEngine *engine, const DakGameAudioClip *clip);
/* Exactly one producer may enqueue; the output callback is the single consumer. */
DakGameAudioStatus dak_game_audio_enqueue(DakGameAudioEngine *engine, const DakGameAudioCue *cue);
/* Fixed-size stereo PCM16 render block: no allocation, locks, decoding or I/O. */
DakGameAudioStatus dak_game_audio_render(DakGameAudioEngine *engine, int16_t *stereo_output, size_t frame_count);
DakGameAudioStatus dak_game_audio_set_bus_gain(DakGameAudioEngine *engine, uint8_t bus_id, uint32_t gain_permille);
DakGameAudioStatus dak_game_audio_stop_all(DakGameAudioEngine *engine);
/* Atomic telemetry snapshot; safe outside the render callback. */
DakGameAudioStatus dak_game_audio_get_stats(const DakGameAudioEngine *engine, DakGameAudioStats *stats_out);
const char *dak_game_audio_status_name(DakGameAudioStatus status);

#ifdef __cplusplus
}
#endif
#endif
