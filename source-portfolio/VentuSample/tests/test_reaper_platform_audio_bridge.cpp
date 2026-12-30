#include "reaper_platform_audio_bridge.hpp"

#include <cassert>
#include <cstdint>

struct MockAudioHost {
    std::uint64_t last_handle = 0;
    std::uint32_t submitted_bytes = 0;
    std::uint32_t closes = 0;
};

static ReaperPlatformStatus dispatch_audio(
    void *userdata, const ReaperPlatformRequest *request, ReaperPlatformResponse *response) {
    auto *host = static_cast<MockAudioHost *>(userdata);
    if (request->operation == REAPER_PLATFORM_OP_AUDIO_STREAM_OPEN) {
        response->value = 0xA11u;
        return REAPER_PLATFORM_OK;
    }
    if (request->operation == REAPER_PLATFORM_OP_AUDIO_SUBMIT) {
        host->last_handle = request->handle;
        host->submitted_bytes = request->input_size;
        return REAPER_PLATFORM_OK;
    }
    if (request->operation == REAPER_PLATFORM_OP_HANDLE_CLOSE) {
        ++host->closes;
        return REAPER_PLATFORM_OK;
    }
    return REAPER_PLATFORM_UNSUPPORTED_OPERATION;
}

int main() {
    ReaperPlatformContext platform{};
    MockAudioHost host;
    assert(reaper_platform_init(&platform, REAPER_PLATFORM_CAP_AUDIO, 1024u, 4u,
                                dispatch_audio, &host) == REAPER_PLATFORM_OK);
    VentuReaperAudioBridge bridge;
    assert(bridge.open(&platform, 48000u, 2u) == REAPER_PLATFORM_OK);
    assert(bridge.is_open());
    const float samples[16] = {};
    assert(bridge.submit(samples, 8u) == REAPER_PLATFORM_OK);
    assert(host.last_handle == 0xA11u);
    assert(host.submitted_bytes == sizeof samples);
    assert(bridge.close() == REAPER_PLATFORM_OK);
    assert(!bridge.is_open());
    assert(host.closes == 1u);
    return 0;
}
