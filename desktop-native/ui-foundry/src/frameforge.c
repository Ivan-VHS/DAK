#include "dak/frameforge.h"

#include <math.h>
#include <stddef.h>

static int finite_pose(const DakFrameForgeKeyframe *keyframe)
{
    return keyframe != NULL
        && isfinite(keyframe->x)
        && isfinite(keyframe->y)
        && isfinite(keyframe->rotation_degrees)
        && isfinite(keyframe->scale_x)
        && isfinite(keyframe->scale_y)
        && isfinite(keyframe->opacity)
        && keyframe->scale_x >= 0.01f
        && keyframe->scale_x <= 100.0f
        && keyframe->scale_y >= 0.01f
        && keyframe->scale_y <= 100.0f
        && keyframe->opacity >= 0.0f
        && keyframe->opacity <= 1.0f
        && keyframe->easing <= (uint32_t)DAK_FRAMEFORGE_EASE_STEP;
}

static float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

static float apply_easing(uint32_t easing, float amount)
{
    if (easing == (uint32_t)DAK_FRAMEFORGE_EASE_STEP) return 0.0f;
    if (easing == (uint32_t)DAK_FRAMEFORGE_EASE_SMOOTH) {
        return amount * amount * (3.0f - 2.0f * amount);
    }
    return amount;
}

DakFrameForgeStatus dak_frameforge_validate_project(const DakFrameForgeProject *project)
{
    size_t track_index;

    if (project == NULL) return DAK_FRAMEFORGE_INVALID_ARGUMENT;
    if (project->reserved[0] != 0u || project->reserved[1] != 0u) {
        return DAK_FRAMEFORGE_INVALID_PROJECT;
    }
    if (project->width == 0u || project->height == 0u
        || project->width > DAK_FRAMEFORGE_MAX_DIMENSION
        || project->height > DAK_FRAMEFORGE_MAX_DIMENSION
        || (uint64_t)project->width * (uint64_t)project->height > DAK_FRAMEFORGE_MAX_PIXELS
        || project->frames_per_second == 0u
        || project->frames_per_second > DAK_FRAMEFORGE_MAX_FPS
        || project->frame_count == 0u
        || project->frame_count > DAK_FRAMEFORGE_MAX_FRAMES
        || project->track_count > DAK_FRAMEFORGE_MAX_TRACKS
        || (project->track_count != 0u && project->tracks == NULL)) {
        return DAK_FRAMEFORGE_INVALID_PROJECT;
    }

    for (track_index = 0u; track_index < project->track_count; ++track_index) {
        const DakFrameForgeTrack *track = &project->tracks[track_index];
        size_t keyframe_index;

        if (track->track_id == 0u || track->visible > 1u || track->reserved != 0u
            || track->keyframe_count == 0u
            || track->keyframe_count > DAK_FRAMEFORGE_MAX_KEYFRAMES_PER_TRACK
            || track->keyframes == NULL) {
            return DAK_FRAMEFORGE_INVALID_KEYFRAMES;
        }
        for (keyframe_index = 0u; keyframe_index < track->keyframe_count; ++keyframe_index) {
            const DakFrameForgeKeyframe *keyframe = &track->keyframes[keyframe_index];
            if (!finite_pose(keyframe) || keyframe->frame >= project->frame_count) {
                return DAK_FRAMEFORGE_INVALID_KEYFRAMES;
            }
            if (keyframe_index != 0u
                && track->keyframes[keyframe_index - 1u].frame >= keyframe->frame) {
                return DAK_FRAMEFORGE_INVALID_KEYFRAMES;
            }
        }
    }
    return DAK_FRAMEFORGE_OK;
}

DakFrameForgeStatus dak_frameforge_evaluate_track(
    const DakFrameForgeTrack *track,
    uint64_t frame,
    DakFrameForgePose *pose)
{
    const DakFrameForgeKeyframe *left;
    const DakFrameForgeKeyframe *right;
    size_t index;
    float amount;

    if (track == NULL || pose == NULL) return DAK_FRAMEFORGE_INVALID_ARGUMENT;
    if (track->visible > 1u || track->reserved != 0u || track->keyframe_count == 0u
        || track->keyframe_count > DAK_FRAMEFORGE_MAX_KEYFRAMES_PER_TRACK
        || track->keyframes == NULL) {
        return DAK_FRAMEFORGE_INVALID_KEYFRAMES;
    }
    for (index = 0u; index < track->keyframe_count; ++index) {
        if (!finite_pose(&track->keyframes[index])) return DAK_FRAMEFORGE_INVALID_KEYFRAMES;
        if (index != 0u && track->keyframes[index - 1u].frame >= track->keyframes[index].frame) {
            return DAK_FRAMEFORGE_INVALID_KEYFRAMES;
        }
    }

    left = &track->keyframes[0];
    if (frame <= left->frame || track->keyframe_count == 1u) {
        pose->x = left->x;
        pose->y = left->y;
        pose->rotation_degrees = left->rotation_degrees;
        pose->scale_x = left->scale_x;
        pose->scale_y = left->scale_y;
        pose->opacity = left->opacity;
        return DAK_FRAMEFORGE_OK;
    }

    for (index = 1u; index < track->keyframe_count; ++index) {
        right = &track->keyframes[index];
        if (frame <= right->frame) {
            const uint64_t span = right->frame - left->frame;
            const uint64_t offset = frame - left->frame;
            amount = (float)((double)offset / (double)span);
            amount = apply_easing(left->easing, amount);
            pose->x = mix(left->x, right->x, amount);
            pose->y = mix(left->y, right->y, amount);
            pose->rotation_degrees = mix(left->rotation_degrees, right->rotation_degrees, amount);
            pose->scale_x = mix(left->scale_x, right->scale_x, amount);
            pose->scale_y = mix(left->scale_y, right->scale_y, amount);
            pose->opacity = mix(left->opacity, right->opacity, amount);
            return DAK_FRAMEFORGE_OK;
        }
        left = right;
    }

    pose->x = left->x;
    pose->y = left->y;
    pose->rotation_degrees = left->rotation_degrees;
    pose->scale_x = left->scale_x;
    pose->scale_y = left->scale_y;
    pose->opacity = left->opacity;
    return DAK_FRAMEFORGE_OK;
}

DakFrameForgeStatus dak_frameforge_evaluate_project(
    const DakFrameForgeProject *project,
    uint64_t frame,
    DakFrameForgePose *poses,
    size_t pose_capacity)
{
    DakFrameForgeStatus status;
    size_t index;

    status = dak_frameforge_validate_project(project);
    if (status != DAK_FRAMEFORGE_OK) return status;
    if (frame >= project->frame_count) return DAK_FRAMEFORGE_INVALID_ARGUMENT;
    if (project->track_count > pose_capacity
        || (project->track_count != 0u && poses == NULL)) {
        return DAK_FRAMEFORGE_BUFFER_TOO_SMALL;
    }
    for (index = 0u; index < project->track_count; ++index) {
        status = dak_frameforge_evaluate_track(&project->tracks[index], frame, &poses[index]);
        if (status != DAK_FRAMEFORGE_OK) return status;
    }
    return DAK_FRAMEFORGE_OK;
}
