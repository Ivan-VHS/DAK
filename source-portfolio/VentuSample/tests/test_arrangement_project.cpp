#include "arrangement_project.hpp"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

double difference(const ventu::AudioBuffer& left, const ventu::AudioBuffer& right) {
    if (left.samples.size() != right.samples.size()) return 1.0;
    double total = 0.0;
    for (std::size_t index = 0u; index < left.samples.size(); ++index)
        total += std::abs(static_cast<double>(left.samples[index])
            - static_cast<double>(right.samples[index]));
    return total;
}

void testProjectPackageRoundTrip() {
    const auto root = std::filesystem::temp_directory_path()
        / ("ventusample-project-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(root);
    const auto cleanup = [&root] {
        std::error_code ignored;
        std::filesystem::remove_all(root, ignored);
    };

    ventu::Parameters parameters;
    parameters.bpm = 166;
    parameters.bars = 2;
    parameters.variations = 1;
    parameters.seed = 7331;
    parameters.sampleRate = 22050;
    parameters.lowPassHz = 10000;
    parameters.microHumanize = false;

    ventu::arrangement::Project project;
    std::string error;
    require(ventu::arrangement::createBeatProject(parameters, "Local session", project, error),
            "local generator should create a three-lane project");
    require(project.tracks.size() == 3u, "project should contain drums, bass and melody lanes");

    ventu::AudioBuffer master;
    require(ventu::arrangement::renderMaster(project, master, error),
            "project should render a local master mix");
    require(master.frames() > 0u && master.channels == 2,
            "master should be a non-empty stereo buffer");
    bool hasDrums = false;
    bool hasBass = false;
    bool hasMelody = false;
    for (const auto& note : master.midiNotes) {
        hasDrums = hasDrums || note.part == ventu::MidiPart::Drums;
        hasBass = hasBass || note.part == ventu::MidiPart::Bass;
        hasMelody = hasMelody || note.part == ventu::MidiPart::Melody;
    }
    require(hasDrums && hasBass && hasMelody,
            "arrangement MIDI should contain events for all generated musical lanes");

    const auto destination = root / "Local session.vsp";
    ventu::arrangement::PackageReceipt receipt;
    require(ventu::arrangement::exportProjectPackage(project, destination, receipt, error),
            "project package should export without a cloud dependency");
    require(receipt.stems.size() == 3u, "package should contain three independent WAV stems");
    require(std::filesystem::exists(destination / "project.vsp"),
            "package should contain its versioned manifest");
    require(std::filesystem::exists(destination / "renders" / "master.wav"),
            "package should contain the master WAV");
    require(std::filesystem::exists(destination / "renders" / "arrangement.mid"),
            "package should contain the multitrack arrangement MIDI");
    for (const auto& stem : receipt.stems)
        require(std::filesystem::exists(stem), "every lane should have a WAV stem");

    ventu::arrangement::Project reopened;
    require(ventu::arrangement::loadProjectPackage(destination, reopened, error),
            "a saved project should reopen");
    require(reopened.name == project.name && reopened.tracks.size() == project.tracks.size(),
            "project identity and track layout should survive a round trip");
    require(reopened.parameters.bpm == parameters.bpm
            && reopened.parameters.sampleRate == parameters.sampleRate
            && reopened.parameters.seed == parameters.seed,
            "project generator recipe should survive a round trip");
    require(reopened.tracks[0].clips[0].audio.midiNotes.size()
            == project.tracks[0].clips[0].audio.midiNotes.size(),
            "drum MIDI note events should survive project reopening");
    require(reopened.tracks[2].clips[0].audio.midiNotes.size()
            == project.tracks[2].clips[0].audio.midiNotes.size(),
            "melody MIDI note events should survive project reopening");

    ventu::arrangement::PackageReceipt rejectedReceipt;
    require(!ventu::arrangement::exportProjectPackage(project, destination, rejectedReceipt, error),
            "package export must not overwrite an existing destination");
    cleanup();
}

void testTrackMixerAndAudioLane() {
    ventu::Parameters parameters;
    parameters.bpm = 100;
    parameters.bars = 1;
    parameters.variations = 1;
    parameters.sampleRate = 22050;
    parameters.lowPassHz = 10000;
    parameters.microHumanize = false;

    ventu::arrangement::Project project;
    std::string error;
    require(ventu::arrangement::createBeatProject(parameters, "Mixer test", project, error),
            "mixer fixture should render");
    ventu::AudioBuffer full;
    require(ventu::arrangement::renderMaster(project, full, error),
            "full mix should render");

    project.tracks[0].muted = true;
    ventu::AudioBuffer withoutDrums;
    require(ventu::arrangement::renderMaster(project, withoutDrums, error),
            "muted mix should render");
    require(difference(full, withoutDrums) > 0.01,
            "muting a lane should change the master mix");

    project.tracks[0].muted = false;
    project.tracks[1].solo = true;
    ventu::AudioBuffer bassSolo;
    require(ventu::arrangement::renderMaster(project, bassSolo, error),
            "solo mix should render");
    project.tracks[0].solo = false;
    project.tracks[1].solo = false;
    project.tracks[0].muted = true;
    project.tracks[2].muted = true;
    ventu::AudioBuffer bassOnly;
    require(ventu::arrangement::renderMaster(project, bassOnly, error),
            "single-lane mix should render");
    require(difference(bassSolo, bassOnly) < 0.0001,
            "solo should render only the selected lane");

    ventu::AudioBuffer imported;
    imported.sampleRate = parameters.sampleRate;
    imported.channels = 1;
    imported.samples.assign(2205u, 0.125F);
    require(ventu::arrangement::addAudioTrack(project, "field_recording", "Imported mono",
                                               imported, error),
            "a mono PCM buffer should be addable as an audio lane");
    require(project.tracks.size() == 4u, "audio import should create an additional track");
    require(!ventu::arrangement::addAudioTrack(project, "../escape", "Unsafe", imported, error),
            "track IDs must reject path traversal");
}
}

int main() {
    testProjectPackageRoundTrip();
    testTrackMixerAndAudioLane();
    std::cout << "Offline arrangement project tests passed.\n";
    return 0;
}
