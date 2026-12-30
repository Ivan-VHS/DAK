#ifndef DAK_FRAMEFORGE_H
#define DAK_FRAMEFORGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_FRAMEFORGE_ABI_VERSION 1u
#define DAK_FRAMEFORGE_MAX_TRACKS 64u
#define DAK_FRAMEFORGE_MAX_KEYFRAMES_PER_TRACK 4096u
#define DAK_FRAMEFORGE_MAX_FRAMES 30000u
#define DAK_FRAMEFORGE_MAX_DIMENSION 8192u
#define DAK_FRAMEFORGE_MAX_PIXELS UINT64_C(33177600)
#define DAK_FRAMEFORGE_MAX_FPS 120u

typedef enum {
    DAK_FRAMEFORGE_OK = 0,
    DAK_FRAMEFORGE_INVALID_ARGUMENT = 1,
    DAK_FRAMEFORGE_INVALID_PROJECT = 2,
    DAK_FRAMEFORGE_CAPACITY_EXCEEDED = 3,
    DAK_FRAMEFORGE_INVALID_KEYFRAMES = 4,
    DAK_FRAMEFORGE_BUFFER_TOO_SMALL = 5
} DakFrameForgeStatus;

typedef enum {
    DAK_FRAMEFORGE_EASE_LINEAR = 0,
    DAK_FRAMEFORGE_EASE_SMOOTH = 1,
    DAK_FRAMEFORGE_EASE_STEP = 2
} DakFrameForgeEasing;

typedef struct {
    uint64_t frame;
    float x;
    float y;
    float rotation_degrees;
    float scale_x;
    float scale_y;
    float opacity;
    uint32_t easing;
} DakFrameForgeKeyframe;

typedef struct {
    uint32_t track_id;
    const DakFrameForgeKeyframe *keyframes;
    size_t keyframe_count;
    uint32_t visible;
    uint32_t reserved;
} DakFrameForgeTrack;

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t frames_per_second;
    uint32_t frame_count;
    const DakFrameForgeTrack *tracks;
    size_t track_count;
    uint32_t reserved[2];
} DakFrameForgeProject;

typedef struct {
    float x;
    float y;
    float rotation_degrees;
    float scale_x;
    float scale_y;
    float opacity;
} DakFrameForgePose;

/* Pure, allocation-free, host/user-space contract. No GPU or filesystem calls. */
DakFrameForgeStatus dak_frameforge_validate_project(const DakFrameForgeProject *project);
DakFrameForgeStatus dak_frameforge_evaluate_track(
    const DakFrameForgeTrack *track,
    uint64_t frame,
    DakFrameForgePose *pose);
DakFrameForgeStatus dak_frameforge_evaluate_project(
    const DakFrameForgeProject *project,
    uint64_t frame,
    DakFrameForgePose *poses,
    size_t pose_capacity);

#ifdef __cplusplus
}
#endif

#endif
