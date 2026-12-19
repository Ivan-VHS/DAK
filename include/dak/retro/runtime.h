#ifndef DAK_RETRO_RUNTIME_H
#define DAK_RETRO_RUNTIME_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_RETRO_ABI_MAJOR 1U
#define DAK_RETRO_ABI_MINOR 0U
#define DAK_RETRO_ID_MAX 64U
#define DAK_RETRO_NAME_MAX 128U
#define DAK_RETRO_MAX_FRAME_DIMENSION 16384U
#define DAK_RETRO_MAX_AUDIO_CHANNELS 8U
typedef enum DakRetroStatus { DAK_RETRO_OK=0, DAK_RETRO_INVALID_ARGUMENT, DAK_RETRO_ABI_MISMATCH, DAK_RETRO_UNSUPPORTED_SYSTEM, DAK_RETRO_INVALID_CORE, DAK_RETRO_INVALID_STATE, DAK_RETRO_NOT_READY, DAK_RETRO_BUFFER_TOO_SMALL } DakRetroStatus;
typedef enum DakRetroSystem { DAK_RETRO_SYSTEM_UNKNOWN=0, DAK_RETRO_SYSTEM_ATARI_2600, DAK_RETRO_SYSTEM_NES, DAK_RETRO_SYSTEM_MASTER_SYSTEM, DAK_RETRO_SYSTEM_GAME_BOY, DAK_RETRO_SYSTEM_PC_ENGINE, DAK_RETRO_SYSTEM_MEGA_DRIVE, DAK_RETRO_SYSTEM_SUPER_NES, DAK_RETRO_SYSTEM_GAME_GEAR, DAK_RETRO_SYSTEM_GAME_BOY_ADVANCE, DAK_RETRO_SYSTEM_PLAYSTATION, DAK_RETRO_SYSTEM_SEGA_SATURN, DAK_RETRO_SYSTEM_NINTENDO_64, DAK_RETRO_SYSTEM_DREAMCAST, DAK_RETRO_SYSTEM_ARCADE, DAK_RETRO_SYSTEM_DOS, DAK_RETRO_SYSTEM_ZX_SPECTRUM, DAK_RETRO_SYSTEM_COMMODORE_64, DAK_RETRO_SYSTEM_PSP } DakRetroSystem;
typedef enum DakRetroCapability { DAK_RETRO_CAP_VIDEO=UINT64_C(1)<<0, DAK_RETRO_CAP_AUDIO=UINT64_C(1)<<1, DAK_RETRO_CAP_INPUT=UINT64_C(1)<<2, DAK_RETRO_CAP_SAVE_STATE=UINT64_C(1)<<3, DAK_RETRO_CAP_CHEAT_CODES=UINT64_C(1)<<4, DAK_RETRO_CAP_NETPLAY=UINT64_C(1)<<5, DAK_RETRO_CAP_REWIND=UINT64_C(1)<<6, DAK_RETRO_CAP_RUNAHEAD=UINT64_C(1)<<7 } DakRetroCapability;
typedef enum DakRetroSessionState { DAK_RETRO_SESSION_EMPTY=0, DAK_RETRO_SESSION_READY, DAK_RETRO_SESSION_RUNNING, DAK_RETRO_SESSION_PAUSED, DAK_RETRO_SESSION_STOPPED, DAK_RETRO_SESSION_FAILED } DakRetroSessionState;
typedef enum DakRetroPixelFormat { DAK_RETRO_PIXEL_XRGB8888=1, DAK_RETRO_PIXEL_RGB565=2, DAK_RETRO_PIXEL_0RGB1555=3 } DakRetroPixelFormat;
typedef struct DakRetroCoreDescriptor { uint32_t struct_size; uint16_t abi_major; uint16_t abi_minor; char core_id[DAK_RETRO_ID_MAX]; char display_name[DAK_RETRO_NAME_MAX]; uint32_t system; uint32_t core_version; uint64_t capabilities; uint32_t max_width; uint32_t max_height; uint32_t max_audio_sample_rate; uint32_t max_audio_channels; uint8_t deterministic; uint8_t reserved[7]; } DakRetroCoreDescriptor;
typedef struct DakRetroSession { uint32_t struct_size; uint32_t state; uint64_t generation; uint64_t frame_index; uint64_t last_input_sequence; uint32_t system; uint32_t reserved; char core_id[DAK_RETRO_ID_MAX]; } DakRetroSession;
typedef struct DakRetroFrame { uint32_t struct_size; uint32_t width; uint32_t height; uint32_t pitch_bytes; uint32_t pixel_format; const void *pixels; size_t pixels_size; uint64_t frame_index; uint64_t emulated_time_ns; } DakRetroFrame;
typedef struct DakRetroInputEvent { uint32_t struct_size; uint32_t device_kind; uint64_t sequence; uint64_t device_id; uint32_t control; int32_t value; uint64_t captured_monotonic_ns; } DakRetroInputEvent;
typedef struct DakRetroAudioBlock { uint32_t struct_size; uint32_t sample_rate; uint32_t channels; uint32_t frames; const int16_t *samples; size_t sample_count; uint64_t first_sample_time_ns; } DakRetroAudioBlock;
typedef struct DakRetroSaveStateInfo { uint32_t struct_size; uint32_t format_version; uint64_t payload_size; uint64_t content_digest_hi; uint64_t content_digest_lo; uint64_t frame_index; uint64_t emulated_time_ns; } DakRetroSaveStateInfo;
const char *dak_retro_status_name(DakRetroStatus status);
const char *dak_retro_system_name(DakRetroSystem system);
DakRetroStatus dak_retro_core_validate(const DakRetroCoreDescriptor *core);
DakRetroStatus dak_retro_session_init(DakRetroSession *session, const DakRetroCoreDescriptor *core, uint64_t generation);
DakRetroStatus dak_retro_session_start(DakRetroSession *session);
DakRetroStatus dak_retro_session_pause(DakRetroSession *session);
DakRetroStatus dak_retro_session_resume(DakRetroSession *session);
DakRetroStatus dak_retro_session_stop(DakRetroSession *session);
DakRetroStatus dak_retro_session_accept_input(DakRetroSession *session, const DakRetroInputEvent *event);
DakRetroStatus dak_retro_session_accept_frame(DakRetroSession *session, const DakRetroFrame *frame);
DakRetroStatus dak_retro_audio_validate(const DakRetroAudioBlock *block);
#ifdef __cplusplus
}
#endif
#endif
