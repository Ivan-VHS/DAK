#include "mora_visual_profile.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    const DakMoraVisualProfile *dark = dak_mora_visual_profile_2027_dark();
    const DakMoraVisualProfile *light = dak_mora_visual_profile_2027_light();
    const DakMoraVisualProfile *selected = dak_mora_visual_profile_default();
    DakMoraVisualProfile invalid;

    assert(dark != NULL && light != NULL && selected == dark);
    assert(dak_mora_visual_profile_validate(dark) == 0U);
    assert(dak_mora_visual_profile_validate(light) == 0U);
    assert(dak_mora_visual_profile_validate(NULL) != 0U);

    assert(dark->profile_id == DAK_MORA_VISUAL_PROFILE_ID_2027);
    assert(dark->canvas == UINT32_C(0x090A0D));
    assert(dark->accent == UINT32_C(0xE3B72F));
    assert(dark->on_accent == UINT32_C(0x090A0D));
    assert(dark->success == UINT32_C(0x8CC9A6));
    assert(light->page == UINT32_C(0xF6F4EE));
    assert(light->on_accent == UINT32_C(0x171815));
    assert(light->danger == UINT32_C(0x803F49));
    assert(dark->minimum_target_px == 44U);
    assert(dark->max_elevation_levels == 3U && dark->glass_layers == 1U);
    assert(dark->reduced_motion_ms == 0U);
    assert(dark->spacing_px[0] == 4U && dark->spacing_px[6] == 36U);

    assert(dak_mora_visual_blend(UINT32_C(0x000000), UINT32_C(0xFFFFFF), 0U)
           == UINT32_C(0x000000));
    assert(dak_mora_visual_blend(UINT32_C(0x000000), UINT32_C(0xFFFFFF), 100U)
           == UINT32_C(0xFFFFFF));
    assert(dak_mora_visual_blend(UINT32_C(0x000000), UINT32_C(0xFFFFFF), 50U)
           == UINT32_C(0x808080));
    assert(dak_mora_visual_blend(UINT32_C(0x000000), UINT32_C(0xFFFFFF), 101U) == 0U);

    invalid = *dark;
    invalid.minimum_target_px = 32U;
    assert((dak_mora_visual_profile_validate(&invalid) & (UINT32_C(1) << 3)) != 0U);
    invalid = *dark;
    invalid.spacing_px[4] = invalid.spacing_px[3];
    assert((dak_mora_visual_profile_validate(&invalid) & (UINT32_C(1) << 4)) != 0U);
    invalid = *dark;
    invalid.motion_spatial_ms = 900U;
    assert((dak_mora_visual_profile_validate(&invalid) & (UINT32_C(1) << 5)) != 0U);
    invalid = *dark;
    invalid.accent = invalid.success;
    assert((dak_mora_visual_profile_validate(&invalid) & (UINT32_C(1) << 6)) != 0U);
    invalid = *dark;
    invalid.abi_version += 1U;
    assert((dak_mora_visual_profile_validate(&invalid) & (UINT32_C(1) << 1)) != 0U);

    puts("MORA native visual profile: PASS");
    return 0;
}
