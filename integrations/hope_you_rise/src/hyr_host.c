#include "dak/audio/hyr_host.h"

#include <limits.h>
#include <math.h>
#include <string.h>

static size_t bytes_per_sample(DakHyrAudioFormat format) {
    return format == DAK_HYR_AUDIO_F32 ? sizeof(float) : sizeof(int16_t);
}

static int valid_format(DakHyrAudioFormat format) {
    return format == DAK_HYR_AUDIO_F32 || format == DAK_HYR_AUDIO_S16;
}

static int valid_config(DakHyrAudioHostConfig config) {
    return config.sample_rate >= DAK_HYR_AUDIO_MIN_SAMPLE_RATE &&
           config.sample_rate <= DAK_HYR_AUDIO_MAX_SAMPLE_RATE &&
           (config.channels == 1u || config.channels == 2u) &&
           config.period_frames > 0u &&
           config.period_frames <= DAK_HYR_AUDIO_MAX_PERIOD_FRAMES &&
           config.stream_generation != 0u &&
           valid_format(config.output_format);
}

static size_t required_source_bytes(DakHyrPcmSource source, int *valid) {
    uint64_t samples;
    uint64_t bytes;
    *valid = 0;
    if (source.frame_count == 0u || source.channels == 0u ||
        source.frame_count > UINT64_MAX / source.channels ||
        !valid_format(source.format)) return 0u;
    samples = source.frame_count * source.channels;
    if (samples > UINT64_MAX / bytes_per_sample(source.format)) return 0u;
    bytes = samples * bytes_per_sample(source.format);
    if (bytes > SIZE_MAX) return 0u;
    *valid = 1;
    return (size_t)bytes;
}

DakHyrAudioHostStatus dak_hyr_audio_host_init(
    DakHyrAudioHost *host, DakHyrAudioHostConfig config) {
    if (host == NULL || !valid_config(config)) return DAK_HYR_AUDIO_HOST_INVALID;
    memset(host, 0, sizeof(*host));
    host->config = config;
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

DakHyrAudioHostStatus dak_hyr_audio_host_set_source(
    DakHyrAudioHost *host, DakHyrPcmSource source) {
    int valid_bytes;
    size_t required;
    unsigned state;
    if (host == NULL || source.samples == NULL ||
        source.sample_rate != host->config.sample_rate ||
        source.channels != host->config.channels ||
        source.looping > 1u) return DAK_HYR_AUDIO_HOST_INVALID;
    state = atomic_load_explicit(&host->state, memory_order_acquire);
    if (state != DAK_HYR_AUDIO_HOST_OPEN && state != DAK_HYR_AUDIO_HOST_PAUSED)
        return DAK_HYR_AUDIO_HOST_NOT_RUNNING;
    required = required_source_bytes(source, &valid_bytes);
    if (!valid_bytes) return DAK_HYR_AUDIO_HOST_CAPACITY;
    if (source.buffer_bytes < required) return DAK_HYR_AUDIO_HOST_CAPACITY;

    host->source_samples = source.samples;
    host->source_bytes = source.buffer_bytes;
    host->source_frames = source.frame_count;
    host->source_cursor = 0u;
    host->source_format = source.format;
    host->source_looping = source.looping;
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
            DAK_HYR_AUDIO_HOST_PAUSED, memory_order_acq_rel, memory_order_relaxed))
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
                DAK_HYR_AUDIO_HOST_FAULTED, memory_order_acq_rel, memory_order_relaxed))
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

static float read_source_sample(const DakHyrAudioHost *host, size_t sample_index) {
    if (host->source_format == DAK_HYR_AUDIO_F32) {
        const float *samples = (const float *)host->source_samples;
        return isfinite(samples[sample_index]) ? samples[sample_index] : 0.0f;
    }
    return (float)((const int16_t *)host->source_samples)[sample_index] / 32768.0f;
}

static int16_t convert_to_s16(float sample) {
    float scaled;
    if (!isfinite(sample)) return 0;
    if (sample >= 1.0f) return INT16_MAX;
    if (sample <= -1.0f) return INT16_MIN;
    scaled = sample < 0.0f ? sample * 32768.0f : sample * 32767.0f;
    return (int16_t)scaled;
}

static void copy_source_frames(
    const DakHyrAudioHost *host, void *output, uint64_t source_frame,
    uint32_t destination_frame, uint32_t frame_count) {
    const size_t sample_count = (size_t)frame_count * host->config.channels;
    const size_t source_offset =
        (size_t)source_frame * host->config.channels;
    const size_t destination_offset =
        (size_t)destination_frame * host->config.channels;
    uint32_t index;

    if (host->source_format == host->config.output_format) {
        const size_t sample_bytes = bytes_per_sample(host->source_format);
        memcpy((uint8_t *)output + destination_offset * sample_bytes,
               (const uint8_t *)host->source_samples + source_offset * sample_bytes,
               sample_count * sample_bytes);
        return;
    }

    if (host->config.output_format == DAK_HYR_AUDIO_F32) {
        float *destination = (float *)output;
        for (index = 0u; index < sample_count; ++index)
            destination[destination_offset + index] =
                read_source_sample(host, source_offset + index);
        return;
    }

    {
        int16_t *destination = (int16_t *)output;
        for (index = 0u; index < sample_count; ++index)
            destination[destination_offset + index] =
                convert_to_s16(read_source_sample(host, source_offset + index));
    }
}

static void write_silence(void *output, size_t bytes) {
    if (output != NULL && bytes != 0u) memset(output, 0, bytes);
}

DakHyrAudioHostStatus dak_hyr_audio_host_render(
    DakHyrAudioHost *host, uint32_t stream_generation, void *output,
    size_t output_bytes, uint32_t frames) {
    size_t required_bytes;
    uint32_t rendered = 0u;
    unsigned state;
    if (host == NULL || output == NULL || frames == 0u ||
        frames > host->config.period_frames || !valid_format(host->config.output_format))
        return DAK_HYR_AUDIO_HOST_INVALID;
    if ((size_t)frames > SIZE_MAX / host->config.channels ||
        (size_t)frames * host->config.channels >
            SIZE_MAX / bytes_per_sample(host->config.output_format))
        return DAK_HYR_AUDIO_HOST_CAPACITY;
    required_bytes = (size_t)frames * host->config.channels *
                     bytes_per_sample(host->config.output_format);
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
    if (host->source_samples == NULL || host->source_frames == 0u) {
        write_silence(output, required_bytes);
        (void)atomic_fetch_add_explicit(&host->silent_frames, frames, memory_order_relaxed);
        return DAK_HYR_AUDIO_HOST_SOURCE_UNAVAILABLE;
    }

    while (rendered < frames) {
        uint64_t remaining;
        uint32_t block_frames;
        if (host->source_cursor >= host->source_frames) {
            if (host->source_looping == 0u) break;
            host->source_cursor = 0u;
        }
        remaining = host->source_frames - host->source_cursor;
        block_frames = (uint32_t)((remaining < (uint64_t)(frames - rendered))
            ? remaining : (uint64_t)(frames - rendered));
        if (block_frames == 0u) break;
        copy_source_frames(host, output, host->source_cursor, rendered, block_frames);
        host->source_cursor += block_frames;
        rendered += block_frames;
    }

    if (rendered < frames) {
        const size_t sample_offset = (size_t)rendered * host->config.channels;
        const size_t sample_count = (size_t)(frames - rendered) * host->config.channels;
        const size_t sample_bytes = bytes_per_sample(host->config.output_format);
        write_silence((uint8_t *)output + sample_offset * sample_bytes,
                      sample_count * sample_bytes);
        (void)atomic_fetch_add_explicit(&host->silent_frames, frames - rendered,
                                        memory_order_relaxed);
    }
    (void)atomic_fetch_add_explicit(&host->rendered_frames, rendered, memory_order_relaxed);
    return rendered == frames ? DAK_HYR_AUDIO_HOST_OK
                              : DAK_HYR_AUDIO_HOST_SOURCE_FINISHED;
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
