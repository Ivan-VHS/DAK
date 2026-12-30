#ifndef DAK_MEDIA_STUDIO_H
#define DAK_MEDIA_STUDIO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_MEDIA_STUDIO_ABI_VERSION 1u
#define DAK_MS_MAX_ASSETS 128u
#define DAK_MS_MAX_TRACKS 32u
#define DAK_MS_MAX_CLIPS 4096u
#define DAK_MS_MAX_DURATION_US UINT64_C(86400000000)

typedef enum dak_ms_status {
    DAK_MS_OK = 0,
    DAK_MS_ERR_NULL_ARGUMENT,
    DAK_MS_ERR_CAPACITY,
    DAK_MS_ERR_INVALID_PROFILE,
    DAK_MS_ERR_DUPLICATE_ID,
    DAK_MS_ERR_INVALID_ASSET,
    DAK_MS_ERR_INVALID_TRACK,
    DAK_MS_ERR_INVALID_CLIP,
    DAK_MS_ERR_UNKNOWN_ASSET,
    DAK_MS_ERR_UNKNOWN_TRACK,
    DAK_MS_ERR_TIME_OVERFLOW,
    DAK_MS_ERR_UNSUPPORTED_EXPORT
} dak_ms_status;

typedef enum dak_ms_asset_kind {
    DAK_MS_ASSET_UNKNOWN = 0,
    DAK_MS_ASSET_VIDEO = 1,
    DAK_MS_ASSET_AUDIO = 2,
    DAK_MS_ASSET_IMAGE = 3
} dak_ms_asset_kind;

typedef enum dak_ms_track_kind {
    DAK_MS_TRACK_UNKNOWN = 0,
    DAK_MS_TRACK_VIDEO = 1,
    DAK_MS_TRACK_AUDIO = 2,
    DAK_MS_TRACK_OVERLAY = 3
} dak_ms_track_kind;

typedef enum dak_ms_transition {
    DAK_MS_TRANSITION_CUT = 0,
    DAK_MS_TRANSITION_FADE = 1,
    DAK_MS_TRANSITION_DISSOLVE = 2,
    DAK_MS_TRANSITION_WIPE = 3
} dak_ms_transition;

typedef enum dak_ms_container {
    DAK_MS_CONTAINER_MP4 = 1,
    DAK_MS_CONTAINER_MOV = 2,
    DAK_MS_CONTAINER_MKV = 3,
    DAK_MS_CONTAINER_WEBM = 4
} dak_ms_container;

typedef enum dak_ms_video_codec {
    DAK_MS_VIDEO_H264 = 1,
    DAK_MS_VIDEO_HEVC = 2,
    DAK_MS_VIDEO_AV1 = 3,
    DAK_MS_VIDEO_VP9 = 4,
    DAK_MS_VIDEO_FFV1 = 5,
    DAK_MS_VIDEO_PRORES = 6
} dak_ms_video_codec;

typedef enum dak_ms_audio_codec {
    DAK_MS_AUDIO_AAC = 1,
    DAK_MS_AUDIO_OPUS = 2,
    DAK_MS_AUDIO_VORBIS = 3,
    DAK_MS_AUDIO_FLAC = 4,
    DAK_MS_AUDIO_PCM_S24LE = 5
} dak_ms_audio_codec;

typedef struct dak_ms_project_profile {
    uint32_t width;
    uint32_t height;
    uint32_t fps_numerator;
    uint32_t fps_denominator;
} dak_ms_project_profile;

typedef struct dak_ms_asset {
    uint32_t id;
    dak_ms_asset_kind kind;
    uint64_t size_bytes;
    uint64_t duration_us;
    uint32_t width;
    uint32_t height;
} dak_ms_asset;

typedef struct dak_ms_track {
    uint32_t id;
    dak_ms_track_kind kind;
    uint8_t muted;
    uint8_t locked;
} dak_ms_track;

typedef struct dak_ms_clip {
    uint32_t id;
    uint32_t asset_id;
    uint32_t track_id;
    uint64_t start_us;
    uint64_t duration_us;
    uint64_t source_in_us;
    uint32_t speed_milli;
    uint32_t scale_milli;
    int32_t rotation_millidegrees;
    uint16_t opacity_milli;
    dak_ms_transition transition_in;
} dak_ms_clip;

typedef struct dak_ms_project {
    uint32_t abi_version;
    dak_ms_project_profile profile;
    uint16_t asset_count;
    uint16_t track_count;
    uint32_t clip_count;
    dak_ms_asset assets[DAK_MS_MAX_ASSETS];
    dak_ms_track tracks[DAK_MS_MAX_TRACKS];
    dak_ms_clip clips[DAK_MS_MAX_CLIPS];
} dak_ms_project;

typedef struct dak_ms_validation {
    dak_ms_status status;
    uint32_t object_id;
} dak_ms_validation;

typedef struct dak_ms_export_profile {
    dak_ms_container container;
    dak_ms_video_codec video_codec;
    dak_ms_audio_codec audio_codec;
    uint32_t width;
    uint32_t height;
    uint32_t fps_numerator;
    uint32_t fps_denominator;
    uint32_t video_bitrate_kbps;
} dak_ms_export_profile;

typedef struct dak_ms_export_result {
    dak_ms_status status;
    uint8_t host_adapter_required;
    uint8_t requires_even_dimensions;
} dak_ms_export_result;

/* Initializes an empty, bounded project with video, audio and overlay tracks. */
dak_ms_status dak_ms_project_init(dak_ms_project *project);

/* Performs a fail-closed validation of every declared object and reference. */
dak_ms_validation dak_ms_project_validate(const dak_ms_project *project);

/* Converts a frame number using a rational FPS, rounded to nearest microsecond. */
dak_ms_status dak_ms_frame_to_microseconds(
    uint64_t frame,
    uint32_t fps_numerator,
    uint32_t fps_denominator,
    uint64_t *time_us);

/* Splits a clip into two independent values; the caller owns project mutation. */
dak_ms_status dak_ms_split_clip(
    const dak_ms_clip *source,
    uint64_t split_at_us,
    uint32_t left_id,
    uint32_t right_id,
    dak_ms_clip *left,
    dak_ms_clip *right);

/* Validates an output profile; success still requires a user-space encoder adapter. */
dak_ms_export_result dak_ms_export_profile_validate(
    const dak_ms_export_profile *profile);

#ifdef __cplusplus
}
#endif

#endif
