#include "audio_dsp.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    double b0;
    double b1;
    double b2;
    double a1;
    double a2;
} biquad_coefficients;

typedef struct {
    double z1;
    double z2;
} biquad_state;

typedef struct {
    double selected_energy;
    double momentary_lufs;
    double short_term_lufs;
    uint32_t total_blocks;
    uint32_t selected_blocks;
    uint32_t momentary_valid;
    uint32_t short_term_valid;
} loudness_scan;

/* ITU-R BS.1770-5 Annex 1 coefficients at 48 kHz. */
static const biquad_coefficients k_shelf = {
    1.53512485958697, -2.69169618940638, 1.19839281085285,
    -1.69065929318241, 0.73248077421585
};
static const biquad_coefficients k_highpass = {
    1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621
};

static double biquad_process(
    double input,
    const biquad_coefficients *coefficients,
    biquad_state *state
) {
    const double output = coefficients->b0 * input + state->z1;
    state->z1 = coefficients->b1 * input
        - coefficients->a1 * output + state->z2;
    state->z2 = coefficients->b2 * input - coefficients->a2 * output;
    return output;
}

static double loudness_from_energy(double energy) {
    if (!(energy > 0.0) || !isfinite(energy)) return -INFINITY;
    return -0.691 + 10.0 * log10(energy);
}

static int scan_audio(
    const pytyliki_audio_buffer_view_v1 *audio,
    double gate_lufs,
    loudness_scan *scan
) {
    double chunk_ring[4] = {0.0, 0.0, 0.0, 0.0};
    biquad_state shelf[PYTYLIKI_AUDIO_DSP_MAX_CHANNELS] = {{0.0, 0.0}, {0.0, 0.0}};
    biquad_state highpass[PYTYLIKI_AUDIO_DSP_MAX_CHANNELS] = {{0.0, 0.0}, {0.0, 0.0}};
    double rolling_block_energy = 0.0;
    double current_chunk_energy = 0.0;
    double momentary_energy = 0.0;
    double short_term_energy = 0.0;
    const uint64_t momentary_start = audio->frames > PYTYLIKI_AUDIO_LOUDNESS_WINDOW_FRAMES
        ? audio->frames - PYTYLIKI_AUDIO_LOUDNESS_WINDOW_FRAMES : 0u;
    const uint64_t short_term_start = audio->frames > PYTYLIKI_AUDIO_LOUDNESS_SHORT_TERM_FRAMES
        ? audio->frames - PYTYLIKI_AUDIO_LOUDNESS_SHORT_TERM_FRAMES : 0u;
    uint64_t frame;

    memset(scan, 0, sizeof(*scan));
    for (frame = 0u; frame < audio->frames; ++frame) {
        const uint64_t offset = frame * audio->channels;
        const double input[PYTYLIKI_AUDIO_DSP_MAX_CHANNELS] = {
            (double)audio->samples[offset],
            audio->channels == 2u ? (double)audio->samples[offset + 1u] : 0.0
        };
        double frame_energy = 0.0;
        uint32_t channel;

        for (channel = 0u; channel < audio->channels; ++channel) {
            double filtered;
            if (!isfinite(input[channel])) return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;
            filtered = biquad_process(input[channel], &k_shelf, &shelf[channel]);
            filtered = biquad_process(filtered, &k_highpass, &highpass[channel]);
            frame_energy += filtered * filtered;
        }

        if (!isfinite(frame_energy)) return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;
        if (frame >= momentary_start) momentary_energy += frame_energy;
        if (frame >= short_term_start) short_term_energy += frame_energy;
        current_chunk_energy += frame_energy;

        if ((frame + 1u) % PYTYLIKI_AUDIO_LOUDNESS_HOP_FRAMES == 0u) {
            const uint64_t chunk_index = (frame + 1u)
                / PYTYLIKI_AUDIO_LOUDNESS_HOP_FRAMES - 1u;
            const uint32_t slot = (uint32_t)(chunk_index % 4u);

            if (chunk_index >= 4u) rolling_block_energy -= chunk_ring[slot];
            chunk_ring[slot] = current_chunk_energy;
            rolling_block_energy += current_chunk_energy;
            current_chunk_energy = 0.0;

            if (chunk_index >= 3u) {
                const double block_energy = rolling_block_energy
                    / (double)PYTYLIKI_AUDIO_LOUDNESS_WINDOW_FRAMES;
                const double block_lufs = loudness_from_energy(block_energy);

                if (scan->total_blocks >= PYTYLIKI_AUDIO_LOUDNESS_MAX_BLOCKS)
                    return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;
                ++scan->total_blocks;
                if (block_lufs >= gate_lufs) {
                    scan->selected_energy += block_energy;
                    ++scan->selected_blocks;
                }
            }
        }
    }

    if (audio->frames >= PYTYLIKI_AUDIO_LOUDNESS_WINDOW_FRAMES) {
        const double energy = momentary_energy
            / (double)PYTYLIKI_AUDIO_LOUDNESS_WINDOW_FRAMES;
        const double lufs = loudness_from_energy(energy);
        if (isfinite(lufs)) {
            scan->momentary_lufs = lufs;
            scan->momentary_valid = 1u;
        }
    }

    if (audio->frames >= PYTYLIKI_AUDIO_LOUDNESS_SHORT_TERM_FRAMES) {
        const double energy = short_term_energy
            / (double)PYTYLIKI_AUDIO_LOUDNESS_SHORT_TERM_FRAMES;
        const double lufs = loudness_from_energy(energy);
        if (isfinite(lufs)) {
            scan->short_term_lufs = lufs;
            scan->short_term_valid = 1u;
        }
    }

    return PYTYLIKI_AUDIO_LOUDNESS_OK;
}

int32_t pytyliki_audio_loudness_analyze_v1(
    const pytyliki_audio_buffer_view_v1 *audio,
    pytyliki_audio_loudness_v1 *report
) {
    loudness_scan absolute_scan;
    loudness_scan relative_scan;
    pytyliki_audio_loudness_v1 result = {0};
    double absolute_lufs;
    double relative_gate;

    if (audio == NULL || report == NULL || audio->samples == NULL
        || audio->frames == 0u || audio->frames > PYTYLIKI_AUDIO_DSP_MAX_FRAMES
        || audio->sample_rate != PYTYLIKI_AUDIO_LOUDNESS_SAMPLE_RATE
        || audio->channels == 0u || audio->channels > PYTYLIKI_AUDIO_DSP_MAX_CHANNELS
        || audio->frames > UINT64_MAX / audio->channels) {
        return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;
    }

    if (scan_audio(audio, -70.0, &absolute_scan) != PYTYLIKI_AUDIO_LOUDNESS_OK)
        return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;

    result.struct_size = (uint32_t)sizeof(result);
    result.abi_version = PYTYLIKI_AUDIO_LOUDNESS_ABI_VERSION;
    result.sample_rate = audio->sample_rate;
    result.channels = audio->channels;
    result.frames = audio->frames;
    result.integrated_blocks_total = absolute_scan.total_blocks;
    result.momentary_lufs = absolute_scan.momentary_lufs;
    result.short_term_lufs = absolute_scan.short_term_lufs;
    result.momentary_valid = absolute_scan.momentary_valid;
    result.short_term_valid = absolute_scan.short_term_valid;

    if (absolute_scan.selected_blocks > 0u) {
        absolute_lufs = loudness_from_energy(
            absolute_scan.selected_energy / (double)absolute_scan.selected_blocks);
        relative_gate = fmax(-70.0, absolute_lufs - 10.0);
        if (!isfinite(absolute_lufs)
            || scan_audio(audio, relative_gate, &relative_scan)
                != PYTYLIKI_AUDIO_LOUDNESS_OK) {
            return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;
        }
        if (relative_scan.total_blocks != absolute_scan.total_blocks)
            return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;
        result.integrated_blocks_used = relative_scan.selected_blocks;
        if (relative_scan.selected_blocks > 0u) {
            result.integrated_lufs = loudness_from_energy(
                relative_scan.selected_energy / (double)relative_scan.selected_blocks);
            if (!isfinite(result.integrated_lufs))
                return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;
            result.integrated_valid = 1u;
        }
    }

    *report = result;
    return PYTYLIKI_AUDIO_LOUDNESS_OK;
}

static int report_valid_for_json(const pytyliki_audio_loudness_v1 *report) {
    if (report == NULL || report->struct_size != sizeof(*report)
        || report->abi_version != PYTYLIKI_AUDIO_LOUDNESS_ABI_VERSION
        || report->sample_rate != PYTYLIKI_AUDIO_LOUDNESS_SAMPLE_RATE
        || report->channels == 0u || report->channels > PYTYLIKI_AUDIO_DSP_MAX_CHANNELS
        || report->frames == 0u || report->frames > PYTYLIKI_AUDIO_DSP_MAX_FRAMES
        || report->integrated_blocks_total > PYTYLIKI_AUDIO_LOUDNESS_MAX_BLOCKS
        || report->integrated_blocks_used > report->integrated_blocks_total
        || report->momentary_valid > 1u || report->short_term_valid > 1u
        || report->integrated_valid > 1u || report->reserved != 0u) {
        return 0;
    }
    if ((report->momentary_valid && (report->frames < PYTYLIKI_AUDIO_LOUDNESS_WINDOW_FRAMES
            || !isfinite(report->momentary_lufs) || fabs(report->momentary_lufs) > 1000.0))
        || (!report->momentary_valid && report->momentary_lufs != 0.0)) return 0;
    if ((report->short_term_valid && (report->frames < PYTYLIKI_AUDIO_LOUDNESS_SHORT_TERM_FRAMES
            || !isfinite(report->short_term_lufs) || fabs(report->short_term_lufs) > 1000.0))
        || (!report->short_term_valid && report->short_term_lufs != 0.0)) return 0;
    if ((report->integrated_valid && (report->integrated_blocks_used == 0u
            || !isfinite(report->integrated_lufs) || report->integrated_lufs < -70.001
            || report->integrated_lufs > 1000.0))
        || (!report->integrated_valid && (report->integrated_lufs != 0.0
            || report->integrated_blocks_used != 0u))) return 0;
    return 1;
}

int32_t pytyliki_audio_loudness_json_v1(
    const pytyliki_audio_loudness_v1 *report,
    char *output,
    uint64_t capacity,
    uint64_t *written
) {
    char json[512];
    int length;
    long long momentary;
    long long short_term;
    long long integrated;

    if (!report_valid_for_json(report) || output == NULL || written == NULL)
        return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;

    momentary = report->momentary_valid ? llround(report->momentary_lufs * 1000.0) : 0;
    short_term = report->short_term_valid ? llround(report->short_term_lufs * 1000.0) : 0;
    integrated = report->integrated_valid ? llround(report->integrated_lufs * 1000.0) : 0;
    length = snprintf(json, sizeof(json),
        "{\"schema\":\"pytyliki.audio-loudness.v1\","
        "\"algorithm\":\"itu-r.bs.1770-5\",\"mode\":\"ebu-r128\","
        "\"sample_rate\":%u,\"channels\":%u,\"frames\":%llu,"
        "\"momentary_valid\":%s,\"momentary_lufs_milli\":%lld,"
        "\"short_term_valid\":%s,\"short_term_lufs_milli\":%lld,"
        "\"integrated_valid\":%s,\"integrated_lufs_milli\":%lld,"
        "\"integrated_blocks_total\":%u,\"integrated_blocks_used\":%u}",
        report->sample_rate, report->channels, (unsigned long long)report->frames,
        report->momentary_valid ? "true" : "false", momentary,
        report->short_term_valid ? "true" : "false", short_term,
        report->integrated_valid ? "true" : "false", integrated,
        report->integrated_blocks_total, report->integrated_blocks_used);

    if (length < 0 || (size_t)length >= sizeof(json))
        return PYTYLIKI_AUDIO_LOUDNESS_INVALID_ARGUMENT;
    if (capacity <= (uint64_t)length)
        return PYTYLIKI_AUDIO_LOUDNESS_BUFFER_TOO_SMALL;

    memcpy(output, json, (size_t)length + 1u);
    *written = (uint64_t)length;
    return PYTYLIKI_AUDIO_LOUDNESS_OK;
}
