#include "dak/game/audio.h"

#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#define DAK_AUDIO_MIN_RATE 8000U
#define DAK_AUDIO_MAX_RATE 192000U
#define DAK_AUDIO_MAX_SAFE_TICK UINT64_C(9007199254740991)

typedef struct DakGameAudioVoice {
    uint64_t position;
    uint64_t start_sequence;
    const int16_t *samples;
    uint64_t frame_count;
    uint16_t channels;
    uint32_t volume_permille;
    int32_t pan_permille;
    uint8_t priority;
    uint8_t bus_id;
    uint8_t loop;
    uint8_t active;
} DakGameAudioVoice;

struct DakGameAudioEngine {
    DakGameAudioConfig config;
    DakGameAudioClip clips[DAK_GAME_AUDIO_MAX_ASSETS];
    uint32_t clip_count;
    DakGameAudioVoice *voices;
    DakGameAudioCue *queue;
    _Atomic uint32_t queue_write;
    _Atomic uint32_t queue_read;
    _Atomic uint32_t runtime_started;
    _Atomic uint32_t bus_gain[DAK_GAME_AUDIO_BUS_COUNT];
    _Atomic uint32_t stop_requested;
    _Atomic uint32_t active_voices;
    _Atomic uint64_t cues_started;
    _Atomic uint64_t cues_dropped;
    _Atomic uint64_t voices_stolen;
    _Atomic uint64_t frames_rendered;
    uint64_t last_sequence;
    uint64_t last_tick;
};

static int is_power_of_two(uint32_t value)
{
    return value >= 2U && (value & (value - 1U)) == 0U;
}

static const DakGameAudioClip *find_clip(const DakGameAudioEngine *engine, uint64_t asset_id)
{
    for (uint32_t i = 0U; i < engine->clip_count; ++i) {
        if (engine->clips[i].asset_id == asset_id) return &engine->clips[i];
    }
    return NULL;
}

static void stop_voice(DakGameAudioEngine *engine, DakGameAudioVoice *voice)
{
    if (voice->active != 0U) atomic_fetch_sub_explicit(&engine->active_voices, 1U, memory_order_relaxed);
    memset(voice, 0, sizeof(*voice));
}

static DakGameAudioVoice *acquire_voice(DakGameAudioEngine *engine, uint8_t priority)
{
    DakGameAudioVoice *lowest = NULL;
    for (uint32_t i = 0U; i < engine->config.voice_capacity; ++i) {
        DakGameAudioVoice *voice = &engine->voices[i];
        if (voice->active == 0U) return voice;
        if (lowest == NULL || voice->priority < lowest->priority ||
            (voice->priority == lowest->priority && voice->start_sequence < lowest->start_sequence)) {
            lowest = voice;
        }
    }
    if (lowest == NULL || priority <= lowest->priority) return NULL;
    atomic_fetch_add_explicit(&engine->voices_stolen, 1U, memory_order_relaxed);
    return lowest;
}

static void apply_cue(DakGameAudioEngine *engine, const DakGameAudioCue *cue)
{
    const DakGameAudioClip *clip = find_clip(engine, cue->asset_id);
    if (clip == NULL) {
        atomic_fetch_add_explicit(&engine->cues_dropped, 1U, memory_order_relaxed);
        return;
    }
    DakGameAudioVoice *voice = acquire_voice(engine, cue->priority);
    if (voice == NULL) {
        atomic_fetch_add_explicit(&engine->cues_dropped, 1U, memory_order_relaxed);
        return;
    }
    if (voice->active == 0U) atomic_fetch_add_explicit(&engine->active_voices, 1U, memory_order_relaxed);
    voice->position = 0U;
    voice->start_sequence = cue->sequence;
    voice->samples = clip->samples;
    voice->frame_count = clip->frame_count;
    voice->channels = clip->channels;
    voice->volume_permille = cue->volume_permille;
    voice->pan_permille = cue->pan_permille;
    voice->priority = cue->priority;
    voice->bus_id = cue->bus_id;
    voice->loop = cue->loop;
    voice->active = 1U;
    atomic_fetch_add_explicit(&engine->cues_started, 1U, memory_order_relaxed);
}

static int16_t saturate(int64_t value)
{
    if (value > INT16_MAX) return INT16_MAX;
    if (value < INT16_MIN) return INT16_MIN;
    return (int16_t)value;
}

DakGameAudioConfig dak_game_audio_default_config(void)
{
    DakGameAudioConfig config;
    memset(&config, 0, sizeof(config));
    config.struct_size = (uint32_t)sizeof(config);
    config.abi_major = DAK_GAME_AUDIO_ABI_MAJOR;
    config.abi_minor = DAK_GAME_AUDIO_ABI_MINOR;
    config.sample_rate_hz = 48000U;
    config.voice_capacity = 24U;
    config.command_capacity = 256U;
    return config;
}

DakGameAudioEngine *dak_game_audio_create(const DakGameAudioConfig *config)
{
    if (config == NULL || config->struct_size != (uint32_t)sizeof(*config) ||
        config->abi_major != DAK_GAME_AUDIO_ABI_MAJOR || config->abi_minor > DAK_GAME_AUDIO_ABI_MINOR ||
        config->reserved != 0U || config->sample_rate_hz < DAK_AUDIO_MIN_RATE ||
        config->sample_rate_hz > DAK_AUDIO_MAX_RATE || config->voice_capacity == 0U ||
        config->voice_capacity > DAK_GAME_AUDIO_MAX_VOICES || !is_power_of_two(config->command_capacity) ||
        config->command_capacity > DAK_GAME_AUDIO_MAX_QUEUE_CAPACITY) return NULL;

    DakGameAudioEngine *engine = (DakGameAudioEngine *)calloc(1U, sizeof(*engine));
    if (engine == NULL) return NULL;
    engine->voices = (DakGameAudioVoice *)calloc(config->voice_capacity, sizeof(*engine->voices));
    engine->queue = (DakGameAudioCue *)calloc(config->command_capacity, sizeof(*engine->queue));
    if (engine->voices == NULL || engine->queue == NULL) {
        free(engine->queue);
        free(engine->voices);
        free(engine);
        return NULL;
    }
    engine->config = *config;
    atomic_init(&engine->queue_write, 0U);
    atomic_init(&engine->queue_read, 0U);
    atomic_init(&engine->runtime_started, 0U);
    atomic_init(&engine->stop_requested, 0U);
    atomic_init(&engine->active_voices, 0U);
    atomic_init(&engine->cues_started, 0U);
    atomic_init(&engine->cues_dropped, 0U);
    atomic_init(&engine->voices_stolen, 0U);
    atomic_init(&engine->frames_rendered, 0U);
    for (uint32_t i = 0U; i < DAK_GAME_AUDIO_BUS_COUNT; ++i) atomic_init(&engine->bus_gain[i], 1000U);
    return engine;
}

void dak_game_audio_destroy(DakGameAudioEngine *engine)
{
    if (engine == NULL) return;
    free(engine->queue);
    free(engine->voices);
    free(engine);
}

DakGameAudioStatus dak_game_audio_register_clip(DakGameAudioEngine *engine, const DakGameAudioClip *clip)
{
    if (engine == NULL || clip == NULL || clip->samples == NULL ||
        clip->struct_size != (uint32_t)sizeof(*clip) || clip->reserved != 0U ||
        clip->asset_id == 0U || clip->frame_count == 0U ||
        clip->channels == 0U || clip->channels > DAK_GAME_AUDIO_MAX_CHANNELS ||
        clip->sample_rate_hz != engine->config.sample_rate_hz ||
        clip->frame_count > (uint64_t)clip->sample_rate_hz * DAK_GAME_AUDIO_MAX_CLIP_SECONDS) {
        return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    }
    if (atomic_load_explicit(&engine->runtime_started, memory_order_acquire) != 0U) {
        return DAK_GAME_AUDIO_INVALID_STATE;
    }
    if (find_clip(engine, clip->asset_id) != NULL) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    if (engine->clip_count >= DAK_GAME_AUDIO_MAX_ASSETS) return DAK_GAME_AUDIO_CAPACITY;
    engine->clips[engine->clip_count++] = *clip;
    return DAK_GAME_AUDIO_OK;
}

DakGameAudioStatus dak_game_audio_enqueue(DakGameAudioEngine *engine, const DakGameAudioCue *cue)
{
    if (engine == NULL || cue == NULL || cue->struct_size != (uint32_t)sizeof(*cue) ||
        cue->sequence == 0U || cue->tick_index > DAK_AUDIO_MAX_SAFE_TICK || cue->asset_id == 0U ||
        cue->volume_permille > 1000U || cue->pan_permille < -1000 || cue->pan_permille > 1000 ||
        cue->bus_id >= DAK_GAME_AUDIO_BUS_COUNT || cue->loop > 1U || cue->reserved != 0U ||
        (cue->entity_generation == 0U && cue->entity_index != UINT32_MAX) ||
        (cue->entity_generation != 0U && cue->entity_index == UINT32_MAX)) {
        return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    }
    if (find_clip(engine, cue->asset_id) == NULL) return DAK_GAME_AUDIO_NOT_FOUND;
    if (cue->sequence <= engine->last_sequence || cue->tick_index < engine->last_tick) {
        return DAK_GAME_AUDIO_STALE_SEQUENCE;
    }
    const uint32_t write_index = atomic_load_explicit(&engine->queue_write, memory_order_relaxed);
    const uint32_t read_index = atomic_load_explicit(&engine->queue_read, memory_order_acquire);
    if ((uint32_t)(write_index - read_index) >= engine->config.command_capacity) {
        atomic_fetch_add_explicit(&engine->cues_dropped, 1U, memory_order_relaxed);
        return DAK_GAME_AUDIO_QUEUE_FULL;
    }
    atomic_store_explicit(&engine->runtime_started, 1U, memory_order_release);
    engine->queue[write_index & (engine->config.command_capacity - 1U)] = *cue;
    engine->last_sequence = cue->sequence;
    engine->last_tick = cue->tick_index;
    atomic_store_explicit(&engine->queue_write, write_index + 1U, memory_order_release);
    return DAK_GAME_AUDIO_OK;
}

DakGameAudioStatus dak_game_audio_render(DakGameAudioEngine *engine, int16_t *output, size_t frame_count)
{
    if (engine == NULL || output == NULL || frame_count == 0U ||
        frame_count > DAK_GAME_AUDIO_MAX_BLOCK_FRAMES) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    atomic_store_explicit(&engine->runtime_started, 1U, memory_order_release);
    if (atomic_exchange_explicit(&engine->stop_requested, 0U, memory_order_acq_rel) != 0U) {
        for (uint32_t i = 0U; i < engine->config.voice_capacity; ++i) stop_voice(engine, &engine->voices[i]);
    }

    uint32_t read_index = atomic_load_explicit(&engine->queue_read, memory_order_relaxed);
    const uint32_t write_index = atomic_load_explicit(&engine->queue_write, memory_order_acquire);
    while (read_index != write_index) {
        const DakGameAudioCue cue = engine->queue[read_index & (engine->config.command_capacity - 1U)];
        apply_cue(engine, &cue);
        ++read_index;
    }
    atomic_store_explicit(&engine->queue_read, read_index, memory_order_release);

    uint32_t bus_gain[DAK_GAME_AUDIO_BUS_COUNT];
    for (uint32_t bus = 0U; bus < DAK_GAME_AUDIO_BUS_COUNT; ++bus) {
        bus_gain[bus] = atomic_load_explicit(&engine->bus_gain[bus], memory_order_relaxed);
    }
    for (size_t frame = 0U; frame < frame_count; ++frame) {
        int64_t left = 0;
        int64_t right = 0;
        for (uint32_t i = 0U; i < engine->config.voice_capacity; ++i) {
            DakGameAudioVoice *voice = &engine->voices[i];
            if (voice->active == 0U) continue;
            if (voice->samples == NULL || voice->position >= voice->frame_count) {
                stop_voice(engine, voice);
                continue;
            }
            const uint64_t offset = voice->position * voice->channels;
            const int32_t sample_left = voice->samples[offset];
            const int32_t sample_right = voice->channels == 1U ? sample_left : voice->samples[offset + 1U];
            const uint32_t total_gain = (voice->volume_permille * bus_gain[voice->bus_id]) / 1000U;
            const uint32_t pan_left = voice->pan_permille > 0 ? (uint32_t)(1000 - voice->pan_permille) : 1000U;
            const uint32_t pan_right = voice->pan_permille < 0 ? (uint32_t)(1000 + voice->pan_permille) : 1000U;
            left += ((int64_t)sample_left * total_gain * pan_left) / 1000000;
            right += ((int64_t)sample_right * total_gain * pan_right) / 1000000;
            ++voice->position;
            if (voice->position >= voice->frame_count) {
                if (voice->loop != 0U) voice->position = 0U;
                else stop_voice(engine, voice);
            }
        }
        output[frame * 2U] = saturate(left);
        output[frame * 2U + 1U] = saturate(right);
    }
    atomic_fetch_add_explicit(&engine->frames_rendered, (uint64_t)frame_count, memory_order_relaxed);
    return DAK_GAME_AUDIO_OK;
}

DakGameAudioStatus dak_game_audio_set_bus_gain(DakGameAudioEngine *engine, uint8_t bus, uint32_t gain)
{
    if (engine == NULL || bus >= DAK_GAME_AUDIO_BUS_COUNT || gain > 1000U) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    atomic_store_explicit(&engine->bus_gain[bus], gain, memory_order_release);
    return DAK_GAME_AUDIO_OK;
}

DakGameAudioStatus dak_game_audio_stop_all(DakGameAudioEngine *engine)
{
    if (engine == NULL) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    atomic_store_explicit(&engine->stop_requested, 1U, memory_order_release);
    return DAK_GAME_AUDIO_OK;
}

DakGameAudioStatus dak_game_audio_get_stats(const DakGameAudioEngine *engine, DakGameAudioStats *stats)
{
    if (engine == NULL || stats == NULL) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    stats->struct_size = (uint32_t)sizeof(*stats);
    stats->active_voices = atomic_load_explicit(&engine->active_voices, memory_order_relaxed);
    stats->cues_started = atomic_load_explicit(&engine->cues_started, memory_order_relaxed);
    stats->cues_dropped = atomic_load_explicit(&engine->cues_dropped, memory_order_relaxed);
    stats->voices_stolen = atomic_load_explicit(&engine->voices_stolen, memory_order_relaxed);
    stats->frames_rendered = atomic_load_explicit(&engine->frames_rendered, memory_order_relaxed);
    return DAK_GAME_AUDIO_OK;
}

const char *dak_game_audio_status_name(DakGameAudioStatus status)
{
    switch (status) {
        case DAK_GAME_AUDIO_OK: return "ok";
        case DAK_GAME_AUDIO_INVALID_ARGUMENT: return "invalid argument";
        case DAK_GAME_AUDIO_ABI_MISMATCH: return "ABI mismatch";
        case DAK_GAME_AUDIO_CAPACITY: return "capacity limit reached";
        case DAK_GAME_AUDIO_NOT_FOUND: return "audio asset not found";
        case DAK_GAME_AUDIO_QUEUE_FULL: return "audio command queue is full";
        case DAK_GAME_AUDIO_STALE_SEQUENCE: return "audio cue order is stale";
        case DAK_GAME_AUDIO_INVALID_STATE: return "audio engine is already running";
        default: return "unknown game audio status";
    }
}
