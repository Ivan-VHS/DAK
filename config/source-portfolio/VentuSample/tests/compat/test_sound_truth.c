#include "dsp.h"
#include "sound_truth.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void make_audio(pl_audio_buffer *audio,
                       size_t frames,
                       unsigned rate,
                       unsigned channels,
                       float value) {
    const size_t count = frames * (size_t)channels;
    audio->samples = (float *)malloc(count * sizeof(*audio->samples));
    assert(audio->samples != NULL);
    audio->frames = frames;
    audio->sample_rate = rate;
    audio->channels = channels;
    for (size_t index = 0u; index < count; ++index) {
        audio->samples[index] = value;
    }
}

static int samples_equal(const pl_audio_buffer *left,
                         const pl_audio_buffer *right) {
    const size_t count = left->frames * (size_t)left->channels;
    if (left->frames != right->frames ||
        left->sample_rate != right->sample_rate ||
        left->channels != right->channels) {
        return 0;
    }
    for (size_t index = 0u; index < count; ++index) {
        if (left->samples[index] != right->samples[index]) return 0;
    }
    return 1;
}

int main(void) {
    static const char *const expected_names[PL_SOUND_DUTY_COUNT] = {
        "Sound Direct Purpose",
        "Sonic Linear Role",
        "Acoustic Upright Task",
        "Auditory Honest Duty",
        "Aural Frank Responsibility",
        "Audio Signal Truthful Operation",
        "Soundwave Sincere Activity",
        "Soundtrack Genuine Process",
        "Recording Authentic Objective",
        "Playback Uncurved Goal",
        "Stereophonic Level Assignment",
        "Phonic Aligned Utility",
        "Acoustics Even Use",
        "Soundscape Ordered Capability",
        "Resonance Conventional Performance",
        "Tone Traditional Procedure",
        "Vocal Uncomplicated Operation Mode",
        "Audition Plain Mechanism",
        "Waveform Unambiguous Application",
        "Audio Output Unwavering Activity Scope"
    };

    pl_audio_buffer tone = {0};
    pl_audio_buffer dry = {0};
    pl_audio_buffer wet = {0};
    pl_audio_buffer output = {0};
    pl_audio_buffer loaded = {0};
    pl_audio_stats stats;
    pl_sound_profile profile;
    pl_sound_report report;
    char error_path[] = "ventusample-sound-truth-v1.wav";

    for (unsigned index = 0u; index < PL_SOUND_DUTY_COUNT; ++index) {
        assert(strcmp(pl_sound_duty_name((pl_sound_duty)index),
                      expected_names[index]) == 0);
        assert(pl_sound_duty_api((pl_sound_duty)index) != NULL);
        assert(pl_sound_duty_api((pl_sound_duty)index)[0] != '\0');
    }
    assert(pl_sound_duty_name((pl_sound_duty)PL_SOUND_DUTY_COUNT) == NULL);
    assert(pl_sound_duty_api((pl_sound_duty)PL_SOUND_DUTY_COUNT) == NULL);

    assert(pl_sound_purpose_valid(PL_SOUND_PURPOSE_VOCAL));
    assert(!pl_sound_purpose_valid((pl_sound_purpose)99));
    assert(strcmp(pl_sound_purpose_name(PL_SOUND_PURPOSE_LOOP), "loop") == 0);
    assert(pl_sound_purpose_name((pl_sound_purpose)99) == NULL);

    pl_sound_profile_defaults(&profile, PL_SOUND_PURPOSE_SAMPLE);
    assert(profile.purpose == PL_SOUND_PURPOSE_SAMPLE);
    assert(profile.wet_percent == 100.0);
    assert(profile.peak_ceiling_dbfs == -0.3);

    assert(pl_sound_generate_tone(&tone, 48000u, 2u, 440.0, 0.1, 0.25) == 0);
    assert(pl_sound_validate_buffer(&tone) == 0);
    assert(pl_sound_measure_honest(&tone, &stats) == 0);
    assert(stats.peak > 0.24 && stats.peak < 0.26);
    assert(stats.rms > 0.16 && stats.rms < 0.19);

    assert(pl_sound_bypass_copy(&tone, &dry) == 0);
    assert(samples_equal(&tone, &dry));
    assert(pl_sound_apply_linear_gain(&dry, 6.0) == 0);
    assert(dry.samples[100] > tone.samples[100] * 1.9f);
    assert(pl_sound_validate_buffer(&dry) == 0);

    make_audio(&wet, 4096u, 48000u, 1u, 0.25f);
    assert(pl_sound_remove_dc(&wet, 20.0) == 0);
    assert(fabs((double)wet.samples[4095]) < 0.001);

    {
        pl_audio_buffer stereo = {0};
        make_audio(&stereo, 16u, 48000u, 2u, 0.25f);
        assert(pl_sound_apply_stereo_levels(&stereo, 6.0, -6.0) == 0);
        assert(stereo.samples[0] > 0.49f && stereo.samples[0] < 0.51f);
        assert(stereo.samples[1] > 0.12f && stereo.samples[1] < 0.13f);
        pl_audio_free(&stereo);
    }

    {
        pl_audio_buffer stereo = {0};
        make_audio(&stereo, 8u, 48000u, 2u, 0.0f);
        stereo.samples[4u] = 1.0f; /* left impulse at frame 2 */
        stereo.samples[5u] = 0.5f; /* right impulse at frame 2 */
        assert(pl_sound_align_stereo(&stereo, 1, 0) == 0);
        assert(stereo.samples[4u] == 0.0f);
        assert(stereo.samples[6u] == 1.0f);
        assert(stereo.samples[5u] == 0.5f);
        pl_audio_free(&stereo);
    }

    {
        pl_audio_buffer dry_mix = {0};
        pl_audio_buffer wet_mix = {0};
        pl_audio_buffer mixed = {0};
        make_audio(&dry_mix, 16u, 48000u, 1u, 0.0f);
        make_audio(&wet_mix, 16u, 48000u, 1u, 1.0f);
        assert(pl_sound_mix_equal_power(&dry_mix, &wet_mix, 50.0, &mixed) == 0);
        assert(fabs((double)mixed.samples[4] - sqrt(0.5)) < 1e-6);
        pl_audio_free(&dry_mix);
        pl_audio_free(&wet_mix);
        pl_audio_free(&mixed);
    }

    assert(pl_sound_apply_resonant_lowpass(&tone, 6000.0, 0.707) == 0);
    assert(pl_sound_apply_vocal_basic(&tone, 90.0, -18.0, 2.5) == 0);

    assert(pl_sound_resample_sinc(&tone, 24000u, &output) == 0);
    assert(output.sample_rate == 24000u);
    assert(output.frames == tone.frames / 2u);
    pl_audio_free(&output);

    assert(pl_sound_audition_ab(&tone, &dry, 0, &output) == 0);
    assert(samples_equal(&tone, &output));
    pl_audio_free(&output);
    assert(pl_sound_audition_ab(&tone, &dry, 1, &output) == 0);
    assert(samples_equal(&dry, &output));
    pl_audio_free(&output);

    {
        pl_audio_buffer faded = {0};
        make_audio(&faded, 32u, 48000u, 1u, 0.5f);
        assert(pl_sound_apply_fade(&faded, 8u, 8u) == 0);
        assert(faded.samples[0] == 0.0f);
        assert(faded.samples[7] == 0.5f);
        assert(faded.samples[8] == 0.5f);
        assert(faded.samples[24] == 0.5f);
        assert(faded.samples[31] == 0.0f);
        pl_audio_free(&faded);
    }

    assert(pl_sound_write_pcm16_wav(error_path, &tone) == 0);
    assert(pl_sound_load_pcm16_wav(error_path, &loaded) == 0);
    assert(loaded.sample_rate == tone.sample_rate);
    assert(loaded.channels == tone.channels);
    assert(loaded.frames == tone.frames);
    assert(remove(error_path) == 0);

    {
        pl_audio_buffer process = {0};
        pl_sound_step valid_steps[] = {
            PL_SOUND_STEP_LINEAR_GAIN,
            PL_SOUND_STEP_OUTPUT_CEILING
        };
        pl_sound_step invalid_steps[] = {
            PL_SOUND_STEP_OUTPUT_CEILING,
            PL_SOUND_STEP_LINEAR_GAIN
        };
        float before[32];

        make_audio(&process, 32u, 48000u, 1u, 0.75f);
        memcpy(before, process.samples, sizeof(before));
        pl_sound_profile_defaults(&profile, PL_SOUND_PURPOSE_SAMPLE);
        profile.gain_db = 3.0;
        profile.peak_ceiling_dbfs = -6.0;
        assert(pl_sound_process_ordered_chain(
            &process, &profile, invalid_steps, 2u, &report
        ) != 0);
        assert(memcmp(before, process.samples, sizeof(before)) == 0);
        assert(pl_sound_process_ordered_chain(
            &process, &profile, valid_steps, 2u, &report
        ) == 0);
        assert(report.steps_processed == 2u);
        assert(report.output.peak <= pow(10.0, -6.0 / 20.0) + 1e-6);
        pl_audio_free(&process);
    }

    {
        pl_audio_buffer process = {0};
        make_audio(&process, 4800u, 48000u, 2u, 0.2f);
        pl_sound_profile_defaults(&profile, PL_SOUND_PURPOSE_VOCAL);
        profile.target_sample_rate = 24000u;
        profile.gain_db = 1.0;
        profile.dc_cutoff_hz = 20.0;
        profile.lowpass_hz = 7000.0;
        profile.fade_in_frames = 32u;
        profile.fade_out_frames = 32u;
        profile.wet_percent = 100.0;
        assert(pl_sound_process_offline(&process, &profile, &report) == 0);
        assert(process.sample_rate == 24000u);
        assert(process.frames == 2400u);
        assert(report.purpose == PL_SOUND_PURPOSE_VOCAL);
        assert(report.steps_processed == 10u);
        assert(report.output.peak <= pow(10.0, -0.3 / 20.0) + 1e-6);
        pl_audio_free(&process);
    }

    {
        pl_audio_buffer process = {0};
        pl_sound_profile resampled_profile;
        pl_sound_report resampled_report;
        make_audio(&process, 4800u, 48000u, 1u, 0.2f);
        pl_sound_profile_defaults(&resampled_profile, PL_SOUND_PURPOSE_SAMPLE);
        resampled_profile.target_sample_rate = 8000u;
        resampled_profile.fade_in_frames = 401u;
        resampled_profile.fade_out_frames = 400u;
        assert(pl_sound_process_offline(
            &process, &resampled_profile, &resampled_report
        ) != 0);
        assert(process.sample_rate == 48000u && process.frames == 4800u);
        resampled_profile.fade_in_frames = 400u;
        assert(pl_sound_process_offline(
            &process, &resampled_profile, &resampled_report
        ) == 0);
        assert(process.sample_rate == 8000u && process.frames == 800u);
        pl_audio_free(&process);
    }

    {
        pl_audio_buffer invalid_plan = {0};
        const pl_sound_step bad_step[] = {
            (pl_sound_step)-1,
            PL_SOUND_STEP_OUTPUT_CEILING
        };
        make_audio(&invalid_plan, 32u, 48000u, 1u, 0.2f);
        pl_sound_profile_defaults(&profile, PL_SOUND_PURPOSE_SAMPLE);
        assert(pl_sound_process_ordered_chain(
            &invalid_plan, &profile, bad_step, 2u, &report
        ) != 0);
        pl_audio_free(&invalid_plan);
    }

    {
        pl_audio_buffer invalid = {0};
        make_audio(&invalid, 16u, 48000u, 1u, 0.0f);
        invalid.samples[3] = NAN;
        assert(pl_sound_validate_buffer(&invalid) != 0);
        assert(pl_sound_measure_honest(&invalid, &stats) != 0);
        pl_audio_free(&invalid);
    }

    pl_audio_free(&loaded);
    pl_audio_free(&tone);
    pl_audio_free(&dry);
    pl_audio_free(&wet);
    return 0;
}
