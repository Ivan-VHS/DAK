#include "dak_cursor_profile.h"
#include <assert.h>
#include <string.h>
int main(void)
{
 dak_cursor_profile_v1 p;
 assert(dak_cursor_profile_validate(NULL)==DAK_CURSOR_INVALID_ARGUMENT);
 dak_cursor_profile_defaults(&p);
 assert(p.version==DAK_CURSOR_PROFILE_VERSION && strcmp(p.theme_id,"mono-signal")==0);
 assert(p.size_px==32u && p.scale_mode==DAK_CURSOR_SCALE_SYSTEM);
 assert(dak_cursor_profile_validate(&p)==DAK_CURSOR_OK);
 p.reduced_motion=true; p.animation_enabled=true; p.trail_enabled=true;
 assert(dak_cursor_profile_normalize(&p)==DAK_CURSOR_OK);
 assert(!p.animation_enabled && !p.trail_enabled);
 dak_cursor_profile_defaults(&p); (void)strcpy(p.theme_id,"unknown-theme");
 assert(dak_cursor_profile_validate(&p)==DAK_CURSOR_UNSUPPORTED_THEME);
 dak_cursor_profile_defaults(&p); p.size_px=15u;
 assert(dak_cursor_profile_validate(&p)==DAK_CURSOR_INVALID_PROFILE);
 dak_cursor_profile_defaults(&p); p.size_px=97u;
 assert(dak_cursor_profile_validate(&p)==DAK_CURSOR_INVALID_PROFILE);
 dak_cursor_profile_defaults(&p); p.animation_speed_percent=24u;
 assert(dak_cursor_profile_validate(&p)==DAK_CURSOR_INVALID_PROFILE);
 dak_cursor_profile_defaults(&p); p.scale_mode=(dak_cursor_scale_mode)99;
 assert(dak_cursor_profile_validate(&p)==DAK_CURSOR_INVALID_PROFILE);
 assert(strcmp(dak_cursor_role_name(DAK_CURSOR_ROLE_POINTER),"pointer")==0);
 assert(strcmp(dak_cursor_role_name((dak_cursor_role)99),"default")==0);
 return 0;
}
