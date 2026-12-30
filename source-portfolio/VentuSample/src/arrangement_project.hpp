#pragma once

#include "generator.hpp"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace ventu::arrangement {
inline constexpr std::size_t MaxTracks = 32u;
inline constexpr std::size_t MaxClipsPerTrack = 64u;
inline constexpr std::size_t MaxProjectFrames = 20000000u;
inline constexpr std::size_t MaxProjectAudioBytes = 512u * 1024u * 1024u;

enum class TrackPart : unsigned { Drums = 0u, Bass = 1u, Melody = 2u, Audio = 3u };

struct Clip final {
    std::size_t startFrame{0u};
    AudioBuffer audio;
};

struct Track final {
    std::string id;
    std::string name;
    TrackPart part{TrackPart::Audio};
    double gainDb{0.0};
    double pan{0.0};
    bool muted{false};
    bool solo{false};
    std::vector<Clip> clips;
};

struct Project final {
    std::string name;
    Parameters parameters;
    std::vector<Track> tracks;
};

struct PackageReceipt final {
    std::filesystem::path projectDirectory;
    std::filesystem::path manifest;
    std::filesystem::path masterWave;
    std::filesystem::path midiFile;
    std::vector<std::filesystem::path> stems;
    explicit operator bool() const noexcept {
        return !projectDirectory.empty() && !masterWave.empty();
    }
};

[[nodiscard]] bool createBeatProject(const Parameters& parameters, const std::string& name,
                                     Project& project, std::string& error);
[[nodiscard]] bool addAudioTrack(Project& project, const std::string& id,
                                 const std::string& name, const AudioBuffer& audio,
                                 std::string& error);
[[nodiscard]] bool validate(const Project& project, std::string& error);
[[nodiscard]] bool renderTrack(const Project& project, const Track& track,
                               AudioBuffer& output, std::string& error);
[[nodiscard]] bool renderMaster(const Project& project, AudioBuffer& output,
                                std::string& error);

// A .vsp package stores editable clip media, separate WAV stems, master WAV,
// arrangement MIDI when note events exist, and a versioned project.vsp manifest.
// Existing destination folders are never overwritten.
[[nodiscard]] bool exportProjectPackage(const Project& project,
                                        const std::filesystem::path& destination,
                                        PackageReceipt& receipt, std::string& error);
[[nodiscard]] bool loadProjectPackage(const std::filesystem::path& directory,
                                      Project& project, std::string& error);
} // namespace ventu::arrangement
