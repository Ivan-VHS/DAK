#include "dak/frameforge.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static void assert_near(float actual, float expected)
{
    assert(fabsf(actual - expected) < 0.001f);
}

static void test_linear_interpolation(void)
{
    const DakFrameForgeKeyframe keys[] = {
        {0u, 0.0f, 10.0f, 0.0f, 1.0f, 1.0f, 1.0f, DAK_FRAMEFORGE_EASE_LINEAR},
        {10u, 100.0f, 30.0f, 90.0f, 2.0f, 3.0f, 0.5f, DAK_FRAMEFORGE_EASE_LINEAR}
    };
    const DakFrameForgeTrack track = {1u, keys, 2u, 1u, 0u};
    DakFrameForgePose pose;
    assert(dak_frameforge_evaluate_track(&track, 5u, &pose) == DAK_FRAMEFORGE_OK);
    assert_near(pose.x, 50.0f);
    assert_near(pose.y, 20.0f);
    assert_near(pose.rotation_degrees, 45.0f);
    assert_near(pose.scale_x, 1.5f);
    assert_near(pose.scale_y, 2.0f);
    assert_near(pose.opacity, 0.75f);
}

static void test_smooth_and_step_easing(void)
{
    const DakFrameForgeKeyframe smooth[] = {
        {0u, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, DAK_FRAMEFORGE_EASE_SMOOTH},
        {10u, 100.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, DAK_FRAMEFORGE_EASE_LINEAR}
    };
    const DakFrameForgeKeyframe step[] = {
        {0u, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, DAK_FRAMEFORGE_EASE_STEP},
        {10u, 100.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, DAK_FRAMEFORGE_EASE_LINEAR}
    };
    const DakFrameForgeTrack smooth_track = {1u, smooth, 2u, 1u, 0u};
    const DakFrameForgeTrack step_track = {2u, step, 2u, 1u, 0u};
    DakFrameForgePose pose;
    assert(dak_frameforge_evaluate_track(&smooth_track, 5u, &pose) == DAK_FRAMEFORGE_OK);
    assert_near(pose.x, 50.0f);
    assert(dak_frameforge_evaluate_track(&smooth_track, 2u, &pose) == DAK_FRAMEFORGE_OK);
    assert(pose.x > 0.0f && pose.x < 20.0f);
    assert(dak_frameforge_evaluate_track(&step_track, 9u, &pose) == DAK_FRAMEFORGE_OK);
    assert_near(pose.x, 0.0f);
}

static void test_project_limits_and_output_capacity(void)
{
    const DakFrameForgeKeyframe key = {
        0u, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, DAK_FRAMEFORGE_EASE_LINEAR
    };
    const DakFrameForgeTrack track = {1u, &key, 1u, 1u, 0u};
    const DakFrameForgeProject project = {1920u, 1080u, 24u, 120u, &track, 1u, {0u, 0u}};
    DakFrameForgePose pose;
    assert(dak_frameforge_validate_project(&project) == DAK_FRAMEFORGE_OK);
    assert(dak_frameforge_evaluate_project(&project, 0u, NULL, 0u)
        == DAK_FRAMEFORGE_BUFFER_TOO_SMALL);
    assert(dak_frameforge_evaluate_project(&project, 120u, &pose, 1u)
        == DAK_FRAMEFORGE_INVALID_ARGUMENT);
    {
        DakFrameForgeProject invalid = project;
        invalid.width = 8192u;
        invalid.height = 8192u;
        assert(dak_frameforge_validate_project(&invalid) == DAK_FRAMEFORGE_INVALID_PROJECT);
    }
    {
        DakFrameForgeProject invalid = project;
        invalid.frames_per_second = 121u;
        assert(dak_frameforge_validate_project(&invalid) == DAK_FRAMEFORGE_INVALID_PROJECT);
    }
}

static void test_malformed_keyframes_are_rejected(void)
{
    DakFrameForgeKeyframe bad_order[] = {
        {10u, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, DAK_FRAMEFORGE_EASE_LINEAR},
        {5u, 100.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, DAK_FRAMEFORGE_EASE_LINEAR}
    };
    const DakFrameForgeTrack track = {1u, bad_order, 2u, 1u, 0u};
    const DakFrameForgeProject project = {1280u, 720u, 24u, 24u, &track, 1u, {0u, 0u}};
    assert(dak_frameforge_validate_project(&project) == DAK_FRAMEFORGE_INVALID_KEYFRAMES);
    bad_order[1].frame = 12u;
    bad_order[1].scale_x = 0.0f;
    assert(dak_frameforge_validate_project(&project) == DAK_FRAMEFORGE_INVALID_KEYFRAMES);
}

int main(void)
{
    test_linear_interpolation();
    test_smooth_and_step_easing();
    test_project_limits_and_output_capacity();
    test_malformed_keyframes_are_rejected();
    puts("DAK_FRAMEFORGE_CORE_OK");
    return 0;
}
