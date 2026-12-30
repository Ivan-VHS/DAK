#include "dak/media_studio.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static dak_ms_validation validation_error(dak_ms_status status, uint32_t object_id)
{
    dak_ms_validation result;
    result.status = status;
    result.object_id = object_id;
    return result;
}

static int multiply_u64(uint64_t left, uint64_t right, uint64_t *out)
{
    if (out == NULL || (right != 0u && left > UINT64_MAX / right)) {
        return 0;
    }
    *out = left * right;
    return 1;
}

static const dak_ms_asset *find_asset(const dak_ms_project *project, uint32_t id)
{
    uint16_t index;
    for (index = 0u; index < project->asset_count; ++index) {
        if (project->assets[index].id == id) {
            return &project->assets[index];
        }
    }
    return NULL;
}

static const dak_ms_track *find_track(const dak_ms_project *project, uint32_t id)
{
    uint16_t index;
    for (index = 0u; index < project->track_count; ++index) {
        if (project->tracks[index].id == id) {
            return &project->tracks[index];
        }
    }
    return NULL;
}

dak_ms_status dak_ms_project_init(dak_ms_project *project)
{
    if (project == NULL) {
        return DAK_MS_ERR_NULL_ARGUMENT;
    }

    (void)memset(project, 0, sizeof(*project));
    project->abi_version = DAK_MEDIA_STUDIO_ABI_VERSION;
    project->profile.width = 1920u;
    project->profile.height = 1080u;
    project->profile.fps_numerator = 30u;
    project->profile.fps_denominator = 1u;

    project->track_count = 3u;
    project->tracks[0].id = 1u;
    project->tracks[0].kind = DAK_MS_TRACK_VIDEO;
    project->tracks[1].id = 2u;
    project->tracks[1].kind = DAK_MS_TRACK_AUDIO;
    project->tracks[2].id = 3u;
    project->tracks[2].kind = DAK_MS_TRACK_OVERLAY;
    return DAK_MS_OK;
}

dak_ms_validation dak_ms_project_validate(const dak_ms_project *project)
{
    uint16_t asset_index;
    uint16_t track_index;
    uint32_t clip_index;

    if (project == NULL) {
        return validation_error(DAK_MS_ERR_NULL_ARGUMENT, 0u);
    }
    if (project->abi_version != DAK_MEDIA_STUDIO_ABI_VERSION ||
        project->asset_count > DAK_MS_MAX_ASSETS ||
        project->track_count == 0u || project->track_count > DAK_MS_MAX_TRACKS ||
        project->clip_count > DAK_MS_MAX_CLIPS) {
        return validation_error(DAK_MS_ERR_CAPACITY, 0u);
    }
    if (project->profile.width == 0u || project->profile.height == 0u ||
        project->profile.width > 16384u || project->profile.height > 16384u ||
        project->profile.fps_numerator == 0u || project->profile.fps_denominator == 0u ||
        project->profile.fps_numerator > 240000u ||
        project->profile.fps_denominator > 10000u) {
        return validation_error(DAK_MS_ERR_INVALID_PROFILE, 0u);
    }

    for (asset_index = 0u; asset_index < project->asset_count; ++asset_index) {
        const dak_ms_asset *asset = &project->assets[asset_index];
        uint16_t other;
        if (asset->id == 0u ||
            (asset->kind != DAK_MS_ASSET_VIDEO &&
             asset->kind != DAK_MS_ASSET_AUDIO &&
             asset->kind != DAK_MS_ASSET_IMAGE) ||
            asset->duration_us > DAK_MS_MAX_DURATION_US ||
            asset->width > 16384u || asset->height > 16384u) {
            return validation_error(DAK_MS_ERR_INVALID_ASSET, asset->id);
        }
        for (other = (uint16_t)(asset_index + 1u); other < project->asset_count; ++other) {
            if (project->assets[other].id == asset->id) {
                return validation_error(DAK_MS_ERR_DUPLICATE_ID, asset->id);
            }
        }
    }

    for (track_index = 0u; track_index < project->track_count; ++track_index) {
        const dak_ms_track *track = &project->tracks[track_index];
        uint16_t other;
        if (track->id == 0u ||
            (track->kind != DAK_MS_TRACK_VIDEO &&
             track->kind != DAK_MS_TRACK_AUDIO &&
             track->kind != DAK_MS_TRACK_OVERLAY) ||
            track->muted > 1u || track->locked > 1u) {
            return validation_error(DAK_MS_ERR_INVALID_TRACK, track->id);
        }
        for (other = (uint16_t)(track_index + 1u); other < project->track_count; ++other) {
            if (project->tracks[other].id == track->id) {
                return validation_error(DAK_MS_ERR_DUPLICATE_ID, track->id);
            }
        }
    }

    for (clip_index = 0u; clip_index < project->clip_count; ++clip_index) {
        const dak_ms_clip *clip = &project->clips[clip_index];
        const dak_ms_asset *asset;
        const dak_ms_track *track;
        uint32_t other;
        uint64_t scaled_duration;
        uint64_t source_end;

        if (clip->id == 0u || clip->duration_us == 0u ||
            clip->start_us > DAK_MS_MAX_DURATION_US ||
            clip->duration_us > DAK_MS_MAX_DURATION_US - clip->start_us ||
            clip->start_us + clip->duration_us > DAK_MS_MAX_DURATION_US ||
            clip->source_in_us > DAK_MS_MAX_DURATION_US ||
            clip->speed_milli < 50u || clip->speed_milli > 16000u ||
            clip->scale_milli < 10u || clip->scale_milli > 16000u ||
            clip->rotation_millidegrees < -360000 ||
            clip->rotation_millidegrees > 360000 ||
            clip->opacity_milli > 1000u ||
            clip->transition_in < DAK_MS_TRANSITION_CUT ||
            clip->transition_in > DAK_MS_TRANSITION_WIPE) {
            return validation_error(DAK_MS_ERR_INVALID_CLIP, clip->id);
        }

        asset = find_asset(project, clip->asset_id);
        if (asset == NULL) {
            return validation_error(DAK_MS_ERR_UNKNOWN_ASSET, clip->id);
        }
        track = find_track(project, clip->track_id);
        if (track == NULL) {
            return validation_error(DAK_MS_ERR_UNKNOWN_TRACK, clip->id);
        }
        if (!multiply_u64(clip->duration_us, (uint64_t)clip->speed_milli, &scaled_duration)) {
            return validation_error(DAK_MS_ERR_TIME_OVERFLOW, clip->id);
        }
        if (scaled_duration > UINT64_MAX - 999u) {
            return validation_error(DAK_MS_ERR_TIME_OVERFLOW, clip->id);
        }
        scaled_duration = (scaled_duration + 999u) / 1000u;
        if (clip->source_in_us > UINT64_MAX - scaled_duration) {
            return validation_error(DAK_MS_ERR_TIME_OVERFLOW, clip->id);
        }
        source_end = clip->source_in_us + scaled_duration;
        if (asset->duration_us != 0u && source_end > asset->duration_us) {
            return validation_error(DAK_MS_ERR_INVALID_CLIP, clip->id);
        }

        for (other = clip_index + 1u; other < project->clip_count; ++other) {
            if (project->clips[other].id == clip->id) {
                return validation_error(DAK_MS_ERR_DUPLICATE_ID, clip->id);
            }
        }
    }

    return validation_error(DAK_MS_OK, 0u);
}

dak_ms_status dak_ms_frame_to_microseconds(
    uint64_t frame,
    uint32_t fps_numerator,
    uint32_t fps_denominator,
    uint64_t *time_us)
{
    uint64_t numerator;
    uint64_t scaled_frame;
    uint64_t rounding;

    if (time_us == NULL || fps_numerator == 0u || fps_denominator == 0u) {
        return DAK_MS_ERR_NULL_ARGUMENT;
    }
    if (!multiply_u64(frame, UINT64_C(1000000), &scaled_frame) ||
        !multiply_u64(scaled_frame, (uint64_t)fps_denominator, &numerator)) {
        return DAK_MS_ERR_TIME_OVERFLOW;
    }
    rounding = (uint64_t)fps_numerator / 2u;
    if (numerator > UINT64_MAX - rounding) {
        return DAK_MS_ERR_TIME_OVERFLOW;
    }
    numerator += rounding;
    *time_us = numerator / (uint64_t)fps_numerator;
    return DAK_MS_OK;
}

dak_ms_status dak_ms_split_clip(
    const dak_ms_clip *source,
    uint64_t split_at_us,
    uint32_t left_id,
    uint32_t right_id,
    dak_ms_clip *left,
    dak_ms_clip *right)
{
    uint64_t offset;
    uint64_t source_offset;
    uint64_t scaled_offset;

    if (source == NULL || left == NULL || right == NULL) {
        return DAK_MS_ERR_NULL_ARGUMENT;
    }
    if (left_id == 0u || right_id == 0u || left_id == right_id ||
        source->duration_us == 0u ||
        source->start_us > DAK_MS_MAX_DURATION_US ||
        source->duration_us > DAK_MS_MAX_DURATION_US - source->start_us ||
        split_at_us <= source->start_us ||
        split_at_us >= source->start_us + source->duration_us ||
        source->speed_milli < 50u || source->speed_milli > 16000u) {
        return DAK_MS_ERR_INVALID_CLIP;
    }
    offset = split_at_us - source->start_us;
    if (!multiply_u64(offset, (uint64_t)source->speed_milli, &scaled_offset)) {
        return DAK_MS_ERR_TIME_OVERFLOW;
    }
    if (scaled_offset > UINT64_MAX - 500u) {
        return DAK_MS_ERR_TIME_OVERFLOW;
    }
    source_offset = (scaled_offset + 500u) / 1000u;
    if (source->source_in_us > DAK_MS_MAX_DURATION_US - source_offset) {
        return DAK_MS_ERR_TIME_OVERFLOW;
    }

    *left = *source;
    *right = *source;
    left->id = left_id;
    left->duration_us = offset;
    right->id = right_id;
    right->start_us = split_at_us;
    right->duration_us = source->duration_us - offset;
    right->source_in_us = source->source_in_us + source_offset;
    right->transition_in = DAK_MS_TRANSITION_CUT;
    return DAK_MS_OK;
}

static int video_codec_supported(dak_ms_container container, dak_ms_video_codec codec)
{
    switch (container) {
    case DAK_MS_CONTAINER_MP4:
        return codec == DAK_MS_VIDEO_H264 || codec == DAK_MS_VIDEO_HEVC ||
            codec == DAK_MS_VIDEO_AV1;
    case DAK_MS_CONTAINER_MOV:
        return codec == DAK_MS_VIDEO_PRORES || codec == DAK_MS_VIDEO_H264 ||
            codec == DAK_MS_VIDEO_HEVC;
    case DAK_MS_CONTAINER_MKV:
        return codec == DAK_MS_VIDEO_H264 || codec == DAK_MS_VIDEO_HEVC ||
            codec == DAK_MS_VIDEO_AV1 || codec == DAK_MS_VIDEO_FFV1;
    case DAK_MS_CONTAINER_WEBM:
        return codec == DAK_MS_VIDEO_VP9 || codec == DAK_MS_VIDEO_AV1;
    default:
        return 0;
    }
}

static int audio_codec_supported(dak_ms_container container, dak_ms_audio_codec codec)
{
    switch (container) {
    case DAK_MS_CONTAINER_MP4:
        return codec == DAK_MS_AUDIO_AAC || codec == DAK_MS_AUDIO_OPUS;
    case DAK_MS_CONTAINER_MOV:
        return codec == DAK_MS_AUDIO_AAC || codec == DAK_MS_AUDIO_PCM_S24LE;
    case DAK_MS_CONTAINER_MKV:
        return codec == DAK_MS_AUDIO_AAC || codec == DAK_MS_AUDIO_OPUS ||
            codec == DAK_MS_AUDIO_FLAC || codec == DAK_MS_AUDIO_PCM_S24LE;
    case DAK_MS_CONTAINER_WEBM:
        return codec == DAK_MS_AUDIO_OPUS || codec == DAK_MS_AUDIO_VORBIS;
    default:
        return 0;
    }
}

dak_ms_export_result dak_ms_export_profile_validate(const dak_ms_export_profile *profile)
{
    dak_ms_export_result result;
    result.status = DAK_MS_ERR_UNSUPPORTED_EXPORT;
    result.host_adapter_required = 1u;
    result.requires_even_dimensions = 0u;

    if (profile == NULL) {
        result.status = DAK_MS_ERR_NULL_ARGUMENT;
        return result;
    }
    if (profile->width == 0u || profile->height == 0u ||
        profile->width > 16384u || profile->height > 16384u ||
        profile->fps_numerator == 0u || profile->fps_denominator == 0u ||
        profile->fps_numerator > 240000u || profile->fps_denominator > 10000u ||
        profile->video_bitrate_kbps < 500u || profile->video_bitrate_kbps > 200000u ||
        !video_codec_supported(profile->container, profile->video_codec) ||
        !audio_codec_supported(profile->container, profile->audio_codec)) {
        return result;
    }

    if (profile->video_codec == DAK_MS_VIDEO_H264 ||
        profile->video_codec == DAK_MS_VIDEO_HEVC ||
        profile->video_codec == DAK_MS_VIDEO_AV1 ||
        profile->video_codec == DAK_MS_VIDEO_VP9) {
        result.requires_even_dimensions = 1u;
        if ((profile->width % 2u) != 0u || (profile->height % 2u) != 0u) {
            return result;
        }
    }
    result.status = DAK_MS_OK;
    return result;
}
