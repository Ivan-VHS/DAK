#include "genre_profile_v1.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

static int finite_range(double minimum, double maximum,
                        double lower_limit, double upper_limit)
{
    return isfinite(minimum) && isfinite(maximum) &&
           minimum >= lower_limit && maximum <= upper_limit &&
           minimum <= maximum;
}

static int valid_profile(const ventusample_audio_genre_profile_v1 *profile)
{
    if (profile == NULL) return 0;
    if (!finite_range(profile->low_share_min, profile->low_share_max, 0.0, 1.0) ||
        !finite_range(profile->mid_share_min, profile->mid_share_max, 0.0, 1.0) ||
        !finite_range(profile->high_share_min, profile->high_share_max, 0.0, 1.0) ||
        !finite_range(profile->crest_db_min, profile->crest_db_max, 0.0, 120.0) ||
        !finite_range(profile->stereo_correlation_min,
                      profile->stereo_correlation_max, -1.0, 1.0)) return 0;

    if (!isfinite(profile->low_weight) || profile->low_weight < 0.0 ||
        !isfinite(profile->mid_weight) || profile->mid_weight < 0.0 ||
        !isfinite(profile->high_weight) || profile->high_weight < 0.0 ||
        !isfinite(profile->crest_weight) || profile->crest_weight < 0.0 ||
        !isfinite(profile->stereo_weight) || profile->stereo_weight < 0.0) return 0;

    {
        const double total_weight = profile->low_weight + profile->mid_weight +
            profile->high_weight + profile->crest_weight + profile->stereo_weight;
        if (!isfinite(total_weight) || total_weight <= 0.0) return 0;
    }

    return profile->require_stereo_correlation == 0 ||
           profile->require_stereo_correlation == 1;
}

static double range_fit(double value, double minimum, double maximum,
                        double minimum_tolerance)
{
    double tolerance;
    double distance;
    if (value >= minimum && value <= maximum) return 1.0;
    tolerance = maximum - minimum;
    if (tolerance < minimum_tolerance) tolerance = minimum_tolerance;
    distance = value < minimum ? minimum - value : value - maximum;
    if (distance >= tolerance) return 0.0;
    return 1.0 - (distance / tolerance);
}

static int valid_analysis(const ventusample_audio_analysis_v1 *analysis)
{
    if (analysis == NULL || analysis->frames == 0u ||
        analysis->sample_rate < VENTUSAMPLE_AUDIO_DSP_MIN_SAMPLE_RATE ||
        analysis->sample_rate > VENTUSAMPLE_AUDIO_DSP_MAX_SAMPLE_RATE ||
        analysis->channels == 0u || analysis->channels > VENTUSAMPLE_AUDIO_DSP_MAX_CHANNELS)
        return 0;

    return isfinite(analysis->low_band_rms) && analysis->low_band_rms >= 0.0 &&
           isfinite(analysis->mid_band_rms) && analysis->mid_band_rms >= 0.0 &&
           isfinite(analysis->high_band_rms) && analysis->high_band_rms >= 0.0 &&
           isfinite(analysis->crest_db) && analysis->crest_db >= 0.0 &&
           analysis->crest_db <= 120.0 &&
           isfinite(analysis->stereo_correlation) &&
           analysis->stereo_correlation >= -1.0 &&
           analysis->stereo_correlation <= 1.0 &&
           (analysis->stereo_correlation_valid == 0 ||
            analysis->stereo_correlation_valid == 1);
}

int32_t ventusample_audio_genre_compare_v1(
    const ventusample_audio_analysis_v1 *analysis,
    const ventusample_audio_genre_profile_v1 *profile,
    ventusample_audio_genre_match_v1 *match)
{
    ventusample_audio_genre_match_v1 result;
    double low_power;
    double mid_power;
    double high_power;
    double total_power;
    double weighted_fit = 0.0;
    double used_weight = 0.0;
    double declared_weight;

    if (match == NULL || !valid_profile(profile) || !valid_analysis(analysis))
        return VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT;

    if (profile->require_stereo_correlation != 0 &&
        analysis->stereo_correlation_valid == 0)
        return VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT;

    low_power = analysis->low_band_rms * analysis->low_band_rms;
    mid_power = analysis->mid_band_rms * analysis->mid_band_rms;
    high_power = analysis->high_band_rms * analysis->high_band_rms;
    total_power = low_power + mid_power + high_power;
    if (!isfinite(total_power) || total_power <= 0.0)
        return VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT;

    memset(&result, 0, sizeof result);
    result.low_band_share = low_power / total_power;
    result.mid_band_share = mid_power / total_power;
    result.high_band_share = high_power / total_power;

    result.low_fit_percent = 100.0 * range_fit(
        result.low_band_share, profile->low_share_min, profile->low_share_max, 0.10);
    result.mid_fit_percent = 100.0 * range_fit(
        result.mid_band_share, profile->mid_share_min, profile->mid_share_max, 0.10);
    result.high_fit_percent = 100.0 * range_fit(
        result.high_band_share, profile->high_share_min, profile->high_share_max, 0.10);
    result.crest_fit_percent = 100.0 * range_fit(
        analysis->crest_db, profile->crest_db_min, profile->crest_db_max, 3.0);

#define ACCUMULATE(weight, fit) do { \
    if ((weight) > 0.0) { \
        weighted_fit += (weight) * ((fit) / 100.0); \
        used_weight += (weight); \
        ++result.evaluated_dimensions; \
    } \
} while (0)

    ACCUMULATE(profile->low_weight, result.low_fit_percent);
    ACCUMULATE(profile->mid_weight, result.mid_fit_percent);
    ACCUMULATE(profile->high_weight, result.high_fit_percent);
    ACCUMULATE(profile->crest_weight, result.crest_fit_percent);

    if (analysis->stereo_correlation_valid != 0) {
        result.stereo_fit_percent = 100.0 * range_fit(
            analysis->stereo_correlation,
            profile->stereo_correlation_min,
            profile->stereo_correlation_max,
            0.20);
        ACCUMULATE(profile->stereo_weight, result.stereo_fit_percent);
        result.stereo_correlation_used = profile->stereo_weight > 0.0 ? 1 : 0;
    }

#undef ACCUMULATE

    declared_weight = profile->low_weight + profile->mid_weight +
                      profile->high_weight + profile->crest_weight +
                      profile->stereo_weight;
    if (used_weight <= 0.0 || declared_weight <= 0.0)
        return VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT;

    result.fit_percent = 100.0 * weighted_fit / used_weight;
    result.confidence_percent = 100.0 * used_weight / declared_weight;

    if (!isfinite(result.fit_percent) || !isfinite(result.confidence_percent))
        return VENTUSAMPLE_AUDIO_GENRE_INVALID_ARGUMENT;

    *match = result;
    return VENTUSAMPLE_AUDIO_GENRE_OK;
}
