#ifndef DAK_AUDIO_H
#define DAK_AUDIO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_AUDIO_MAX_DEVICES 8u
#define DAK_AUDIO_MAX_CHANNELS 8u
#define DAK_AUDIO_MAX_RATE 192000u
#define DAK_AUDIO_MAX_BUFFER_BYTES 262144u

typedef enum {
    DAK_AUDIO_U8 = 1,
    DAK_AUDIO_S16_LE,
    DAK_AUDIO_S24_LE,
    DAK_AUDIO_S32_LE,
    DAK_AUDIO_F32_LE
} DAKAudioSampleFormat;

typedef struct {
    uint32_t sample_rate;
    uint16_t channels;
    uint16_t format;
} DAKAudioFormat;

typedef struct {
    const void *samples;
    uint64_t frame_count;
    void *completion_context;
    void (*completion)(void *context, int32_t status);
} DAKAudioBuffer;

typedef struct {
    void *context;
    int32_t (*open)(void *context, const DAKAudioFormat *format);
    int32_t (*submit)(void *context, const DAKAudioBuffer *buffer);
    int32_t (*pause)(void *context, int paused);
    int32_t (*close)(void *context);
} DAKAudioDriverV1;

typedef struct {
    uint32_t id;
    char name[32];
    DAKAudioFormat format;
    uint8_t registered;
    uint8_t opened;
} DAKAudioDeviceInfo;

/* PCM device services are part of DAK only; drivers retain hardware access. */
int32_t dak_audio_register(const char *name, const DAKAudioDriverV1 *driver,
                              uint32_t *device_id);
int32_t dak_audio_open(uint32_t device_id, const DAKAudioFormat *format);
int32_t dak_audio_submit(uint32_t device_id, const DAKAudioBuffer *buffer);
int32_t dak_audio_pause(uint32_t device_id, int paused);
int32_t dak_audio_close(uint32_t device_id);
int32_t dak_audio_device_info(uint32_t device_id, DAKAudioDeviceInfo *info);

#ifdef __cplusplus
}
#endif

#endif
