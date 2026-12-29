#if !defined(_WIN32)
#define _FILE_OFFSET_BITS 64
#define _POSIX_C_SOURCE 200809L
#endif

#include "ventu_audio.h"
#include <math.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#if defined(_WIN32)
#include <io.h>
#else
#include <sys/types.h>
#endif
#define PL_PI 3.14159265358979323846
static int audio_valid(const ventu_audio_buffer *audio) {
    size_t sample_count;

    if (audio == NULL || audio->samples == NULL || audio->frames == 0u ||
        audio->channels == 0u || audio->sample_rate == 0u) {
        return 0;
    }
    if ((uintmax_t)audio->frames >
        (uintmax_t)SIZE_MAX / (uintmax_t)audio->channels) {
        return 0;
    }

    sample_count = audio->frames * (size_t)audio->channels;
    if (sample_count > SIZE_MAX / sizeof(*audio->samples)) return 0;

    for (size_t index = 0u; index < sample_count; ++index) {
        if (!isfinite((double)audio->samples[index])) return 0;
    }
    return 1;
}
static uint16_t read_u16(const unsigned char*p){return(uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t read_u32(const unsigned char*p){return(uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void write_u16(FILE*f,uint16_t v){fputc((int)(v&255u),f);fputc((int)(v>>8),f);}
static void write_u32(FILE*f,uint32_t v){write_u16(f,(uint16_t)(v&65535u));write_u16(f,(uint16_t)(v>>16));}
static FILE *open_binary_file(const char *path, const char *mode) {
#if defined(_MSC_VER)
    FILE *file = NULL;
    if (fopen_s(&file, path, mode) != 0) return NULL;
    return file;
#else
    return fopen(path, mode);
#endif
}
void ventu_audio_free(ventu_audio_buffer*a){if(!a)return;free(a->samples);memset(a,0,sizeof(*a));}
int ventu_audio_generate_tone(
    ventu_audio_buffer *audio,
    unsigned sample_rate,
    unsigned channels,
    double frequency_hz,
    double seconds
) {
    long double frame_count;
    uintmax_t maximum_frames;
    size_t frames;
    size_t sample_count;
    float *samples;

    if (audio == NULL || sample_rate == 0u || channels == 0u ||
        !isfinite(frequency_hz) || !isfinite(seconds) ||
        frequency_hz <= 0.0 ||
        frequency_hz >= (double)sample_rate * 0.5 ||
        seconds <= 0.0) {
        return -1;
    }

    maximum_frames = (uintmax_t)SIZE_MAX /
        (uintmax_t)sizeof(*samples) / (uintmax_t)channels;
    frame_count = (long double)sample_rate * (long double)seconds;
    if (!isfinite(frame_count) || frame_count < 1.0L ||
        frame_count > (long double)maximum_frames) {
        return -1;
    }

    frames = (size_t)frame_count;
    if (frames == 0u) return -1;
    sample_count = frames * (size_t)channels;
    samples = (float *)malloc(sample_count * sizeof(*samples));
    if (samples == NULL) return -2;

    for (size_t frame = 0u; frame < frames; ++frame) {
        const float sample = (float)(
            0.7 * sin(2.0 * PL_PI * frequency_hz * (double)frame /
                      (double)sample_rate)
        );
        for (unsigned channel = 0u; channel < channels; ++channel) {
            samples[frame * (size_t)channels + (size_t)channel] = sample;
        }
    }

    ventu_audio_free(audio);
    audio->samples = samples;
    audio->frames = frames;
    audio->sample_rate = sample_rate;
    audio->channels = channels;
    return 0;
}

static int seek_file(FILE *file, int64_t offset, int origin) {
#if defined(_WIN32)
    return _fseeki64(file, offset, origin);
#else
    const off_t position = (off_t)offset;
    if ((int64_t)position != offset) return -1;
    return fseeko(file, position, origin);
#endif
}

static int64_t tell_file(FILE *file) {
#if defined(_WIN32)
    return (int64_t)_ftelli64(file);
#else
    const off_t position = ftello(file);
    if (position < 0) return -1;
    if ((uintmax_t)position > (uintmax_t)INT64_MAX) return -1;
    return (int64_t)position;
#endif
}

int ventu_audio_load_wav(const char *path, ventu_audio_buffer *audio) {
    FILE *file;
    unsigned char header[12];
    uint32_t riff_size;
    uint64_t riff_end;
    int64_t file_size;
    uint32_t byte_rate = 0u;
    unsigned format = 0u;
    unsigned channels = 0u;
    unsigned rate = 0u;
    unsigned bits = 0u;
    unsigned align = 0u;
    unsigned char *pcm = NULL;
    size_t data_size = 0u;
    int result = -2;

    if (path == NULL || audio == NULL) return -1;
    file = open_binary_file(path, "rb");
    if (file == NULL) return -1;

    if (seek_file(file, 0, SEEK_END) != 0 ||
        (file_size = tell_file(file)) < 0 ||
        seek_file(file, 0, SEEK_SET) != 0 ||
        file_size < 12) {
        fclose(file);
        return -2;
    }
    if (fread(header, 1u, sizeof(header), file) != sizeof(header) ||
        memcmp(header, "RIFF", 4u) != 0 ||
        memcmp(header + 8u, "WAVE", 4u) != 0) {
        fclose(file);
        return -2;
    }

    riff_size = read_u32(header + 4u);
    riff_end = UINT64_C(8) + (uint64_t)riff_size;
    if (riff_size < 4u || riff_end > (uint64_t)file_size ||
        seek_file(file, 12, SEEK_SET) != 0) {
        fclose(file);
        return -2;
    }

    while (1) {
        unsigned char chunk[8];
        uint32_t chunk_size;
        size_t chunk_size_native;
        uint64_t padded_size;
        int64_t chunk_position = tell_file(file);

        if (chunk_position < 0 ||
            (uint64_t)chunk_position > riff_end) {
            goto malformed;
        }
        if ((uint64_t)chunk_position == riff_end) break;
        if (riff_end - (uint64_t)chunk_position < sizeof(chunk) ||
            fread(chunk, 1u, sizeof(chunk), file) != sizeof(chunk)) {
            goto malformed;
        }

        chunk_size = read_u32(chunk + 4u);
        chunk_size_native = (size_t)chunk_size;
        if ((uint32_t)chunk_size_native != chunk_size) {
            result = -3;
            goto cleanup;
        }
        padded_size = (uint64_t)chunk_size + (uint64_t)(chunk_size & 1u);
        chunk_position = tell_file(file);
        if (chunk_position < 0 ||
            (uint64_t)chunk_position > riff_end ||
            padded_size > riff_end - (uint64_t)chunk_position) {
            goto malformed;
        }

        if (memcmp(chunk, "fmt ", 4u) == 0) {
            unsigned char fmt[40];
            size_t take = chunk_size_native < sizeof(fmt)
                ? chunk_size_native : sizeof(fmt);

            if (format != 0u || take < 16u ||
                fread(fmt, 1u, take, file) != take) {
                goto malformed;
            }
            format = read_u16(fmt);
            channels = read_u16(fmt + 2u);
            rate = read_u32(fmt + 4u);
            byte_rate = read_u32(fmt + 8u);
            align = read_u16(fmt + 12u);
            bits = read_u16(fmt + 14u);
            if (chunk_size_native > take &&
                seek_file(file, (int64_t)(chunk_size_native - take),
                          SEEK_CUR) != 0) {
                goto malformed;
            }
        } else if (memcmp(chunk, "data", 4u) == 0) {
            if (pcm != NULL) goto malformed;
            pcm = (unsigned char *)malloc(
                chunk_size_native != 0u ? chunk_size_native : 1u
            );
            if (pcm == NULL) {
                result = -4;
                goto cleanup;
            }
            if (fread(pcm, 1u, chunk_size_native, file) !=
                chunk_size_native) {
                goto malformed;
            }
            data_size = chunk_size_native;
        } else if (seek_file(file, (int64_t)chunk_size, SEEK_CUR) != 0) {
            goto malformed;
        }

        if ((chunk_size & 1u) != 0u && fgetc(file) == EOF) goto malformed;
        if (format != 0u && pcm != NULL) break;
    }

    if (fclose(file) != 0) {
        free(pcm);
        return -2;
    }
    file = NULL;

    if (format != 1u || bits != 16u || channels == 0u || rate == 0u ||
        align != channels * 2u ||
        (uint64_t)rate * (uint64_t)align > UINT32_MAX ||
        byte_rate != (uint32_t)((uint64_t)rate * (uint64_t)align) ||
        pcm == NULL || data_size == 0u || data_size % align != 0u) {
        free(pcm);
        return -5;
    }

    {
        const size_t frames = data_size / (size_t)align;
        size_t sample_count;
        float *samples;

        if (frames == 0u ||
            (uintmax_t)frames >
                (uintmax_t)SIZE_MAX / (uintmax_t)channels / sizeof(float)) {
            free(pcm);
            return -3;
        }
        sample_count = frames * (size_t)channels;
        samples = (float *)malloc(sample_count * sizeof(*samples));
        if (samples == NULL) {
            free(pcm);
            return -4;
        }

        for (size_t index = 0u; index < sample_count; ++index) {
            const int16_t value = (int16_t)read_u16(pcm + index * 2u);
            samples[index] = (float)((double)value / 32768.0);
        }

        free(pcm);
        ventu_audio_free(audio);
        audio->samples = samples;
        audio->frames = frames;
        audio->sample_rate = rate;
        audio->channels = channels;
    }
    return 0;

malformed:
    result = -2;
cleanup:
    free(pcm);
    if (file != NULL) fclose(file);
    return result;
}

int ventu_audio_write_wav(
    const char *path,
    const ventu_audio_buffer *audio
) {
    FILE *file;
    size_t sample_count;
    size_t data_bytes;
    uint16_t block_align;
    uint32_t wav_sample_rate;
    uint64_t byte_rate;
    int failed = 0;

    if (path == NULL || !audio_valid(audio) ||
        audio->channels > (unsigned)(UINT16_MAX / 2u)) {
        return -1;
    }

    wav_sample_rate = (uint32_t)audio->sample_rate;
    if ((unsigned)wav_sample_rate != audio->sample_rate) return -2;

    sample_count = audio->frames * (size_t)audio->channels;
    if (sample_count > (SIZE_MAX / 2u)) return -2;
    data_bytes = sample_count * 2u;
    if (data_bytes > (size_t)(UINT32_MAX - 36u)) return -2;

    block_align = (uint16_t)(audio->channels * 2u);
    byte_rate = (uint64_t)audio->sample_rate * (uint64_t)block_align;
    if (byte_rate > UINT32_MAX) return -2;

    file = open_binary_file(path, "wb");
    if (file == NULL) return -1;

    failed |= fwrite("RIFF", 1u, 4u, file) != 4u;
    write_u32(file, (uint32_t)(36u + data_bytes));
    failed |= fwrite("WAVEfmt ", 1u, 8u, file) != 8u;
    write_u32(file, 16u);
    write_u16(file, 1u);
    write_u16(file, (uint16_t)audio->channels);
    write_u32(file, wav_sample_rate);
    write_u32(file, (uint32_t)byte_rate);
    write_u16(file, block_align);
    write_u16(file, 16u);
    failed |= fwrite("data", 1u, 4u, file) != 4u;
    write_u32(file, (uint32_t)data_bytes);

    for (size_t index = 0u; index < sample_count; ++index) {
        double sample = audio->samples[index];
        long value;

        if (sample > 1.0) sample = 1.0;
        if (sample < -1.0) sample = -1.0;
        value = (long)lrint(sample * 32767.0);
        if (value > 32767) value = 32767;
        if (value < -32768) value = -32768;
        write_u16(file, (uint16_t)(int16_t)value);
    }

    failed |= ferror(file) != 0;
    if (fclose(file) != 0) failed = 1;
    return failed ? -1 : 0;
}

int ventu_audio_apply_gain(ventu_audio_buffer*a,double db){if(!audio_valid(a)||!isfinite(db)||db< -60.0||db>24.0)return -1;double g=pow(10.0,db/20.0);size_t n=a->frames*a->channels;for(size_t i=0;i<n;i++){double y=(double)a->samples[i]*g;if(!isfinite(y)||fabs(y)>(double)FLT_MAX)return -1;}for(size_t i=0;i<n;i++)a->samples[i]=(float)((double)a->samples[i]*g);return 0;}
int ventu_audio_apply_lowpass(ventu_audio_buffer*a,double cutoff){if(!audio_valid(a)||!isfinite(cutoff)||cutoff<=0.0||cutoff>=a->sample_rate*0.49)return -1;double alpha=1.0-exp(-2.0*PL_PI*cutoff/(double)a->sample_rate);for(unsigned c=0;c<a->channels;c++){double y=0.0;for(size_t i=0;i<a->frames;i++){size_t k=i*a->channels+c;y+=alpha*((double)a->samples[k]-y);a->samples[k]=(float)y;}}return 0;}
int ventu_audio_apply_compressor(ventu_audio_buffer*a,double db,double ratio){if(!audio_valid(a)||!isfinite(db)||!isfinite(ratio)||db< -60.0||db>0.0||ratio<1.0||ratio>20.0)return -1;double threshold=pow(10.0,db/20.0);size_t n=a->frames*a->channels;for(size_t i=0;i<n;i++){double x=a->samples[i],ax=fabs(x);if(ax>threshold){double compressed=threshold*pow(ax/threshold,1.0/ratio);a->samples[i]=(float)copysign(compressed,x);}}return 0;}
int ventu_audio_apply_saturation(ventu_audio_buffer*a,double drive){if(!audio_valid(a)||!isfinite(drive)||drive<0.1||drive>12.0)return -1;double norm=tanh(drive);size_t n=a->frames*a->channels;for(size_t i=0;i<n;i++)a->samples[i]=(float)(tanh((double)a->samples[i]*drive)/norm);return 0;}

static int waveform_ranges_overlap(const void *left, size_t left_size,
                                   const void *right, size_t right_size) {
    const uintptr_t left_start = (uintptr_t)left;
    const uintptr_t right_start = (uintptr_t)right;
    if (left_size > UINTPTR_MAX - left_start ||
        right_size > UINTPTR_MAX - right_start) return 1;
    return left_start < right_start + right_size &&
           right_start < left_start + left_size;
}

int ventu_audio_build_waveform(const ventu_audio_buffer *audio, size_t columns,
                               float *minimum, float *maximum) {
    size_t sample_count;
    size_t sample_bytes;
    size_t output_bytes;

    if (!audio_valid(audio) || minimum == NULL || maximum == NULL ||
        minimum == maximum || columns == 0u || columns > 4096u ||
        columns > audio->frames) return -1;

    sample_count = audio->frames * (size_t)audio->channels;
    sample_bytes = sample_count * sizeof(float);
    output_bytes = columns * sizeof(float);
    if (waveform_ranges_overlap(minimum, output_bytes, maximum, output_bytes) ||
        waveform_ranges_overlap(minimum, output_bytes, audio->samples, sample_bytes) ||
        waveform_ranges_overlap(maximum, output_bytes, audio->samples, sample_bytes)) {
        return -1;
    }

    for (size_t column = 0u; column < columns; ++column) {
        const size_t whole_frames = audio->frames / columns;
        const size_t remainder_frames = audio->frames % columns;
        const size_t first_frame = column * whole_frames +
            (column * remainder_frames) / columns;
        const size_t next_column = column + 1u;
        const size_t end_frame = next_column * whole_frames +
            (next_column * remainder_frames) / columns;
        float low = 1.0f;
        float high = -1.0f;

        for (size_t frame = first_frame; frame < end_frame; ++frame) {
            for (unsigned channel = 0u; channel < audio->channels; ++channel) {
                const float sample =
                    audio->samples[frame * (size_t)audio->channels + channel];
                if (sample < low) low = sample;
                if (sample > high) high = sample;
            }
        }
        minimum[column] = low;
        maximum[column] = high;
    }
    return 0;
}

int ventu_audio_measure(const ventu_audio_buffer*a,ventu_audio_stats*s){if(!audio_valid(a)||!s)return -1;memset(s,0,sizeof(*s));size_t n=a->frames*a->channels;double sum=0.0,squares=0.0;for(size_t i=0;i<n;i++){double x=a->samples[i],ax=fabs(x);if(ax>s->peak)s->peak=ax;if(ax>=1.0)s->clipped_samples++;sum+=x;squares+=x*x;}s->dc=sum/(double)n;s->rms=sqrt(squares/(double)n);s->crest_db=s->rms>0.0?20.0*log10(s->peak/s->rms):0.0;return 0;}


int ventu_audio_analyze_reference(const ventu_audio_buffer *audio,
                                  ventu_audio_reference_stats *stats) {
    double low_alpha, mid_alpha;
    double low_state = 0.0, mid_state = 0.0;
    double low_energy = 0.0, mid_energy = 0.0, high_energy = 0.0;
    double total_energy = 0.0;
    double previous_window_rms = 0.0;
    double window_energy = 0.0;
    size_t window_frames, window_count = 0u, transient_count = 0u;
    size_t frame;
    double total_rms;

    if (!audio_valid(audio) || stats == NULL) return -1;
    memset(stats, 0, sizeof(*stats));

    low_alpha = 1.0 - exp(-2.0 * PL_PI * 180.0 / (double)audio->sample_rate);
    mid_alpha = 1.0 - exp(-2.0 * PL_PI * 2400.0 / (double)audio->sample_rate);
    window_frames = (size_t)(audio->sample_rate / 100u);
    if (window_frames == 0u) window_frames = 1u;

    for (frame = 0u; frame < audio->frames; ++frame) {
        const size_t offset = frame * (size_t)audio->channels;
        double mono = (double)audio->samples[offset];
        double low, mid, high;
        if (audio->channels == 2u) mono = 0.5 * (mono + (double)audio->samples[offset + 1u]);

        low_state += low_alpha * (mono - low_state);
        mid_state += mid_alpha * (mono - mid_state);
        low = low_state;
        mid = mid_state - low_state;
        high = mono - mid_state;

        low_energy += low * low;
        mid_energy += mid * mid;
        high_energy += high * high;
        total_energy += mono * mono;
        window_energy += mono * mono;
        if ((frame + 1u) % window_frames == 0u || frame + 1u == audio->frames) {
            const size_t current_frames = (frame + 1u) % window_frames == 0u
                ? window_frames : (frame + 1u) % window_frames;
            const double current_rms = sqrt(window_energy / (double)current_frames);
            if (window_count > 0u && current_rms > previous_window_rms * 1.65 &&
                current_rms > 0.035) {
                ++transient_count;
            }
            previous_window_rms = current_rms;
            window_energy = 0.0;
            ++window_count;
        }
    }

    total_rms = sqrt(total_energy / (double)audio->frames);
    stats->rms = total_rms;
    stats->low_band_rms = sqrt(low_energy / (double)audio->frames);
    stats->mid_band_rms = sqrt(mid_energy / (double)audio->frames);
    stats->high_band_rms = sqrt(high_energy / (double)audio->frames);

    if (total_energy > 1.0e-18) {
        const double low_power = low_energy / total_energy;
        const double mid_power = mid_energy / total_energy;
        const double high_power = high_energy / total_energy;
        const double sum = low_power + mid_power + high_power;
        if (sum > 1.0e-18) {
            stats->low_band_ratio = low_power / sum;
            stats->mid_band_ratio = mid_power / sum;
            stats->high_band_ratio = high_power / sum;
        }
    }

    stats->transient_count = transient_count;
    stats->transients_per_second = (double)transient_count *
        (double)audio->sample_rate / (double)audio->frames;
    return 0;
}
