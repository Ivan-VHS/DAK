#include "dak/game/visual_contract.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define REQUIRED_FLAGS (DAK_GAME_VISUAL_NEAREST_NEIGHBOR | DAK_GAME_VISUAL_PIXEL_SNAP | \
    DAK_GAME_VISUAL_FLOOR_CENTER_PIVOT | DAK_GAME_VISUAL_RIM_LIGHT | DAK_GAME_VISUAL_CONTACT_SHADOW | \
    DAK_GAME_VISUAL_DEBUG_OVERLAY | DAK_GAME_VISUAL_REDUCED_FLASH | DAK_GAME_VISUAL_REDUCED_SHAKE | \
    DAK_GAME_VISUAL_HUD_16_9 | DAK_GAME_VISUAL_HUD_16_10 | DAK_GAME_VISUAL_HUD_21_9 | \
    DAK_GAME_VISUAL_SELECTIVE_OUTLINE | DAK_GAME_VISUAL_CANONICAL_WHITE | DAK_GAME_VISUAL_MINIMAL_HUD | \
    DAK_GAME_VISUAL_HEADLESS | DAK_GAME_VISUAL_FACELESS | DAK_GAME_VISUAL_LIMBLESS | \
    DAK_GAME_VISUAL_NON_BILATERAL | DAK_GAME_VISUAL_NO_SKIN_OR_HAIR | \
    DAK_GAME_VISUAL_NO_PHOTOGRAPHIC_LIKENESS | DAK_GAME_VISUAL_NO_HUMAN_CLOTHING)

static DakGameVisualProfile make_profile(void) {
    DakGameVisualProfile p;
    memset(&p, 0, sizeof(p));
    p.struct_size = (uint32_t)sizeof(p);
    p.abi_major = DAK_GAME_VISUAL_ABI_MAJOR;
    p.abi_minor = DAK_GAME_VISUAL_ABI_MINOR;
    p.logical_width = 480U; p.logical_height = 270U; p.integer_scale = 3U;
    p.palette_colors = 24U; p.background_saturation_permille = 800U;
    p.hud_safe_margin_px = 16U; p.visual_flags = (uint32_t)REQUIRED_FLAGS;
    p.atlas_padding_px = 3U; p.outline_width_px = 1U; p.shape_modules = 5U;
    p.material_ramp_stops = 4U; p.logic_fps = 60U; p.main_light_sources = 1U;
    p.vfx_occlusion_frames = 3U; p.hit_reaction_archetypes = 5U;
    return p;
}
int main(void) {
    DakGameVisualProfile p = make_profile();
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_OK);
    assert(dak_game_visual_profile_validate(NULL) == DAK_GAME_VISUAL_INVALID_ARGUMENT);
    p = make_profile(); p.palette_colors = 15U;
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_INVALID_PALETTE);
    p = make_profile(); p.logical_width = 319U;
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_INVALID_CANVAS);
    p = make_profile(); p.atlas_padding_px = 1U;
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_INVALID_ATLAS_PADDING);
    p = make_profile(); p.vfx_occlusion_frames = 4U;
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_INVALID_VFX_OCCLUSION);
    p = make_profile(); p.logic_fps = 59U;
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_INVALID_FRAME_RATE);
    p = make_profile(); p.visual_flags |= DAK_GAME_VISUAL_BILINEAR_FILTER;
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_BILINEAR_FOR_PIXEL_ART);
    p = make_profile(); p.visual_flags &= ~((uint32_t)DAK_GAME_VISUAL_REDUCED_FLASH);
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_MISSING_REQUIRED_FLAG);
    p = make_profile(); p.shape_modules = 2U;
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_INVALID_SHAPE_MODULES);
    p = make_profile(); p.material_ramp_stops = 1U;
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_INVALID_MATERIAL_RAMP);
    p = make_profile(); p.visual_flags &= ~((uint32_t)DAK_GAME_VISUAL_HEADLESS);
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_MISSING_REQUIRED_FLAG);
    p = make_profile(); p.visual_flags |= (UINT32_C(1) << 22);
    assert(dak_game_visual_profile_validate(&p) == DAK_GAME_VISUAL_UNKNOWN_FLAGS);
    puts("DAK_POTREBY_VISUAL_CONTRACT_V1:PASS");
    return 0;
}
