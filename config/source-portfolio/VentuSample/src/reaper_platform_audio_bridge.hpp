#ifndef VENTUSAMPLE_REAPER_PLATFORM_AUDIO_BRIDGE_HPP
#define VENTUSAMPLE_REAPER_PLATFORM_AUDIO_BRIDGE_HPP

#include <cstdint>
#include <reaper/platform_runtime.h>

class VentuReaperAudioBridge final {
public:
    VentuReaperAudioBridge() noexcept = default;
    VentuReaperAudioBridge(const VentuReaperAudioBridge &) = delete;
    VentuReaperAudioBridge &operator=(const VentuReaperAudioBridge &) = delete;
    ~VentuReaperAudioBridge();

    ReaperPlatformStatus open(ReaperPlatformContext *platform,
                              std::uint32_t sample_rate,
                              std::uint32_t channels) noexcept;
    ReaperPlatformStatus submit(const float *interleaved_samples,
                                std::uint32_t frames) noexcept;
    ReaperPlatformStatus close() noexcept;
    bool is_open() const noexcept;

private:
    ReaperPlatformContext *platform_ = nullptr;
    std::uint64_t stream_handle_ = 0;
    std::uint32_t sample_rate_ = 0;
    std::uint32_t channels_ = 0;
};

#endif
