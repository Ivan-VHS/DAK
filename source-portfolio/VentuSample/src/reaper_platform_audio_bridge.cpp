#include "reaper_platform_audio_bridge.hpp"

#include <limits>

VentuReaperAudioBridge::~VentuReaperAudioBridge() {
    (void)close();
}

ReaperPlatformStatus VentuReaperAudioBridge::open(
    ReaperPlatformContext *platform,
    std::uint32_t sample_rate,
    std::uint32_t channels) noexcept {
    if (platform == nullptr || sample_rate < 8000u || sample_rate > 384000u ||
        channels == 0u || channels > 32u) {
        return REAPER_PLATFORM_INVALID_ARGUMENT;
    }
    if (stream_handle_ != 0u) return REAPER_PLATFORM_INVALID_ARGUMENT;

    ReaperPlatformRequest request{};
    ReaperPlatformResponse response{};
    request.operation = static_cast<std::uint32_t>(REAPER_PLATFORM_OP_AUDIO_STREAM_OPEN);
    request.arg0 = sample_rate;
    request.arg1 = channels;
    const ReaperPlatformStatus status = reaper_platform_call(platform, &request, &response);
    if (status != REAPER_PLATFORM_OK) return status;
    if (response.handle == 0u) return REAPER_PLATFORM_HOST_FAILURE;

    platform_ = platform;
    stream_handle_ = response.handle;
    sample_rate_ = sample_rate;
    channels_ = channels;
    return REAPER_PLATFORM_OK;
}

ReaperPlatformStatus VentuReaperAudioBridge::submit(
    const float *interleaved_samples,
    std::uint32_t frames) noexcept {
    if (platform_ == nullptr || stream_handle_ == 0u ||
        interleaved_samples == nullptr || frames == 0u) {
        return REAPER_PLATFORM_INVALID_ARGUMENT;
    }
    const std::uint64_t sample_count = static_cast<std::uint64_t>(frames) * channels_;
    if (sample_count > std::numeric_limits<std::uint32_t>::max() / sizeof(float)) {
        return REAPER_PLATFORM_LIMIT_EXCEEDED;
    }
    const std::uint64_t byte_count = sample_count * sizeof(float);
    if (byte_count > platform_->max_payload_bytes || byte_count > REAPER_PLATFORM_MAX_PAYLOAD) {
        return REAPER_PLATFORM_LIMIT_EXCEEDED;
    }

    ReaperPlatformRequest request{};
    ReaperPlatformResponse response{};
    request.operation = static_cast<std::uint32_t>(REAPER_PLATFORM_OP_AUDIO_SUBMIT);
    request.handle = stream_handle_;
    request.arg0 = frames;
    request.arg1 = channels_;
    request.input = interleaved_samples;
    request.input_size = static_cast<std::uint32_t>(byte_count);
    return reaper_platform_call(platform_, &request, &response);
}

ReaperPlatformStatus VentuReaperAudioBridge::close() noexcept {
    if (platform_ == nullptr || stream_handle_ == 0u) return REAPER_PLATFORM_OK;
    const ReaperPlatformStatus status = reaper_platform_close(platform_, stream_handle_);
    if (status == REAPER_PLATFORM_OK) {
        platform_ = nullptr;
        stream_handle_ = 0u;
        sample_rate_ = 0u;
        channels_ = 0u;
    }
    return status;
}

bool VentuReaperAudioBridge::is_open() const noexcept {
    return platform_ != nullptr && stream_handle_ != 0u;
}
