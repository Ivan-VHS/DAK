#include "potreby/hyr_presentation_bridge.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const uint32_t test_atlas_pixels[2] = {
    UINT32_C(0xffff2020),
    UINT32_C(0xff2050ff)
};
static const HyrPresentationFrame red_frame = {
    0U, 0U, 1U, 1U, 0, 0, 8U, 0U, 0U
};
static const HyrPresentationFrame blue_frame = {
    1U, 0U, 1U, 1U, 0, 0, 8U, 0U, 0U
};

static void make_assets(PotrebyHyrFighterAssets assets[POTREBY_FIGHTER_COUNT]) {
    uint8_t fighter;
    uint8_t motion;

    memset(assets, 0, sizeof(PotrebyHyrFighterAssets) * POTREBY_FIGHTER_COUNT);
    for (fighter = 0U; fighter < POTREBY_FIGHTER_COUNT; ++fighter) {
        const HyrPresentationFrame *frame = fighter == 0U ? &red_frame : &blue_frame;
        assets[fighter].atlas = (HyrPresentationAtlas){
            test_atlas_pixels, sizeof(test_atlas_pixels), 2U, 1U, 2U
        };
        assets[fighter].scale_x_q16 = HYR_PRESENTATION_Q16_ONE;
        assets[fighter].scale_y_q16 = HYR_PRESENTATION_Q16_ONE;
        assets[fighter].layer = (int16_t)fighter;
        assets[fighter].tint_argb = UINT32_C(0xffffffff);
        for (motion = 0U; motion < POTREBY_HYR_PRESENTATION_MOTION_COUNT; ++motion) {
            assets[fighter].clips[motion] = (HyrPresentationClip){ frame, 1U, 1U, 0U };
        }
    }
}

static PotrebyMatchSnapshot make_snapshot(void) {
    PotrebyMatch match;
    PotrebyMatchSnapshot snapshot;

    assert(potreby_match_init(&match, "ivan", "mora", 400U, 99U) == POTREBY_OK);
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    return snapshot;
}

static void test_motion_mapping(void) {
    PotrebyFighterSnapshot fighter;
    memset(&fighter, 0, sizeof(fighter));
    fighter.facing = 1;
    fighter.max_health = 1000U;
    fighter.health = 1000U;
    fighter.state = POTREBY_STATE_IDLE;

    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_IDLE);
    fighter.is_moving = 1U;
    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_WALK);
    fighter.is_moving = 0U;
    fighter.state = POTREBY_STATE_STARTUP;
    fighter.current_move = POTREBY_MOVE_LIGHT;
    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_ATTACK_LIGHT);
    fighter.current_move = POTREBY_MOVE_HEAVY;
    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_ATTACK_HEAVY);
    fighter.state = POTREBY_STATE_ACTIVE;
    fighter.current_move = POTREBY_MOVE_SPECIAL;
    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_ATTACK_SPECIAL);
    fighter.state = POTREBY_STATE_IDLE;
    fighter.is_guarding = 1U;
    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_GUARD);
    fighter.is_guarding = 0U;
    fighter.state = POTREBY_STATE_BLOCKSTUN;
    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_GUARD);
    fighter.state = POTREBY_STATE_HITSTUN;
    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_HIT_REACTION);
    fighter.state = POTREBY_STATE_KO;
    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_HIT_REACTION);
    fighter.facing = 0;
    assert(potreby_hyr_presentation_motion_for_fighter(&fighter) ==
           POTREBY_HYR_MOTION_INVALID);
}

static void test_cpu_render_and_track_advance(void) {
    PotrebyMatchSnapshot snapshot = make_snapshot();
    PotrebyHyrFighterAssets assets[POTREBY_FIGHTER_COUNT];
    PotrebyHyrPresentationBridge bridge;
    HyrPresentationSurface target;
    HyrPresentationCamera camera = {
        200 * HYR_PRESENTATION_Q16_ONE, 0, HYR_PRESENTATION_Q16_ONE
    };
    uint32_t framebuffer[400U * 80U];

    make_assets(assets);
    assert(potreby_hyr_presentation_init(&bridge, assets, &snapshot) == POTREBY_HYR_OK);
    assert(bridge.tracks[0].motion == POTREBY_HYR_MOTION_IDLE);
    assert(bridge.tracks[1].motion == POTREBY_HYR_MOTION_IDLE);

    target = (HyrPresentationSurface){
        framebuffer, sizeof(framebuffer), 400U, 80U, 400U
    };
    assert(potreby_hyr_presentation_render(
        &bridge, &snapshot, 0U, target, camera, 0U) == POTREBY_HYR_OK);
    assert(framebuffer[40U * 400U + 100U] == UINT32_C(0xffff2020));
    assert(framebuffer[40U * 400U + 300U] == UINT32_C(0xff2050ff));

    snapshot.frame_index = 3U;
    assert(potreby_hyr_presentation_advance(&bridge, &snapshot) == POTREBY_HYR_OK);
    assert(bridge.tracks[0].player.elapsed_ticks == 3U);

    snapshot.fighters[0].state = POTREBY_STATE_ACTIVE;
    snapshot.fighters[0].current_move = POTREBY_MOVE_HEAVY;
    assert(potreby_hyr_presentation_advance(&bridge, &snapshot) == POTREBY_HYR_OK);
    assert(bridge.tracks[0].motion == POTREBY_HYR_MOTION_ATTACK_HEAVY);
    assert(bridge.tracks[0].player.frame_index == 0U);
    assert(bridge.tracks[0].player.elapsed_ticks == 0U);

    snapshot.frame_index = 2U;
    assert(potreby_hyr_presentation_advance(&bridge, &snapshot) ==
           POTREBY_HYR_STALE_FRAME);
    snapshot.frame_index = 3U + HYR_PRESENTATION_MAX_ADVANCE_TICKS + 1U;
    assert(potreby_hyr_presentation_advance(&bridge, &snapshot) ==
           POTREBY_HYR_CAPACITY_EXCEEDED);
}

static void test_hitstop_freezes_presentation_clock(void) {
    PotrebyMatch match;
    PotrebyMatchSnapshot snapshot;
    PotrebyHyrFighterAssets assets[POTREBY_FIGHTER_COUNT];
    PotrebyHyrPresentationBridge bridge;
    uint16_t elapsed_before;

    assert(potreby_match_init(&match, "ivan", "mora", 400U, 99U) == POTREBY_OK);
    assert(potreby_match_submit_input(
        &match, 0U, 1U, POTREBY_BUTTON_LIGHT) == POTREBY_OK);
    assert(potreby_match_submit_input(&match, 0U, 2U, 0U) == POTREBY_OK);
    for (uint32_t frame = 0U; frame < 5U; ++frame) {
        assert(potreby_match_step(&match) == POTREBY_OK);
    }
    assert(match.hitstop_remaining > 0U);
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);

    make_assets(assets);
    assert(potreby_hyr_presentation_init(&bridge, assets, &snapshot) == POTREBY_HYR_OK);
    elapsed_before = bridge.tracks[0].player.elapsed_ticks;
    assert(potreby_match_step(&match) == POTREBY_OK);
    assert(potreby_match_snapshot(&match, &snapshot) == POTREBY_OK);
    assert(potreby_hyr_presentation_advance(&bridge, &snapshot) == POTREBY_HYR_OK);
    assert(bridge.tracks[0].player.elapsed_ticks == elapsed_before);
}

static void test_invalid_clips_and_bad_motion_are_rejected(void) {
    PotrebyMatchSnapshot snapshot = make_snapshot();
    PotrebyHyrFighterAssets assets[POTREBY_FIGHTER_COUNT];
    PotrebyHyrPresentationBridge bridge;
    static const HyrPresentationFrame event_frame = {
        0U, 0U, 1U, 1U, 0, 0, 1U, 0U, 1U
    };

    make_assets(assets);
    assets[0].scale_x_q16 = 0;
    assert(potreby_hyr_presentation_init(&bridge, assets, &snapshot) ==
           POTREBY_HYR_INVALID_ASSET);

    make_assets(assets);
    assets[1].clips[POTREBY_HYR_MOTION_IDLE].frames = &event_frame;
    assert(potreby_hyr_presentation_init(&bridge, assets, &snapshot) ==
           POTREBY_HYR_INVALID_ASSET);

    make_assets(assets);
    snapshot.fighters[0].current_move = POTREBY_MOVE_COUNT;
    snapshot.fighters[0].state = POTREBY_STATE_ACTIVE;
    assert(potreby_hyr_presentation_init(&bridge, assets, &snapshot) ==
           POTREBY_HYR_INVALID_ARGUMENT);
}

int main(void) {
    test_motion_mapping();
    test_cpu_render_and_track_advance();
    test_hitstop_freezes_presentation_clock();
    test_invalid_clips_and_bad_motion_are_rejected();
    puts("Potreby / HopeYouRise presentation bridge tests passed.");
    return 0;
}
