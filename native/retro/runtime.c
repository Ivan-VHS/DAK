#include "dak/retro/runtime.h"
#include <string.h>
static int bounded_string(const char *value, size_t capacity) { return value != NULL && memchr(value, '\0', capacity) != NULL && value[0] != '\0'; }
static int system_supported(uint32_t system) { return system > (uint32_t)DAK_RETRO_SYSTEM_UNKNOWN && system <= (uint32_t)DAK_RETRO_SYSTEM_PSP; }
const char *dak_retro_status_name(DakRetroStatus s) {
 switch(s) { case DAK_RETRO_OK:return "ok"; case DAK_RETRO_INVALID_ARGUMENT:return "invalid argument"; case DAK_RETRO_ABI_MISMATCH:return "ABI mismatch"; case DAK_RETRO_UNSUPPORTED_SYSTEM:return "unsupported system"; case DAK_RETRO_INVALID_CORE:return "invalid core descriptor"; case DAK_RETRO_INVALID_STATE:return "invalid session state"; case DAK_RETRO_NOT_READY:return "session is not ready"; case DAK_RETRO_BUFFER_TOO_SMALL:return "buffer is too small"; default:return "unknown retro status"; }
}
const char *dak_retro_system_name(DakRetroSystem s) {
 switch(s) { case DAK_RETRO_SYSTEM_ATARI_2600:return "Atari 2600"; case DAK_RETRO_SYSTEM_NES:return "NES / Famicom"; case DAK_RETRO_SYSTEM_MASTER_SYSTEM:return "Sega Master System"; case DAK_RETRO_SYSTEM_GAME_BOY:return "Game Boy"; case DAK_RETRO_SYSTEM_PC_ENGINE:return "PC Engine"; case DAK_RETRO_SYSTEM_MEGA_DRIVE:return "Mega Drive / Genesis"; case DAK_RETRO_SYSTEM_SUPER_NES:return "Super Nintendo"; case DAK_RETRO_SYSTEM_GAME_GEAR:return "Game Gear"; case DAK_RETRO_SYSTEM_GAME_BOY_ADVANCE:return "Game Boy Advance"; case DAK_RETRO_SYSTEM_PLAYSTATION:return "PlayStation"; case DAK_RETRO_SYSTEM_SEGA_SATURN:return "Sega Saturn"; case DAK_RETRO_SYSTEM_NINTENDO_64:return "Nintendo 64"; case DAK_RETRO_SYSTEM_DREAMCAST:return "Dreamcast"; case DAK_RETRO_SYSTEM_ARCADE:return "Arcade"; case DAK_RETRO_SYSTEM_DOS:return "DOS"; case DAK_RETRO_SYSTEM_ZX_SPECTRUM:return "ZX Spectrum"; case DAK_RETRO_SYSTEM_COMMODORE_64:return "Commodore 64"; case DAK_RETRO_SYSTEM_PSP:return "PlayStation Portable"; default:return "Unknown"; }
}
DakRetroStatus dak_retro_core_validate(const DakRetroCoreDescriptor *c) {
 const uint64_t known=DAK_RETRO_CAP_VIDEO|DAK_RETRO_CAP_AUDIO|DAK_RETRO_CAP_INPUT|DAK_RETRO_CAP_SAVE_STATE|DAK_RETRO_CAP_CHEAT_CODES|DAK_RETRO_CAP_NETPLAY|DAK_RETRO_CAP_REWIND|DAK_RETRO_CAP_RUNAHEAD;
 if(c==NULL||c->struct_size!=(uint32_t)sizeof(*c)) return DAK_RETRO_INVALID_ARGUMENT;
 if(c->abi_major!=DAK_RETRO_ABI_MAJOR||c->abi_minor>DAK_RETRO_ABI_MINOR) return DAK_RETRO_ABI_MISMATCH;
 if(!bounded_string(c->core_id,sizeof(c->core_id))||!bounded_string(c->display_name,sizeof(c->display_name))||!system_supported(c->system)||c->core_version==0U||(c->capabilities&~known)!=0U||(c->capabilities&(DAK_RETRO_CAP_VIDEO|DAK_RETRO_CAP_INPUT))!=(DAK_RETRO_CAP_VIDEO|DAK_RETRO_CAP_INPUT)||c->max_width==0U||c->max_height==0U||c->max_width>DAK_RETRO_MAX_FRAME_DIMENSION||c->max_height>DAK_RETRO_MAX_FRAME_DIMENSION||c->max_audio_sample_rate>384000U||c->max_audio_channels>DAK_RETRO_MAX_AUDIO_CHANNELS||c->deterministic>1U) return DAK_RETRO_INVALID_CORE;
 return DAK_RETRO_OK;
}
DakRetroStatus dak_retro_session_init(DakRetroSession *s,const DakRetroCoreDescriptor *c,uint64_t generation) {
 DakRetroStatus r; if(s==NULL||generation==0U)return DAK_RETRO_INVALID_ARGUMENT; r=dak_retro_core_validate(c); if(r!=DAK_RETRO_OK)return r;
 memset(s,0,sizeof(*s)); s->struct_size=(uint32_t)sizeof(*s); s->state=DAK_RETRO_SESSION_READY; s->generation=generation; s->system=c->system; memcpy(s->core_id,c->core_id,sizeof(s->core_id)); return DAK_RETRO_OK;
}
static DakRetroStatus transition(DakRetroSession *s,DakRetroSessionState from,DakRetroSessionState to) { if(s==NULL||s->struct_size!=(uint32_t)sizeof(*s))return DAK_RETRO_INVALID_ARGUMENT; if(s->state!=(uint32_t)from)return DAK_RETRO_INVALID_STATE; s->state=(uint32_t)to; return DAK_RETRO_OK; }
DakRetroStatus dak_retro_session_start(DakRetroSession *s){return transition(s,DAK_RETRO_SESSION_READY,DAK_RETRO_SESSION_RUNNING);}
DakRetroStatus dak_retro_session_pause(DakRetroSession *s){return transition(s,DAK_RETRO_SESSION_RUNNING,DAK_RETRO_SESSION_PAUSED);}
DakRetroStatus dak_retro_session_resume(DakRetroSession *s){return transition(s,DAK_RETRO_SESSION_PAUSED,DAK_RETRO_SESSION_RUNNING);}
DakRetroStatus dak_retro_session_stop(DakRetroSession *s) { if(s==NULL||s->struct_size!=(uint32_t)sizeof(*s))return DAK_RETRO_INVALID_ARGUMENT; if(s->state!=DAK_RETRO_SESSION_RUNNING&&s->state!=DAK_RETRO_SESSION_PAUSED&&s->state!=DAK_RETRO_SESSION_READY)return DAK_RETRO_INVALID_STATE; s->state=DAK_RETRO_SESSION_STOPPED; return DAK_RETRO_OK; }
DakRetroStatus dak_retro_session_accept_input(DakRetroSession *s,const DakRetroInputEvent *e) { if(s==NULL||e==NULL||s->struct_size!=(uint32_t)sizeof(*s)||e->struct_size!=(uint32_t)sizeof(*e))return DAK_RETRO_INVALID_ARGUMENT; if(s->state!=DAK_RETRO_SESSION_RUNNING)return DAK_RETRO_NOT_READY; if(e->sequence==0U||e->sequence<=s->last_input_sequence)return DAK_RETRO_INVALID_ARGUMENT; s->last_input_sequence=e->sequence; return DAK_RETRO_OK; }
DakRetroStatus dak_retro_session_accept_frame(DakRetroSession *s,const DakRetroFrame *f) {
 size_t bpp,pitch,required; if(s==NULL||f==NULL||s->struct_size!=(uint32_t)sizeof(*s)||f->struct_size!=(uint32_t)sizeof(*f))return DAK_RETRO_INVALID_ARGUMENT; if(s->state!=DAK_RETRO_SESSION_RUNNING)return DAK_RETRO_NOT_READY;
 if(f->pixels==NULL||f->width==0U||f->height==0U||f->width>DAK_RETRO_MAX_FRAME_DIMENSION||f->height>DAK_RETRO_MAX_FRAME_DIMENSION)return DAK_RETRO_INVALID_ARGUMENT;
 if(f->pixel_format==DAK_RETRO_PIXEL_XRGB8888)bpp=4U; else if(f->pixel_format==DAK_RETRO_PIXEL_RGB565||f->pixel_format==DAK_RETRO_PIXEL_0RGB1555)bpp=2U; else return DAK_RETRO_INVALID_ARGUMENT;
 if((size_t)f->width>SIZE_MAX/bpp)return DAK_RETRO_BUFFER_TOO_SMALL; pitch=(size_t)f->width*bpp;
 if((size_t)f->pitch_bytes<pitch||(size_t)f->height>SIZE_MAX/(size_t)f->pitch_bytes)return DAK_RETRO_BUFFER_TOO_SMALL;
 required=(size_t)f->pitch_bytes*(size_t)f->height; if(f->pixels_size<required)return DAK_RETRO_BUFFER_TOO_SMALL; if(f->frame_index<=s->frame_index)return DAK_RETRO_INVALID_ARGUMENT; s->frame_index=f->frame_index; return DAK_RETRO_OK;
}
DakRetroStatus dak_retro_audio_validate(const DakRetroAudioBlock *b) { size_t expected; if(b==NULL||b->struct_size!=(uint32_t)sizeof(*b))return DAK_RETRO_INVALID_ARGUMENT; if(b->sample_rate==0U||b->sample_rate>384000U||b->channels==0U||b->channels>DAK_RETRO_MAX_AUDIO_CHANNELS||b->samples==NULL||b->frames==0U||(size_t)b->frames>SIZE_MAX/(size_t)b->channels)return DAK_RETRO_INVALID_ARGUMENT; expected=(size_t)b->frames*(size_t)b->channels; return b->sample_count==expected?DAK_RETRO_OK:DAK_RETRO_BUFFER_TOO_SMALL; }
