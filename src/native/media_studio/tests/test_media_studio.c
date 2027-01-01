#include "dak/media_studio.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_ms_project valid_project(void)
{
    dak_ms_project project;
    dak_ms_asset asset;
    dak_ms_clip clip;

    assert(dak_ms_project_init(&project) == DAK_MS_OK);
    (void)memset(&asset, 0, sizeof(asset));
    asset.id = 10u;
    asset.kind = DAK_MS_ASSET_VIDEO;
    asset.size_bytes = UINT64_C(1048576);
    asset.duration_us = UINT64_C(10000000);
    asset.width = 1920u;
    asset.height = 1080u;
    project.assets[0] = asset;
    project.asset_count = 1u;

    (void)memset(&clip, 0, sizeof(clip));
    clip.id = 100u;
    clip.asset_id = asset.id;
    clip.track_id = project.tracks[0].id;
    clip.start_us = UINT64_C(1000000);
    clip.duration_us = UINT64_C(4000000);
    clip.speed_milli = 1000u;
    clip.scale_milli = 1000u;
    clip.opacity_milli = 1000u;
    clip.transition_in = DAK_MS_TRANSITION_CUT;
    project.clips[0] = clip;
    project.clip_count = 1u;
    return project;
}

static void test_project_validation(void)
{
    dak_ms_project project = valid_project();
    dak_ms_validation result = dak_ms_project_validate(&project);
    assert(result.status == DAK_MS_OK);

    project.clips[0].asset_id = 999u;
    result = dak_ms_project_validate(&project);
    assert(result.status == DAK_MS_ERR_UNKNOWN_ASSET);

    project = valid_project();
    project.profile.width = 0u;
    result = dak_ms_project_validate(&project);
    assert(result.status == DAK_MS_ERR_INVALID_PROFILE);

    project = valid_project();
    project.assets[1] = project.assets[0];
    project.asset_count = 2u;
    result = dak_ms_project_validate(&project);
    assert(result.status == DAK_MS_ERR_DUPLICATE_ID);
}

static void test_frame_conversion(void)
{
    uint64_t time_us = 0u;
    assert(dak_ms_frame_to_microseconds(30000u, 30000u, 1001u, &time_us) == DAK_MS_OK);
    assert(time_us == UINT64_C(1001000000));
    assert(dak_ms_frame_to_microseconds(UINT64_MAX, 1u, 1u, &time_us) == DAK_MS_ERR_TIME_OVERFLOW);
    assert(dak_ms_frame_to_microseconds(1u, 30u, 0u, &time_us) == DAK_MS_ERR_NULL_ARGUMENT);
}

static void test_split_clip(void)
{
    dak_ms_project project = valid_project();
    dak_ms_clip original = project.clips[0];
    dak_ms_clip left;
    dak_ms_clip right;

    assert(dak_ms_split_clip(&original, UINT64_C(3000000), 101u, 102u, &left, &right) == DAK_MS_OK);
    assert(left.duration_us == UINT64_C(2000000));
    assert(right.start_us == UINT64_C(3000000));
    assert(right.duration_us == UINT64_C(2000000));
    assert(right.source_in_us == UINT64_C(2000000));
    assert(right.transition_in == DAK_MS_TRANSITION_CUT);
    assert(memcmp(&original, &project.clips[0], sizeof(original)) == 0);
    assert(dak_ms_split_clip(&original, original.start_us, 101u, 102u, &left, &right) == DAK_MS_ERR_INVALID_CLIP);
}

static void test_export_profile(void)
{
    dak_ms_export_profile profile;
    dak_ms_export_result result;

    (void)memset(&profile, 0, sizeof(profile));
    profile.container = DAK_MS_CONTAINER_MP4;
    profile.video_codec = DAK_MS_VIDEO_H264;
    profile.audio_codec = DAK_MS_AUDIO_AAC;
    profile.width = 1920u;
    profile.height = 1080u;
    profile.fps_numerator = 30u;
    profile.fps_denominator = 1u;
    profile.video_bitrate_kbps = 12000u;

    result = dak_ms_export_profile_validate(&profile);
    assert(result.status == DAK_MS_OK);
    assert(result.host_adapter_required == 1u);
    assert(result.requires_even_dimensions == 1u);

    profile.width = 1921u;
    result = dak_ms_export_profile_validate(&profile);
    assert(result.status == DAK_MS_ERR_UNSUPPORTED_EXPORT);
}

int main(void)
{
    test_project_validation();
    test_frame_conversion();
    test_split_clip();
    test_export_profile();
    (void)puts("DAK Media Studio native contracts: OK");
    return 0;
}
