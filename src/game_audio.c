#include "dak/audio/game_audio.h"

#include <math.h>
#include <string.h>

#define DAK_GAME_AUDIO_PI 3.14159265358979323846f
#define DAK_GAME_AUDIO_MAX_EFFECT_MS 1000.0f
#define DAK_GAME_AUDIO_REVERB_LINES 4U
#define DAK_GAME_AUDIO_DELAY_LINE 4U

static int finite_between(float value, float minimum, float maximum) {
    return isfinite(value) && value >= minimum && value <= maximum;
}

static int valid_output_channels(uint32_t channels) {
    return channels == 1U || channels == 2U || channels == 6U || channels == 8U;
}

const char *dak_game_audio_status_name(DakGameAudioStatus status) {
    switch (status) {
        case DAK_GAME_AUDIO_OK: return "ok";
        case DAK_GAME_AUDIO_INVALID_ARGUMENT: return "invalid argument";
        case DAK_GAME_AUDIO_ABI_MISMATCH: return "ABI mismatch";
        case DAK_GAME_AUDIO_NOT_INITIALIZED: return "engine not initialized";
        case DAK_GAME_AUDIO_UNSUPPORTED_PROFILE: return "unsupported platform profile";
        case DAK_GAME_AUDIO_FORMAT_MISMATCH: return "device format does not match profile";
        case DAK_GAME_AUDIO_QUEUE_FULL: return "audio command queue is full";
        case DAK_GAME_AUDIO_CAPACITY: return "audio capacity limit reached";
        case DAK_GAME_AUDIO_ATOMIC_NOT_LOCK_FREE: return "audio queue atomics are not lock-free";
        case DAK_GAME_AUDIO_SEQUENCE_EXHAUSTED: return "voice sequence exhausted";
        case DAK_GAME_AUDIO_EFFECT_MEMORY_REQUIRED: return "effect memory is required or too small";
        case DAK_GAME_AUDIO_BUFFER_TOO_SMALL: return "render buffer is too small";
        default: return "unknown audio status";
    }
}

DakGameAudioStatus dak_game_audio_profile_get(uint32_t profile_id,
                                               DakGameAudioProfile *profile_out) {
    DakGameAudioProfile profile;
    if (profile_out == NULL) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    memset(&profile, 0, sizeof(profile));
    profile.profile_id = profile_id;
    switch (profile_id) {
        case DAK_GAME_AUDIO_PROFILE_ARCADE_8BIT_MONO:
            profile.sample_rate_hz = 22050U;
            profile.channels = 1U;
            profile.bit_depth = 8U;
            profile.bandwidth_hz = 9500U;
            profile.nominal_period_frames = 256U;
            profile.noise_floor = 0.0008f;
            break;
        case DAK_GAME_AUDIO_PROFILE_HANDHELD_16BIT:
            profile.sample_rate_hz = 32000U;
            profile.channels = 2U;
            profile.bit_depth = 16U;
            profile.bandwidth_hz = 14500U;
            profile.nominal_period_frames = 256U;
            profile.noise_floor = 0.00003f;
            break;
        case DAK_GAME_AUDIO_PROFILE_DISC_ERA_32K:
            profile.sample_rate_hz = 32000U;
            profile.channels = 2U;
            profile.bit_depth = 16U;
            profile.bandwidth_hz = 15000U;
            profile.nominal_period_frames = 256U;
            profile.noise_floor = 0.00002f;
            break;
        case DAK_GAME_AUDIO_PROFILE_CD_ERA_44K:
            profile.sample_rate_hz = 44100U;
            profile.channels = 2U;
            profile.bit_depth = 16U;
            profile.bandwidth_hz = 20000U;
            profile.nominal_period_frames = 256U;
            profile.noise_floor = 0.00001f;
            break;
        case DAK_GAME_AUDIO_PROFILE_EARLY_3D_48K:
            profile.sample_rate_hz = 48000U;
            profile.channels = 2U;
            profile.bit_depth = 16U;
            profile.bandwidth_hz = 22000U;
            profile.nominal_period_frames = 256U;
            profile.noise_floor = 0.000008f;
            break;
        case DAK_GAME_AUDIO_PROFILE_MODERN_CONSOLE_51:
            profile.sample_rate_hz = 48000U;
            profile.channels = 6U;
            profile.bit_depth = 24U;
            profile.bandwidth_hz = 22000U;
            profile.nominal_period_frames = 128U;
            profile.noise_floor = 0.000001f;
            break;
        case DAK_GAME_AUDIO_PROFILE_MODERN_PC_96K:
            profile.sample_rate_hz = 96000U;
            profile.channels = 2U;
            profile.bit_depth = 24U;
            profile.bandwidth_hz = 40000U;
            profile.nominal_period_frames = 128U;
            profile.noise_floor = 0.000001f;
            break;
        case DAK_GAME_AUDIO_PROFILE_NATIVE_STUDIO_96K:
            profile.sample_rate_hz = 96000U;
            profile.channels = 2U;
            profile.bit_depth = 32U;
            profile.bandwidth_hz = 42000U;
            profile.nominal_period_frames = 64U;
            profile.noise_floor = 0.0f;
            break;
        default:
            return DAK_GAME_AUDIO_UNSUPPORTED_PROFILE;
    }
    *profile_out = profile;
    return DAK_GAME_AUDIO_OK;
}

size_t dak_game_audio_effect_memory_required(uint32_t output_channels,
                                              uint32_t effect_memory_frames) {
    size_t channels;
    size_t required;
    if (!valid_output_channels(output_channels) || effect_memory_frames == 0U) return 0U;
    channels = output_channels < 2U ? 2U : (size_t)output_channels;
    if (channels > SIZE_MAX / (size_t)DAK_GAME_AUDIO_BUS_COUNT) return 0U;
    required = channels * (size_t)DAK_GAME_AUDIO_BUS_COUNT;
    if (required > SIZE_MAX / (size_t)DAK_GAME_AUDIO_EFFECT_LINES) return 0U;
    required *= (size_t)DAK_GAME_AUDIO_EFFECT_LINES;
    if (required > SIZE_MAX / (size_t)effect_memory_frames) return 0U;
    required *= (size_t)effect_memory_frames;
    return required;
}

static DakGameAudioBusParams default_bus_params(void) {
    DakGameAudioBusParams params;
    params.gain = 1.0f;
    params.lowpass_hz = 0.0f;
    params.highpass_hz = 0.0f;
    params.saturation = 0.0f;
    params.compressor_threshold = 1.0f;
    params.compressor_ratio = 1.0f;
    params.delay_ms = 0.0f;
    params.delay_feedback = 0.0f;
    params.delay_wet = 0.0f;
    params.reverb_wet = 0.0f;
    params.reverb_decay = 0.75f;
    return params;
}

static int clip_valid(const DakGameAudioClip *clip) {
    uint64_t loop_end;
    if (clip == NULL || clip->samples == NULL || clip->frame_count == 0U ||
        clip->sample_rate_hz < 8000U ||
        clip->sample_rate_hz > DAK_GAME_AUDIO_MAX_SAMPLE_RATE ||
        (clip->channels != 1U && clip->channels != 2U) ||
        clip->loop > 1U) {
        return 0;
    }
    if (clip->frame_count > UINT64_MAX / (uint64_t)clip->channels) return 0;
    loop_end = clip->loop_end_frame == 0U ? clip->frame_count : clip->loop_end_frame;
    if (loop_end > clip->frame_count || clip->loop_start_frame >= loop_end) return 0;
    if (clip->loop == 0U &&
        (clip->loop_start_frame != 0U || loop_end != clip->frame_count)) return 0;
    return 1;
}

static int bus_params_valid(const DakGameAudioEngine *engine,
                            const DakGameAudioBusParams *params) {
    float max_delay_ms = 0.0f;
    if (params == NULL) return 0;
    if (engine->effect_memory_frames > 0U) {
        max_delay_ms = ((float)engine->effect_memory_frames * 1000.0f) /
                       (float)engine->sample_rate_hz;
    }
    if (!finite_between(params->gain, 0.0f, 4.0f) ||
        !finite_between(params->lowpass_hz, 0.0f, (float)engine->profile_bandwidth_hz) ||
        !finite_between(params->highpass_hz, 0.0f, (float)engine->profile_bandwidth_hz) ||
        !finite_between(params->saturation, 0.0f, 1.0f) ||
        !finite_between(params->compressor_threshold, 0.01f, 1.0f) ||
        !finite_between(params->compressor_ratio, 1.0f, 20.0f) ||
        !finite_between(params->delay_ms, 0.0f, DAK_GAME_AUDIO_MAX_EFFECT_MS) ||
        !finite_between(params->delay_feedback, 0.0f, 0.95f) ||
        !finite_between(params->delay_wet, 0.0f, 1.0f) ||
        !finite_between(params->reverb_wet, 0.0f, 1.0f) ||
        params->delay_wet + params->reverb_wet > 1.0f ||
        !finite_between(params->reverb_decay, 0.1f, 0.98f) ||
        (params->lowpass_hz > 0.0f && params->lowpass_hz >= (float)engine->sample_rate_hz * 0.5f) ||
        (params->highpass_hz > 0.0f && params->highpass_hz >= (float)engine->sample_rate_hz * 0.5f)) {
        return 0;
    }
    if ((params->delay_wet > 0.0f || params->reverb_wet > 0.0f) &&
        engine->effect_memory == NULL) return 0;
    if (params->delay_ms > 0.0f &&
        (params->delay_ms > max_delay_ms ||
         (uint32_t)((float)engine->sample_rate_hz * params->delay_ms / 1000.0f) == 0U)) return 0;
    if (params->reverb_wet > 0.0f && engine->effect_memory_frames <
        (engine->sample_rate_hz * 50U) / 1000U) return 0;
    return 1;
}

static DakGameAudioStatus queue_command(DakGameAudioEngine *engine,
                                        const DakGameAudioCommand *command) {
    unsigned int write_index;
    unsigned int read_index;
    if (engine == NULL || command == NULL || engine->initialized != 1U) {
        return DAK_GAME_AUDIO_NOT_INITIALIZED;
    }
    write_index = atomic_load_explicit(&engine->command_write, memory_order_relaxed);
    read_index = atomic_load_explicit(&engine->command_read, memory_order_acquire);
    if ((unsigned int)(write_index - read_index) >= DAK_GAME_AUDIO_COMMAND_CAPACITY) {
        return DAK_GAME_AUDIO_QUEUE_FULL;
    }
    engine->commands[write_index & (DAK_GAME_AUDIO_COMMAND_CAPACITY - 1U)] = *command;
    atomic_store_explicit(&engine->command_write, write_index + 1U, memory_order_release);
    return DAK_GAME_AUDIO_OK;
}

static void voice_stop(DakGameAudioVoice *voice) {
    memset(voice, 0, sizeof(*voice));
}

static void voice_start(DakGameAudioEngine *engine,
                        const DakGameAudioCommand *command) {
    DakGameAudioVoice *slot = NULL;
    uint32_t index;
    uint32_t lowest_priority = UINT32_MAX;
    uint32_t lowest_index = 0U;
    for (index = 0U; index < engine->max_voices; ++index) {
        if (engine->voices[index].active == 0U) {
            slot = &engine->voices[index];
            break;
        }
        if (engine->voices[index].priority < lowest_priority) {
            lowest_priority = engine->voices[index].priority;
            lowest_index = index;
        }
    }
    if (slot == NULL) {
        if (command->play.priority < lowest_priority) return;
        slot = &engine->voices[lowest_index];
    }

    memset(slot, 0, sizeof(*slot));
    slot->clip = command->clip;
    slot->voice_id = command->voice_id;
    slot->cursor = (double)command->clip->loop_start_frame;
    slot->step = ((double)command->clip->sample_rate_hz /
                  (double)engine->sample_rate_hz) * (double)command->play.pitch;
    slot->gain = command->play.gain;
    slot->bus = command->play.bus;
    slot->priority = command->play.priority;
    if (command->clip->channels == 1U) {
        const float angle = (command->play.pan + 1.0f) * (DAK_GAME_AUDIO_PI * 0.25f);
        slot->left_gain = cosf(angle) * 1.41421356237f;
        slot->right_gain = sinf(angle) * 1.41421356237f;
    } else {
        slot->left_gain = command->play.pan > 0.0f ? 1.0f - command->play.pan : 1.0f;
        slot->right_gain = command->play.pan < 0.0f ? 1.0f + command->play.pan : 1.0f;
    }
    slot->active = 1U;
}

static void process_commands(DakGameAudioEngine *engine) {
    unsigned int read_index = atomic_load_explicit(&engine->command_read, memory_order_relaxed);
    const unsigned int write_index = atomic_load_explicit(&engine->command_write, memory_order_acquire);
    while (read_index != write_index) {
        const DakGameAudioCommand command =
            engine->commands[read_index & (DAK_GAME_AUDIO_COMMAND_CAPACITY - 1U)];
        uint32_t index;
        switch (command.kind) {
            case DAK_GAME_AUDIO_COMMAND_PLAY:
                voice_start(engine, &command);
                break;
            case DAK_GAME_AUDIO_COMMAND_STOP:
                for (index = 0U; index < engine->max_voices; ++index) {
                    if (engine->voices[index].active != 0U &&
                        engine->voices[index].voice_id == command.voice_id) {
                        voice_stop(&engine->voices[index]);
                        break;
                    }
                }
                break;
            case DAK_GAME_AUDIO_COMMAND_STOP_ALL:
                for (index = 0U; index < engine->max_voices; ++index) {
                    voice_stop(&engine->voices[index]);
                }
                break;
            case DAK_GAME_AUDIO_COMMAND_SET_BUS:
                engine->buses[command.bus].params = command.bus_params;
                break;
            case DAK_GAME_AUDIO_COMMAND_SET_MASTER:
                engine->master_gain_target = command.master_gain;
                break;
            default:
                break;
        }
        ++read_index;
    }
    atomic_store_explicit(&engine->command_read, read_index, memory_order_release);
}

DakGameAudioStatus dak_game_audio_init(DakGameAudioEngine *engine,
                                       const DakGameAudioConfig *config) {
    DakGameAudioProfile profile;
    size_t required_floats;
    uint32_t index;
    if (engine == NULL || config == NULL) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    if (config->struct_size != (uint32_t)sizeof(*config)) return DAK_GAME_AUDIO_ABI_MISMATCH;
    if (config->abi_major != DAK_GAME_AUDIO_ABI_MAJOR ||
        config->abi_minor > DAK_GAME_AUDIO_ABI_MINOR) return DAK_GAME_AUDIO_ABI_MISMATCH;
    if (dak_game_audio_profile_get(config->profile_id, &profile) != DAK_GAME_AUDIO_OK) {
        return DAK_GAME_AUDIO_UNSUPPORTED_PROFILE;
    }
    if (config->sample_rate_hz != profile.sample_rate_hz ||
        config->output_channels != profile.channels) return DAK_GAME_AUDIO_FORMAT_MISMATCH;
    if (config->max_block_frames == 0U ||
        config->max_block_frames > DAK_GAME_AUDIO_MAX_BLOCK_FRAMES ||
        config->max_voices == 0U || config->max_voices > DAK_GAME_AUDIO_MAX_VOICES ||
        !finite_between(config->master_gain, 0.0f, 4.0f)) {
        return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    }
    if (config->effect_memory_frames > config->sample_rate_hz ||
        ((config->effect_memory_frames == 0U) != (config->effect_memory == NULL))) {
        return DAK_GAME_AUDIO_EFFECT_MEMORY_REQUIRED;
    }
    required_floats = dak_game_audio_effect_memory_required(
        config->output_channels, config->effect_memory_frames);
    if (config->effect_memory != NULL &&
        (required_floats == 0U || required_floats > SIZE_MAX / sizeof(float) ||
         config->effect_memory_floats < required_floats)) {
        return DAK_GAME_AUDIO_EFFECT_MEMORY_REQUIRED;
    }
    if (config->effect_memory_frames > 0U && config->effect_memory_frames <
        (config->sample_rate_hz * 50U) / 1000U) {
        return DAK_GAME_AUDIO_EFFECT_MEMORY_REQUIRED;
    }

    memset(engine, 0, sizeof(*engine));
    engine->struct_size = (uint32_t)sizeof(*engine);
    engine->abi_major = DAK_GAME_AUDIO_ABI_MAJOR;
    engine->abi_minor = DAK_GAME_AUDIO_ABI_MINOR;
    engine->sample_rate_hz = config->sample_rate_hz;
    engine->output_channels = config->output_channels;
    engine->max_block_frames = config->max_block_frames;
    engine->max_voices = config->max_voices;
    engine->profile_id = config->profile_id;
    engine->profile_bit_depth = profile.bit_depth;
    engine->profile_bandwidth_hz = profile.bandwidth_hz;
    engine->effect_memory_frames = config->effect_memory_frames;
    engine->master_gain = config->master_gain;
    engine->master_gain_target = config->master_gain;
    engine->dither_state = UINT32_C(0x6D2B79F5);
    engine->effect_memory = config->effect_memory;
    engine->effect_memory_floats = config->effect_memory_floats;
    engine->next_voice_id = 1U;
    atomic_init(&engine->command_read, 0U);
    atomic_init(&engine->command_write, 0U);
    if (!atomic_is_lock_free(&engine->command_read) ||
        !atomic_is_lock_free(&engine->command_write)) {
        memset(engine, 0, sizeof(*engine));
        return DAK_GAME_AUDIO_ATOMIC_NOT_LOCK_FREE;
    }
    if (engine->effect_memory != NULL) {
        memset(engine->effect_memory, 0, required_floats * sizeof(float));
    }
    for (index = 0U; index < DAK_GAME_AUDIO_BUS_COUNT; ++index) {
        engine->buses[index].params = default_bus_params();
        engine->buses[index].current_gain = 1.0f;
        for (uint32_t channel = 0U; channel < DAK_GAME_AUDIO_MAX_CHANNELS; ++channel) {
            engine->buses[index].compressor_envelope[channel] = 0.0f;
        }
    }
    engine->initialized = 1U;
    return DAK_GAME_AUDIO_OK;
}

DakGameAudioStatus dak_game_audio_shutdown(DakGameAudioEngine *engine) {
    if (engine == NULL || engine->initialized != 1U) return DAK_GAME_AUDIO_NOT_INITIALIZED;
    engine->initialized = 0U;
    return DAK_GAME_AUDIO_OK;
}

DakGameAudioStatus dak_game_audio_play(DakGameAudioEngine *engine,
                                       const DakGameAudioClip *clip,
                                       const DakGameAudioPlayParams *params,
                                       uint64_t *voice_id_out) {
    DakGameAudioCommand command;
    if (engine == NULL || clip == NULL || params == NULL || voice_id_out == NULL ||
        engine->initialized != 1U) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    if (!clip_valid(clip) || params->bus >= DAK_GAME_AUDIO_BUS_COUNT ||
        params->priority > 255U || !finite_between(params->gain, 0.0f, 4.0f) ||
        !finite_between(params->pan, -1.0f, 1.0f) ||
        !finite_between(params->pitch, 0.25f, 4.0f)) {
        return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    }
    if (engine->next_voice_id == 0U || engine->next_voice_id == UINT64_MAX) {
        return DAK_GAME_AUDIO_SEQUENCE_EXHAUSTED;
    }
    memset(&command, 0, sizeof(command));
    command.kind = DAK_GAME_AUDIO_COMMAND_PLAY;
    command.voice_id = engine->next_voice_id;
    command.clip = clip;
    command.play = *params;
    {
        const DakGameAudioStatus status = queue_command(engine, &command);
        if (status != DAK_GAME_AUDIO_OK) return status;
    }
    *voice_id_out = engine->next_voice_id;
    ++engine->next_voice_id;
    return DAK_GAME_AUDIO_OK;
}

DakGameAudioStatus dak_game_audio_stop(DakGameAudioEngine *engine,
                                       uint64_t voice_id) {
    DakGameAudioCommand command;
    if (engine == NULL || engine->initialized != 1U || voice_id == 0U) {
        return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    }
    memset(&command, 0, sizeof(command));
    command.kind = DAK_GAME_AUDIO_COMMAND_STOP;
    command.voice_id = voice_id;
    return queue_command(engine, &command);
}

DakGameAudioStatus dak_game_audio_stop_all(DakGameAudioEngine *engine) {
    DakGameAudioCommand command;
    if (engine == NULL || engine->initialized != 1U) return DAK_GAME_AUDIO_NOT_INITIALIZED;
    memset(&command, 0, sizeof(command));
    command.kind = DAK_GAME_AUDIO_COMMAND_STOP_ALL;
    return queue_command(engine, &command);
}

DakGameAudioStatus dak_game_audio_set_bus(DakGameAudioEngine *engine,
                                          uint32_t bus,
                                          const DakGameAudioBusParams *params) {
    DakGameAudioCommand command;
    if (engine == NULL || engine->initialized != 1U) return DAK_GAME_AUDIO_NOT_INITIALIZED;
    if (bus >= DAK_GAME_AUDIO_BUS_COUNT || !bus_params_valid(engine, params)) {
        return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    }
    memset(&command, 0, sizeof(command));
    command.kind = DAK_GAME_AUDIO_COMMAND_SET_BUS;
    command.bus = bus;
    command.bus_params = *params;
    return queue_command(engine, &command);
}

DakGameAudioStatus dak_game_audio_set_master_gain(DakGameAudioEngine *engine,
                                                   float gain) {
    DakGameAudioCommand command;
    if (engine == NULL || engine->initialized != 1U) return DAK_GAME_AUDIO_NOT_INITIALIZED;
    if (!finite_between(gain, 0.0f, 4.0f)) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    memset(&command, 0, sizeof(command));
    command.kind = DAK_GAME_AUDIO_COMMAND_SET_MASTER;
    command.master_gain = gain;
    return queue_command(engine, &command);
}

static float soft_clip(float value) {
    const float magnitude = fabsf(value);
    if (magnitude <= 0.90f) return value;
    {
        const float excess = magnitude - 0.90f;
        const float limited = 0.90f + (0.10f * excess) / (0.10f + excess);
        return value < 0.0f ? -limited : limited;
    }
}

static uint32_t xorshift32(uint32_t *state) {
    uint32_t value = *state;
    value ^= value << 13U;
    value ^= value >> 17U;
    value ^= value << 5U;
    *state = value == 0U ? UINT32_C(0xA341316C) : value;
    return *state;
}

static float quantize_profile(DakGameAudioEngine *engine, float sample) {
    uint32_t levels;
    float scale;
    float dither;
    int32_t quantized;
    if (engine->profile_bit_depth >= 32U) return sample;
    levels = (UINT32_C(1) << (engine->profile_bit_depth - 1U)) - 1U;
    scale = (float)levels;
    dither = 0.0f;
    if (engine->profile_bit_depth <= 16U) {
        const float first = (float)(xorshift32(&engine->dither_state) & UINT32_C(0xFFFF)) / 65535.0f;
        const float second = (float)(xorshift32(&engine->dither_state) & UINT32_C(0xFFFF)) / 65535.0f;
        dither = first - second;
    }
    sample = soft_clip(sample);
    quantized = (int32_t)lrintf(sample * scale + dither);
    if (quantized > (int32_t)levels) quantized = (int32_t)levels;
    if (quantized < -(int32_t)levels) quantized = -(int32_t)levels;
    return (float)quantized / scale;
}

static uint32_t reverb_line_frames(uint32_t sample_rate_hz, uint32_t line) {
    static const uint32_t milliseconds[DAK_GAME_AUDIO_REVERB_LINES] = {
        29U, 37U, 41U, 43U
    };
    return (sample_rate_hz * milliseconds[line]) / 1000U;
}

static size_t effect_line_offset(const DakGameAudioEngine *engine,
                                 uint32_t bus, uint32_t line,
                                 uint32_t channel) {
    const size_t output_channels = engine->output_channels < 2U ? 2U : engine->output_channels;
    return (((size_t)bus * (size_t)DAK_GAME_AUDIO_EFFECT_LINES + (size_t)line) *
            output_channels + (size_t)channel) * (size_t)engine->effect_memory_frames;
}

static float process_bus_channel(DakGameAudioEngine *engine,
                                 uint32_t bus,
                                 uint32_t channel,
                                 float input,
                                 float lowpass_alpha,
                                 float highpass_alpha) {
    DakGameAudioBusState *state = &engine->buses[bus];
    const DakGameAudioBusParams *params = &state->params;
    float sample = input;
    float envelope;
    float compressor_gain = 1.0f;

    state->current_gain += (params->gain - state->current_gain) * 0.0025f;
    sample *= state->current_gain;
    if (params->lowpass_hz > 0.0f) {
        state->lowpass_state[channel] +=
            lowpass_alpha * (sample - state->lowpass_state[channel]);
        sample = state->lowpass_state[channel];
    }
    if (params->highpass_hz > 0.0f) {
        const float high = highpass_alpha *
            (state->highpass_state[channel] + sample - state->highpass_input[channel]);
        state->highpass_input[channel] = sample;
        state->highpass_state[channel] = high;
        sample = high;
    }
    if (params->saturation > 0.0f) {
        const float drive = 1.0f + params->saturation * 5.0f;
        const float driven = sample * drive;
        sample = driven / (1.0f + fabsf(driven) * params->saturation * 0.75f);
    }

    envelope = state->compressor_envelope[channel];
    {
        const float magnitude = fabsf(sample);
        const float smoothing = magnitude > envelope ? 0.025f : 0.0015f;
        envelope += (magnitude - envelope) * smoothing;
        state->compressor_envelope[channel] = envelope;
    }
    if (params->compressor_ratio > 1.0f && envelope > params->compressor_threshold) {
        const float compressed = params->compressor_threshold +
            (envelope - params->compressor_threshold) / params->compressor_ratio;
        compressor_gain = compressed / envelope;
    }
    sample *= compressor_gain;

    if (engine->effect_memory != NULL &&
        (params->delay_wet > 0.0f || params->reverb_wet > 0.0f)) {
        float delay_signal = 0.0f;
        float reverb_signal = 0.0f;
        if (params->delay_wet > 0.0f && params->delay_ms > 0.0f) {
            const uint32_t delay_frames = (uint32_t)(
                (float)engine->sample_rate_hz * params->delay_ms / 1000.0f);
            const uint32_t position = state->line_position[DAK_GAME_AUDIO_DELAY_LINE];
            const uint32_t read_position =
                (position + engine->effect_memory_frames - delay_frames) % engine->effect_memory_frames;
            float *line = engine->effect_memory + effect_line_offset(
                engine, bus, DAK_GAME_AUDIO_DELAY_LINE, channel);
            delay_signal = line[read_position];
            line[position] = sample + delay_signal * params->delay_feedback;
        }
        if (params->reverb_wet > 0.0f) {
            for (uint32_t line_index = 0U; line_index < DAK_GAME_AUDIO_REVERB_LINES; ++line_index) {
                const uint32_t delay_frames = reverb_line_frames(engine->sample_rate_hz, line_index);
                const uint32_t position = state->line_position[line_index];
                const uint32_t read_position =
                    (position + engine->effect_memory_frames - delay_frames) % engine->effect_memory_frames;
                float *line = engine->effect_memory + effect_line_offset(
                    engine, bus, line_index, channel);
                const float delayed = line[read_position];
                line[position] = sample + delayed * params->reverb_decay;
                reverb_signal += delayed * 0.25f;
            }
        }
        sample = sample * (1.0f - params->delay_wet - params->reverb_wet) +
                 delay_signal * params->delay_wet + reverb_signal * params->reverb_wet;
    }
    return sample;
}

DakGameAudioStatus dak_game_audio_render_f32(DakGameAudioEngine *engine,
                                              float *output_interleaved,
                                              uint32_t frames) {
    if (engine == NULL || engine->initialized != 1U) return DAK_GAME_AUDIO_NOT_INITIALIZED;
    if (output_interleaved == NULL || frames == 0U) return DAK_GAME_AUDIO_INVALID_ARGUMENT;
    if (frames > engine->max_block_frames) return DAK_GAME_AUDIO_BUFFER_TOO_SMALL;

    process_commands(engine);
    for (uint32_t frame = 0U; frame < frames; ++frame) {
        float bus_samples[DAK_GAME_AUDIO_BUS_COUNT][2] = {{0.0f}};
        float master_left = 0.0f;
        float master_right = 0.0f;
        float mapped[DAK_GAME_AUDIO_MAX_CHANNELS] = {0.0f};

        for (uint32_t voice_index = 0U; voice_index < engine->max_voices; ++voice_index) {
            DakGameAudioVoice *voice = &engine->voices[voice_index];
            const DakGameAudioClip *clip;
            uint64_t loop_end;
            uint64_t source_frame;
            uint64_t next_frame;
            float fraction;
            float left;
            float right;
            if (voice->active == 0U) continue;
            clip = voice->clip;
            if (clip == NULL) {
                voice_stop(voice);
                continue;
            }
            loop_end = clip->loop_end_frame == 0U ? clip->frame_count : clip->loop_end_frame;
            if (voice->cursor >= (double)loop_end) {
                if (clip->loop != 0U) {
                    const double loop_length = (double)(loop_end - clip->loop_start_frame);
                    const double overrun = voice->cursor - (double)clip->loop_start_frame;
                    voice->cursor = (double)clip->loop_start_frame +
                        (double)((uint64_t)overrun % (uint64_t)loop_length);
                } else {
                    voice_stop(voice);
                    continue;
                }
            }
            source_frame = (uint64_t)voice->cursor;
            next_frame = source_frame + 1U;
            if (next_frame >= loop_end) {
                next_frame = clip->loop != 0U ? clip->loop_start_frame : source_frame;
            }
            fraction = (float)(voice->cursor - (double)source_frame);
            if (clip->channels == 1U) {
                const float first = clip->samples[source_frame];
                const float second = clip->samples[next_frame];
                const float mono = isfinite(first) && isfinite(second) ?
                    first + (second - first) * fraction : 0.0f;
                left = mono * voice->gain * voice->left_gain;
                right = mono * voice->gain * voice->right_gain;
            } else {
                const uint64_t first_index = source_frame * 2U;
                const uint64_t next_index = next_frame * 2U;
                const float l0 = clip->samples[first_index];
                const float l1 = clip->samples[next_index];
                const float r0 = clip->samples[first_index + 1U];
                const float r1 = clip->samples[next_index + 1U];
                const float source_left = isfinite(l0) && isfinite(l1) ?
                    l0 + (l1 - l0) * fraction : 0.0f;
                const float source_right = isfinite(r0) && isfinite(r1) ?
                    r0 + (r1 - r0) * fraction : 0.0f;
                left = source_left * voice->gain * voice->left_gain;
                right = source_right * voice->gain * voice->right_gain;
            }
            bus_samples[voice->bus][0] += left;
            bus_samples[voice->bus][1] += right;
            voice->cursor += voice->step;
        }

        for (uint32_t bus = 0U; bus < DAK_GAME_AUDIO_BUS_COUNT; ++bus) {
            DakGameAudioBusState *state = &engine->buses[bus];
            const DakGameAudioBusParams *params = &state->params;
            const float lowpass_alpha = params->lowpass_hz > 0.0f ?
                ((2.0f * DAK_GAME_AUDIO_PI * params->lowpass_hz) /
                 (2.0f * DAK_GAME_AUDIO_PI * params->lowpass_hz +
                  (float)engine->sample_rate_hz)) : 1.0f;
            const float highpass_alpha = params->highpass_hz > 0.0f ?
                ((float)engine->sample_rate_hz /
                 ((float)engine->sample_rate_hz + 2.0f * DAK_GAME_AUDIO_PI * params->highpass_hz)) : 1.0f;
            master_left += process_bus_channel(engine, bus, 0U, bus_samples[bus][0],
                                               lowpass_alpha, highpass_alpha);
            master_right += process_bus_channel(engine, bus, 1U, bus_samples[bus][1],
                                                lowpass_alpha, highpass_alpha);
            if (engine->effect_memory_frames > 0U) {
                for (uint32_t line = 0U; line < DAK_GAME_AUDIO_EFFECT_LINES; ++line) {
                    state->line_position[line] =
                        (state->line_position[line] + 1U) % engine->effect_memory_frames;
                }
            }
        }

        if (engine->output_channels == 1U) {
            mapped[0] = (master_left + master_right) * 0.5f;
        } else if (engine->output_channels == 2U) {
            mapped[0] = master_left;
            mapped[1] = master_right;
        } else {
            const float centre = (master_left + master_right) * 0.35355339059f;
            const float lfe_input = (master_left + master_right) * 0.125f;
            engine->lfe_filter_state += 0.08f *
                (lfe_input - engine->lfe_filter_state);
            mapped[0] = master_left;
            mapped[1] = master_right;
            mapped[2] = centre;
            mapped[3] = engine->lfe_filter_state;
            mapped[4] = master_left * 0.35f;
            mapped[5] = master_right * 0.35f;
            if (engine->output_channels == 8U) {
                mapped[6] = master_left * 0.20f;
                mapped[7] = master_right * 0.20f;
            }
        }

        engine->master_gain += (engine->master_gain_target - engine->master_gain) * 0.0025f;
        for (uint32_t channel = 0U; channel < engine->output_channels; ++channel) {
            const float cutoff = (float)engine->profile_bandwidth_hz;
            const float alpha = cutoff / (cutoff + (float)engine->sample_rate_hz);
            float sample = mapped[channel] * engine->master_gain;
            engine->master_filter_state[channel] += alpha *
                (sample - engine->master_filter_state[channel]);
            sample = engine->master_filter_state[channel];
            if (!isfinite(sample)) sample = 0.0f;
            output_interleaved[(size_t)frame * (size_t)engine->output_channels + (size_t)channel] =
                quantize_profile(engine, sample);
        }
    }
    return DAK_GAME_AUDIO_OK;
}

