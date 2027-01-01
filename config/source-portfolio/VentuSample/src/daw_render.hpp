#pragma once

#include "daw_engine.hpp"
#include "generator.hpp"
#include "mastering.hpp"

#include <filesystem>
#include <string>

namespace ventu::daw {

struct OfflineRenderOptions final {
    std::size_t blockFrames{1024u};
    MasteringOptions mastering{};
};

struct OfflineRenderResult final {
    bool valid{false};
    AudioBuffer audio;
    MasteringReport mastering;
    std::string error;
};

// Renders the shared track/mixer graph without opening an audio device.
// Mastering is applied after the bounce, using Ventu's existing linked true-peak processor.
[[nodiscard]] OfflineRenderResult renderOffline(
    const Project& project, const OfflineRenderOptions& options = {});

// Bounce and write a PCM16 WAV using the existing generator/export contract.
[[nodiscard]] bool renderOfflineToWave(
    const Project& project, const std::filesystem::path& path,
    const OfflineRenderOptions& options, std::string& error,
    const WavExportOptions& wavOptions = {},
    WavExportMetadata* wavMetadata = nullptr,
    MasteringReport* masteringReport = nullptr);

} // namespace ventu::daw
