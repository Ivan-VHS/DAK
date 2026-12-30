#include "potreby/visual_contract.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_default_profile_is_complete(void) {
    PotrebyVisualProfile profile;
    assert(potreby_visual_profile_default(&profile) == POTREBY_VISUAL_OK);
    assert(potreby_visual_profile_validate(&profile) == POTREBY_VISUAL_OK);
    assert(potreby_visual_standard_rule_count() == 100U);
    assert(profile.logical_width == 320U && profile.logical_height == 180U);
    assert(profile.output_width == 960U && profile.output_height == 540U);
    assert(profile.pivot == POTREBY_VISUAL_PIVOT_FEET_CENTER);
    assert(profile.sampler == POTREBY_VISUAL_SAMPLER_NEAREST);
}

static void test_profile_rejects_drift(void) {
    PotrebyVisualProfile profile;
    assert(potreby_visual_profile_default(&profile) == POTREBY_VISUAL_OK);
    profile.output_width = 959U;
    assert(potreby_visual_profile_validate(&profile) == POTREBY_VISUAL_INVALID_PROFILE);
    assert(potreby_visual_profile_default(&profile) == POTREBY_VISUAL_OK);
    profile.pivot = 0U;
    assert(potreby_visual_profile_validate(&profile) == POTREBY_VISUAL_INVALID_PROFILE);
    assert(potreby_visual_profile_default(&profile) == POTREBY_VISUAL_OK);
    profile.nonhuman_guard_mask = 0U;
    assert(potreby_visual_profile_validate(&profile) == POTREBY_VISUAL_INVALID_PROFILE);
}

static void test_atlas_accepts_consistent_nearest_pages(void) {
    const PotrebyVisualAtlasPage pages[2] = {
        {128U, 128U, 7U, 1U, POTREBY_VISUAL_PIXEL_RGBA8, POTREBY_VISUAL_ALPHA_STRAIGHT},
        {128U, 128U, 7U, 1U, POTREBY_VISUAL_PIXEL_RGBA8, POTREBY_VISUAL_ALPHA_STRAIGHT}
    };
    const PotrebyVisualSpriteFrame frames[2] = {
        {0U, 3U, 3U, 32U, 48U, 16U, 48U, 3U, 0U, POTREBY_VISUAL_SAMPLER_NEAREST, 0U, 0U, {0U,0U,0U}},
        {1U, 40U, 3U, 32U, 48U, 16U, 48U, 3U, 0U, POTREBY_VISUAL_SAMPLER_NEAREST, 0U, 0U, {0U,0U,0U}}
    };
    assert(potreby_visual_atlas_validate(pages, 2U, frames, 2U, 24U) == POTREBY_VISUAL_OK);
}

static void test_atlas_rejects_bleed_and_mip_errors(void) {
    PotrebyVisualAtlasPage page = {
        128U, 128U, 3U, 2U, POTREBY_VISUAL_PIXEL_RGBA8, POTREBY_VISUAL_ALPHA_PREMULTIPLIED
    };
    PotrebyVisualSpriteFrame frame = {
        0U, 3U, 3U, 32U, 48U, 16U, 48U, 3U, 0U,
        POTREBY_VISUAL_SAMPLER_NEAREST, 1U, 1U, {0U,0U,0U}
    };
    assert(potreby_visual_atlas_validate(&page, 1U, &frame, 1U, 24U) ==
           POTREBY_VISUAL_INVALID_FRAME);
    frame.page_index = 0U;
    frame.edge_extruded_mip_levels = 2U;
    assert(potreby_visual_atlas_validate(&page, 1U, &frame, 1U, 24U) == POTREBY_VISUAL_OK);
    frame.sampler = POTREBY_VISUAL_SAMPLER_LINEAR;
    assert(potreby_visual_atlas_validate(&page, 1U, &frame, 1U, 24U) ==
           POTREBY_VISUAL_INVALID_FRAME);
}

static void test_indexed_atlas_requires_palette_and_premultiplied_palette(void) {
    PotrebyVisualAtlasPage page = {
        64U, 64U, 9U, 1U, POTREBY_VISUAL_PIXEL_INDEX8, POTREBY_VISUAL_ALPHA_PREMULTIPLIED
    };
    PotrebyVisualSpriteFrame frame = {
        0U, 3U, 3U, 16U, 24U, 8U, 24U, 3U, 23U,
        POTREBY_VISUAL_SAMPLER_NEAREST, 0U, 0U, {0U,0U,0U}
    };
    assert(potreby_visual_atlas_validate(&page, 1U, &frame, 1U, 24U) == POTREBY_VISUAL_OK);
    frame.palette_index = 24U;
    assert(potreby_visual_atlas_validate(&page, 1U, &frame, 1U, 24U) ==
           POTREBY_VISUAL_INVALID_FRAME);
}

static void test_animation_phases_match_authoritative_frame_data(void) {
    const PotrebyVisualAnimationContract clip = {
        12U, 60U, 4U, 3U, 5U,
        5U, 2U, 10U,
        5U, 2U, 10U,
        1U, 1U, 1U, POTREBY_VISUAL_MIRROR_SYMMETRIC_ONLY
    };
    PotrebyVisualAnimationContract invalid = clip;
    assert(potreby_visual_animation_validate(&clip) == POTREBY_VISUAL_OK);
    invalid.clip_active_ticks = 3U;
    assert(potreby_visual_animation_validate(&invalid) == POTREBY_VISUAL_INVALID_ANIMATION);
}

static void test_vfx_has_bounded_occlusion_and_accessibility(void) {
    PotrebyVisualVfxContract vfx = {
        750U, 10U, 18U, 3U, 1U, 1U, 1U, 0U
    };
    assert(potreby_visual_vfx_validate(&vfx) == POTREBY_VISUAL_OK);
    vfx.fighter_occlusion_frames = 4U;
    assert(potreby_visual_vfx_validate(&vfx) == POTREBY_VISUAL_INVALID_VFX);
}

static void test_exceptions_are_owned_approved_and_expiring(void) {
    const PotrebyVisualException exception_record = {
        64U, UINT64_C(1790000000), 1U,
        "art-owner", "qa-reviewer", "intentional authored hit spark",
        "evidence/golden/exception-064.png"
    };
    PotrebyVisualException invalid = exception_record;
    assert(potreby_visual_exception_validate(&exception_record) == POTREBY_VISUAL_OK);
    invalid.rule_id = 101U;
    assert(potreby_visual_exception_validate(&invalid) == POTREBY_VISUAL_INVALID_EXCEPTION);
    invalid = exception_record;
    invalid.evidence_ref[0] = '\0';
    assert(potreby_visual_exception_validate(&invalid) == POTREBY_VISUAL_INVALID_EXCEPTION);
}

int main(void) {
    test_default_profile_is_complete();
    test_profile_rejects_drift();
    test_atlas_accepts_consistent_nearest_pages();
    test_atlas_rejects_bleed_and_mip_errors();
    test_indexed_atlas_requires_palette_and_premultiplied_palette();
    test_animation_phases_match_authoritative_frame_data();
    test_vfx_has_bounded_occlusion_and_accessibility();
    test_exceptions_are_owned_approved_and_expiring();
    puts("Potreby 100-rule visual contract tests passed.");
    return 0;
}
