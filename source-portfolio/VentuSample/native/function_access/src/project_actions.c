#include "ivh/function_access.h"
#include "ventu_audio.h"

#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FA_AUDIO_REQUEST_CAP 1200u
#define FA_AUDIO_PATH_CAP 512u

static size_t split_fields(char *text, char **fields, size_t capacity)
{
    size_t count = 0u;
    char *cursor = text;
    if (text == NULL || fields == NULL || capacity == 0u) return 0u;
    fields[count++] = cursor;
    while (*cursor != '\0') {
        if (*cursor == '|') {
            *cursor = '\0';
            if (count >= capacity) return 0u;
            fields[count++] = cursor + 1;
        }
        ++cursor;
    }
    return count;
}

static int parse_unsigned(const char *text, uint64_t *value)
{
    const unsigned char *cursor = (const unsigned char *)text;
    uint64_t parsed = 0u;
    if (text == NULL || value == NULL || *cursor == '\0') return 0;
    while (*cursor != '\0') {
        uint64_t digit;
        if (*cursor < (unsigned char)'0' || *cursor > (unsigned char)'9') return 0;
        digit = (uint64_t)(*cursor - (unsigned char)'0');
        if (parsed > (UINT64_MAX - digit) / 10u) return 0;
        parsed = parsed * 10u + digit;
        ++cursor;
    }
    *value = parsed;
    return 1;
}

static int parse_real(const char *text, double *value)
{
    char *end = NULL;
    double parsed;
    if (text == NULL || text[0] == '\0' || value == NULL) return 0;
    errno = 0;
    parsed = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE || !isfinite(parsed)) return 0;
    *value = parsed;
    return 1;
}

static int path_pair_valid(const char *input_path, const char *output_path)
{
    if (input_path == NULL || output_path == NULL ||
        input_path[0] == '\0' || output_path[0] == '\0' ||
        strlen(input_path) >= FA_AUDIO_PATH_CAP ||
        strlen(output_path) >= FA_AUDIO_PATH_CAP ||
        strcmp(input_path, output_path) == 0) return 0;
    return 1;
}

int fa_project_action_available(const char *id)
{
    return id != NULL &&
        (strcmp(id, "wav-inspect") == 0 ||
         strcmp(id, "tone-generate") == 0 ||
         strcmp(id, "wav-process") == 0);
}

static fa_action_result inspect_wav(const char *path, char *output,
                                    size_t output_capacity)
{
    ventu_audio_buffer audio = {NULL, 0u, 0u, 0u};
    ventu_audio_stats stats;
    if (path[0] == '\0') {
        (void)snprintf(output, output_capacity,
                       "Usage: run wav-inspect <path-to-pcm16-wav>");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (ventu_audio_load_wav(path, &audio) != 0) {
        (void)snprintf(output, output_capacity,
            "WAV import failed. The C reader accepts bounded RIFF/WAVE PCM16 mono/stereo files.");
        return FA_ACTION_FAILED;
    }
    if (ventu_audio_measure(&audio, &stats) != 0) {
        ventu_audio_free(&audio);
        (void)snprintf(output, output_capacity, "Audio measurement rejected the loaded buffer.");
        return FA_ACTION_FAILED;
    }
    (void)snprintf(output, output_capacity,
        "WAV inspection completed (read-only).\n"
        "Frames: %zu\nSample rate: %u Hz\nChannels: %u\n"
        "Peak: %.6f\nRMS: %.6f\nDC: %.6f\nCrest: %.2f dB\n"
        "Clipped samples: %zu\nThe source file was not modified.",
        audio.frames, audio.sample_rate, audio.channels, stats.peak,
        stats.rms, stats.dc, stats.crest_db, stats.clipped_samples);
    ventu_audio_free(&audio);
    return FA_ACTION_OK;
}

static fa_action_result generate_tone(const char *request, char *output,
                                      size_t output_capacity)
{
    char buffer[FA_AUDIO_REQUEST_CAP];
    char *fields[5];
    uint64_t sample_rate;
    uint64_t channels;
    double frequency;
    double seconds;
    ventu_audio_buffer audio = {NULL, 0u, 0u, 0u};
    ventu_audio_stats stats;
    size_t field_count;

    if (strlen(request) >= sizeof(buffer)) return FA_ACTION_INVALID_ARGUMENT;
    memcpy(buffer, request, strlen(request) + 1u);
    field_count = split_fields(buffer, fields, 5u);
    if (field_count != 5u ||
        !parse_unsigned(fields[1], &sample_rate) ||
        !parse_unsigned(fields[2], &channels) ||
        !parse_real(fields[3], &frequency) ||
        !parse_real(fields[4], &seconds) ||
        sample_rate > UINT32_MAX || channels > UINT32_MAX ||
        strlen(fields[0]) >= FA_AUDIO_PATH_CAP || fields[0][0] == '\0') {
        (void)snprintf(output, output_capacity,
            "Usage: tone-generate output.wav|sample_rate|channels|frequency_hz|seconds");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (ventu_audio_generate_tone(&audio, (unsigned)sample_rate,
                                  (unsigned)channels, frequency, seconds) != 0) {
        (void)snprintf(output, output_capacity,
            "Tone request rejected. Limits: 8-192 kHz, mono/stereo, below Nyquist, 0-30 seconds.");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (ventu_audio_measure(&audio, &stats) != 0 ||
        ventu_audio_write_wav_new(fields[0], &audio) != 0) {
        ventu_audio_free(&audio);
        (void)snprintf(output, output_capacity,
            "Tone export failed. Destination must be a new file and the buffer must be valid.");
        return FA_ACTION_FAILED;
    }
    (void)snprintf(output, output_capacity,
        "Native C tone generated.\nPath: %s\nFrames: %zu\nRate: %u Hz\n"
        "Channels: %u\nPeak: %.6f\nRMS: %.6f\n"
        "Output is PCM16 WAV; existing destinations are never replaced.",
        fields[0], audio.frames, audio.sample_rate, audio.channels,
        stats.peak, stats.rms);
    ventu_audio_free(&audio);
    return FA_ACTION_OK;
}

static fa_action_result process_wav(const char *request, char *output,
                                    size_t output_capacity)
{
    char buffer[FA_AUDIO_REQUEST_CAP];
    char *fields[5];
    size_t field_count;
    double first_value;
    double second_value = 0.0;
    ventu_audio_buffer audio = {NULL, 0u, 0u, 0u};
    ventu_audio_stats stats;
    int operation_status = -1;

    if (strlen(request) >= sizeof(buffer)) return FA_ACTION_INVALID_ARGUMENT;
    memcpy(buffer, request, strlen(request) + 1u);
    field_count = split_fields(buffer, fields, 5u);
    if ((field_count != 4u && field_count != 5u) ||
        !path_pair_valid(fields[0], fields[1]) ||
        !parse_real(fields[3], &first_value) ||
        (field_count == 5u && !parse_real(fields[4], &second_value))) {
        (void)snprintf(output, output_capacity,
            "Usage: wav-process input.wav|new-output.wav|gain/lowpass/compressor/saturation|value|optional_ratio");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strcmp(fields[2], "compressor") == 0) {
        if (field_count != 5u) return FA_ACTION_INVALID_ARGUMENT;
    } else if (field_count != 4u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }

    if (ventu_audio_load_wav(fields[0], &audio) != 0) {
        (void)snprintf(output, output_capacity,
            "Input rejected. WAV processing accepts bounded PCM16 mono/stereo RIFF/WAVE.");
        return FA_ACTION_FAILED;
    }
    if (strcmp(fields[2], "gain") == 0) {
        operation_status = ventu_audio_apply_gain(&audio, first_value);
    } else if (strcmp(fields[2], "lowpass") == 0) {
        operation_status = ventu_audio_apply_lowpass(&audio, first_value);
    } else if (strcmp(fields[2], "compressor") == 0) {
        operation_status = ventu_audio_apply_compressor(&audio, first_value, second_value);
    } else if (strcmp(fields[2], "saturation") == 0) {
        operation_status = ventu_audio_apply_saturation(&audio, first_value);
    } else {
        ventu_audio_free(&audio);
        (void)snprintf(output, output_capacity,
            "Unsupported operation. Use gain, lowpass, compressor or saturation.");
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (operation_status != 0 || ventu_audio_measure(&audio, &stats) != 0 ||
        ventu_audio_write_wav_new(fields[1], &audio) != 0) {
        ventu_audio_free(&audio);
        (void)snprintf(output, output_capacity,
            "WAV processing rejected or export failed. Check operation parameters and use a new output path.");
        return FA_ACTION_FAILED;
    }
    (void)snprintf(output, output_capacity,
        "Native C offline WAV processing completed.\nOperation: %s\nOutput: %s\n"
        "Frames: %zu\nRate: %u Hz\nChannels: %u\nPeak: %.6f\nRMS: %.6f\n"
        "Input was preserved; output was created as a new PCM16 WAV.",
        fields[2], fields[1], audio.frames, audio.sample_rate,
        audio.channels, stats.peak, stats.rms);
    ventu_audio_free(&audio);
    return FA_ACTION_OK;
}

fa_action_result fa_project_action(const char *id, const char *request,
                                   char *output, size_t output_capacity)
{
    if (id == NULL || request == NULL || output == NULL || output_capacity == 0u) {
        return FA_ACTION_INVALID_ARGUMENT;
    }
    if (strcmp(id, "wav-inspect") == 0) return inspect_wav(request, output, output_capacity);
    if (strcmp(id, "tone-generate") == 0) return generate_tone(request, output, output_capacity);
    if (strcmp(id, "wav-process") == 0) return process_wav(request, output, output_capacity);
    return FA_ACTION_NOT_AVAILABLE;
}
