#include "analysis/genre_profile_v1.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static ventusample_audio_genre_profile_v1 profile(void)
{
    return (ventusample_audio_genre_profile_v1){
        .low_share_min = 0.20, .low_share_max = 0.30,
        .mid_share_min = 0.20, .mid_share_max = 0.30,
        .high_share_min = 0.40, .high_share_max = 0.60,
        .crest_db_min = 6.0, .crest_db_max = 12.0,
        .stereo_correlation_min = 0.50, .stereo_correlation_max = 1.0,
        .low_weight = 1.0, .mid_weight = 1.0, .high_weight = 1.0,
        .crest_weight = 1.0, .stereo_weight = 1.0,
        .require_stereo_correlation = 0
    };
}

static ventusample_audio_analysis_v1 analysis(void)
{
    return (ventusample_audio_analysis_v1){
        .frames = 1024u, .sample_rate = 48000u, .channels = 2u,
        .crest_db = 9.0,
        .low_band_rms = sqrt(0.25),
        .mid_band_rms = sqrt(0.25),
        .high_band_rms = sqrt(0.50),
        .stereo_correlation = 0.9,
        .stereo_correlation_valid = 1
    };
}

static void exact_envelope_test(void)
{
    ventusample_audio_genre_profile_v1 p = profile();
    ventusample_audio_analysis_v1 a = analysis();
    ventusample_audio_genre_match_v1 m = {0};
    assert(ventusample_audio_genre_compare_v1(&a, &p, &m) == VENTUSAMPLE_AUDIO_GENRE_OK);
    assert(fabs(m.low_band_share - 0.25) < 1e-12);
    assert(fabs(m.mid_band_share - 0.25) < 1e-12);
    assert(fabs(m.high_band_share - 0.50) < 1e-12);
    assert(fabs(m.fit_percent - 100.0) < 1e-9);
    assert(fabs(m.confidence_percent - 100.0) < 1e-9);
    assert(m.evaluated_dimensions == 5u);
}

static void mono_confidence_test(void)
{
    ventusample_audio_genre_profile_v1 p = profile();
    ventusample_audio_analysis_v1 a = analysis();
    ventusample_audio_genre_match_v1 m = {0};
    a.channels = 1u;
    a.stereo_correlation_valid = 0;
    assert(ventusample_audio_genre_compare_v1(&a, &p, &m) == VENTUSAMPLE_AUDIO_GENRE_OK);
    assert(m.stereo_correlation_used == 0);
    assert(m.evaluated_dimensions == 4u);
    assert(fabs(m.confidence_percent - 80.0) < 1e-9);
    p.require_stereo_correlation = 1;
    assert(ventusample_audio_genre_compare_v1(&a, &p, &m) == VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT);
}

static void rejects_bad_profiles_and_silence(void)
{
    ventusample_audio_genre_profile_v1 p = profile();
    ventusample_audio_analysis_v1 a = analysis();
    ventusample_audio_genre_match_v1 m = {0};
    p.low_share_min = 0.8;
    p.low_share_max = 0.2;
    assert(ventusample_audio_genre_compare_v1(&a, &p, &m) == VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT);
    p = profile();
    a.low_band_rms = 0.0;
    a.mid_band_rms = 0.0;
    a.high_band_rms = 0.0;
    assert(ventusample_audio_genre_compare_v1(&a, &p, &m) == VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT);
    p = profile();
    a = analysis();
    a.crest_db = NAN;
    assert(ventusample_audio_genre_compare_v1(&a, &p, &m) == VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT);
    p = profile();
    a = analysis();
    a.stereo_correlation = 1.2;
    assert(ventusample_audio_genre_compare_v1(&a, &p, &m) == VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT);
}

int main(void)
{
    exact_envelope_test();
    mono_confidence_test();
    rejects_bad_profiles_and_silence();
    puts("VentuSample offline genre profile tests: 3 groups passed");
    return 0;
}
