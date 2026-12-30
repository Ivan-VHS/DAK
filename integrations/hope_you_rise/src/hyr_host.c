#include "dak/audio/hyr_host.h"

#include <limits.h>
#include <math.h>
#include <string.h>

static size_t bytes_per_sample(DakHyrAudioFormat format) {
    return format == DAK_HYR_AUDIO_F32 ? sizeof(float) : sizeof(int16_t);
}

static size_t period_sample_count(DakHyrAudioHostConfig config) {
    return (size_t)config.period_frames * (size_t)config.channels;
}

static void write_silence(void *output, size_t bytes) {
    if (output != NULL && bytes != 0u) memset(output, 0, bytes);
}

static int valid_config(const HyrAudioEngine *engine,
                        DakHyrAudioHostConfig config,
                        float *scratch, size_t scratch_samples) {
    size_t needed;
    if (engine == NULL || config.sample_rate < HYR_AUDIO_MIN_SAMPLE_RATE ||
        config.sample_rate > HYR_AUDIO_MAX_SAMPLE_RATE ||
        (config.channels != 1u && config.channels != 2u) ||
        config.period_frames == 0u || config.period_frames > HYR_AUDIO_MAX_FRAMES ||
        config.stream_generation == 0u ||
        (config.format != DAK_HYR_AUDIO_F32 && config.format != DAK_HYR_AUDIO_S16) ||
        engine->config.sample_rate != config.sample_rate ||
        engine->config.output_channels != config.channels ||
        engine->config.max_frames < config.period_frames) return 0;
    if (config.format == DAK_HYR_AUDIO_S16) {
        needed = period_sample_count(config);
        if (scratch == NULL || scratch_samples < needed) return 0;
    }
    return 1;
}

DakHyrAudioHostStatus dak_hyr_audio_host_init(
    DakHyrAudioHost *host, HyrAudioEngine *engine,
    DakHyrAudioHostConfig config, float *conversion_scratch,
    size_t conversion_scratch_samples) {
    if (host == NULL || !valid_config(engine, config, conversion_scratch,
                                      conversion_scratch_samples))
        return DAK_HYR_AUDIO_HOST_INVALID;
    memset(host, 0, sizeof(*host));
    host->engine = engine;
    host->config = config;
    host->conversion_scratch = conversion_scratch;
    host->conversion_scratch_samples = conversion_scratch_samples;
    atomic_init(&host->state, DAK_HYR_AUDIO_HOST_OPEN);
    atomic_init(&host->callbacks, 0u);
    atomic_init(&host->rendered_frames, 0u);
    atomic_init(&host->silent_frames, 0u);
    atomic_init(&host->stale_callbacks, 0u);
    atomic_init(&host->failed_callbacks, 0u);
    if (!atomic_is_lock_free(&host->state) ||
        !atomic_is_lock_free(&host->callbacks) ||
        !atomic_is_lock_free(&host->rendered_frames) ||
        !atomic_is_lock_free(&host->silent_frames) ||
        !atomic_is_lock_free(&host->stale_callbacks) ||
        !atomic_is_lock_free(&host->failed_callbacks))
        return DAK_HYR_AUDIO_HOST_UNSUPPORTED;
    return DAK_HYR_AUDIO_HOST_OK;
}

DakHyrAudioHostStatus dak_hyr_audio_host_start(DakHyrAudioHost *host) {
    unsigned expected;
    if (host == NULL) return DAK_HYR_AUDIO_HOST_INVALID;
    expected = DAK_HYR_AUDIO_HOST_OPEN;
    if (atomic_compare_exchange_strong_explicit(&host->state, &expected,
            DAK_HYR_AUDIO_HOST_RUNNING, memory_order_release, memory_order_relaxed))
        return DAK_HYR_AUDIO_HOST_OK;
    expected = DAK_HYR_AUDIO_HOST_PAUSED;
    if (atomic_compare_exchange_strong_explicit(&host->state, &expected,
            DAK_HYR_AUDIO_HOST_RUNNING, memory_order_release, memory_order_relaxed))
        return DAK_HYR_AUDIO_HOST_OK;
    return DAK_HYR_AUDIO_HOST_INVALID;
}

DakHyrAudioHostStatus dak_hyr_audio_host_pause(DakHyrAudioHost *host) {
    unsigned expected = DAK_HYR_AUDIO_HOST_RUNNING;
    if (host == NULL) return DAK_HYR_AUDIO_HOST_INVALID;
    if (!atomic_compare_exchange_strong_explicit(&host->state, &expected,
            DAK_HYR_AUDIO_HOST_PAUSED, memory_order_release, memory_order_relaxed))
        return DAK_HYR_AUDIO_HOST_INVALID;
    return DAK_HYR_AUDIO_HOST_OK;
}

DakHyrAudioHostStatus dak_hyr_audio_host_fault(DakHyrAudioHost *host) {
    unsigned state;
    if (host == NULL) return DAK_HYR_AUDIO_HOST_INVALID;
    state = atomic_load_explicit(&host->state, memory_order_relaxed);
    for (;;) {
        if (state == DAK_HYR_AUDIO_HOST_CLOSED) return DAK_HYR_AUDIO_HOST_INVALID;
        if (atomic_compare_exchange_weak_explicit(&host->state, &state,
                DAK_HYR_AUDIO_HOST_FAULTED, memory_order_release, memory_order_relaxed))
            return DAK_HYR_AUDIO_HOST_OK;
    }
}

DakHyrAudioHostStatus dak_hyr_audio_host_close(DakHyrAudioHost *host) {
    unsigned state;
    if (host == NULL) return DAK_HYR_AUDIO_HOST_INVALID;
    state = atomic_exchange_explicit(&host->state, DAK_HYR_AUDIO_HOST_CLOSED,
                                     memory_order_acq_rel);
    return state == DAK_HYR_AUDIO_HOST_CLOSED ? DAK_HYR_AUDIO_HOST_INVALID
                                               : DAK_HYR_AUDIO_HOST_OK;
}

static int16_t float_to_s16(float sample) {
    float scaled;
    if (!isfinite(sample)) return 0;
    if (sample >= 1.0f) return INT16_MAX;
    if (sample <= -1.0f) return INT16_MIN;
    scaled = sample < 0.0f ? sample * 32768.0f : sample * 32767.0f;
    return (int16_t)scaled;
}

DakHyrAudioHostStatus dak_hyr_audio_host_render(
    DakHyrAudioHost *host, uint32_t stream_generation, void *output,
    size_t output_bytes, uint32_t frames) {
    size_t samples, required_bytes;
    unsigned state;
    HyrAudioStatus render_status;
    size_t i;

    if (host == NULL || output == NULL || host->engine == NULL || frames == 0u ||
        frames > host->config.period_frames ||
        frames > host->engine->config.max_frames ||
        (host->config.format != DAK_HYR_AUDIO_F32 &&
         host->config.format != DAK_HYR_AUDIO_S16))
        return DAK_HYR_AUDIO_HOST_INVALID;
    samples = (size_t)frames * (size_t)host->config.channels;
    if (samples > SIZE_MAX / bytes_per_sample(host->config.format))
        return DAK_HYR_AUDIO_HOST_CAPACITY;
    required_bytes = samples * bytes_per_sample(host->config.format);
    if (output_bytes < required_bytes) return DAK_HYR_AUDIO_HOST_CAPACITY;
    (void)atomic_fetch_add_explicit(&host->callbacks, 1u, memory_order_relaxed);

    if (stream_generation != host->config.stream_generation) {
        write_silence(output, required_bytes);
        (void)atomic_fetch_add_explicit(&host->stale_callbacks, 1u, memory_order_relaxed);
        (void)atomic_fetch_add_explicit(&host->silent_frames, frames, memory_order_relaxed);
        return DAK_HYR_AUDIO_HOST_STALE_GENERATION;
    }
    state = atomic_load_explicit(&host->state, memory_order_acquire);
    if (state != DAK_HYR_AUDIO_HOST_RUNNING) {
        write_silence(output, required_bytes);
        (void)atomic_fetch_add_explicit(&host->silent_frames, frames, memory_order_relaxed);
        return DAK_HYR_AUDIO_HOST_NOT_RUNNING;
    }

    if (host->config.format == DAK_HYR_AUDIO_F32) {
        render_status = hyr_audio_render_f32(host->engine, (float *)output,
                                              samples, frames);
    } else {
        int16_t *destination = (int16_t *)output;
        if (host->conversion_scratch == NULL ||
            host->conversion_scratch_samples < samples) {
            write_silence(output, required_bytes);
            (void)atomic_fetch_add_explicit(&host->failed_callbacks, 1u, memory_order_relaxed);
            (void)atomic_fetch_add_explicit(&host->silent_frames, frames, memory_order_relaxed);
            return DAK_HYR_AUDIO_HOST_CAPACITY;
        }
        render_status = hyr_audio_render_f32(host->engine, host->conversion_scratch,
                                               host->conversion_scratch_samples, frames);
        if (render_status == HYR_AUDIO_OK) {
            for (i = 0u; i < samples; ++i)
                destination[i] = float_to_s16(host->conversion_scratch[i]);
        }
    }
    if (render_status != HYR_AUDIO_OK) {
        write_silence(output, required_bytes);
        (void)atomic_fetch_add_explicit(&host->failed_callbacks, 1u, memory_order_relaxed);
        (void)atomic_fetch_add_explicit(&host->silent_frames, frames, memory_order_relaxed);
        return DAK_HYR_AUDIO_HOST_ENGINE_ERROR;
    }
    (void)atomic_fetch_add_explicit(&host->rendered_frames, frames, memory_order_relaxed);
    return DAK_HYR_AUDIO_HOST_OK;
}

DakHyrAudioHostStatus dak_hyr_audio_host_stats_snapshot(
    const DakHyrAudioHost *host, DakHyrAudioHostStats *out_stats) {
    if (host == NULL || out_stats == NULL) return DAK_HYR_AUDIO_HOST_INVALID;
    out_stats->callbacks = atomic_load_explicit(&host->callbacks, memory_order_relaxed);
    out_stats->rendered_frames = atomic_load_explicit(&host->rendered_frames, memory_order_relaxed);
    out_stats->silent_frames = atomic_load_explicit(&host->silent_frames, memory_order_relaxed);
    out_stats->stale_callbacks = atomic_load_explicit(&host->stale_callbacks, memory_order_relaxed);
    out_stats->failed_callbacks = atomic_load_explicit(&host->failed_callbacks, memory_order_relaxed);
    return DAK_HYR_AUDIO_HOST_OK;
}
