#ifndef VENTUSAMPLE_GENRE_PROFILE_V1_H
#define VENTUSAMPLE_GENRE_PROFILE_V1_H

#include "signal_analysis_v1.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VENTUSAMPLE_AUDIO_GENRE_ABI_VERSION 1u

enum {
    VENTUSAMPLE_AUDIO_GENRE_OK = 0,
    VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT = -1
};

/*
 * A measurable audio envelope for a named genre profile.
 * Band shares are power shares derived from the existing descriptive band RMS
 * estimates; they are not perceptual loudness or source-separation claims.
 */
typedef struct {
    double low_share_min;
    double low_share_max;
    double mid_share_min;
    double mid_share_max;
    double high_share_min;
    double high_share_max;
    double crest_db_min;
    double crest_db_max;
    double stereo_correlation_min;
    double stereo_correlation_max;
    double low_weight;
    double mid_weight;
    double high_weight;
    double crest_weight;
    double stereo_weight;
    int32_t require_stereo_correlation;
} ventusample_audio_genre_profile_v1;

typedef struct {
    double low_band_share;
    double mid_band_share;
    double high_band_share;
    double low_fit_percent;
    double mid_fit_percent;
    double high_fit_percent;
    double crest_fit_percent;
    double stereo_fit_percent;
    double fit_percent;
    double confidence_percent;
    uint32_t evaluated_dimensions;
    int32_t stereo_correlation_used;
} ventusample_audio_genre_match_v1;

/*
 * Compare a previously computed, read-only audio report against a profile.
 * The score measures compatibility with explicit numeric bounds; it does not
 * infer a genre or identify cultural provenance. Missing stereo correlation
 * is excluded from scoring unless the profile requires it.
 */
int32_t ventusample_audio_genre_compare_v1(
    const ventusample_audio_analysis_v1 *analysis,
    const ventusample_audio_genre_profile_v1 *profile,
    ventusample_audio_genre_match_v1 *match
);

#ifdef __cplusplus
}
#endif

#endif
