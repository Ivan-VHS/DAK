#include "arrangement_project.hpp"
#include "midi_export.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <system_error>
#include <utility>

namespace ventu::arrangement {
namespace {
constexpr std::size_t kMaximumMidiNotes = 100000u;
constexpr std::size_t kMaximumManifestBytes = 16u * 1024u * 1024u;
constexpr double kMasterCeiling = 0.98;

bool validText(const std::string& value, std::size_t maximum) {
    if (value.empty() || value.size() > maximum) return false;
    for (const unsigned char ch : value)
        if (ch == 0u || ch == '\n' || ch == '\r' || ch == '\t') return false;
    return true;
}

bool validTrackId(const std::string& value) {
    if (value.empty() || value.size() > 48u) return false;
    for (const unsigned char ch : value) {
        const bool allowed = (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')
            || ch == '_' || ch == '-';
        if (!allowed) return false;
    }
    return true;
}

std::string encodeHex(const std::string& value) {
    constexpr char digits[] = "0123456789abcdef";
    std::string encoded;
    encoded.reserve(value.size() * 2u);
    for (const unsigned char byte : value) {
        encoded.push_back(digits[(byte >> 4u) & 0x0fu]);
        encoded.push_back(digits[byte & 0x0fu]);
    }
    return encoded;
}

int hexValue(char ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

bool decodeHex(const std::string& encoded, std::string& value) {
    if ((encoded.size() & 1u) != 0u || encoded.size() > 512u) return false;
    std::string decoded;
    decoded.reserve(encoded.size() / 2u);
    for (std::size_t index = 0u; index < encoded.size(); index += 2u) {
        const int high = hexValue(encoded[index]);
        const int low = hexValue(encoded[index + 1u]);
        if (high < 0 || low < 0) return false;
        decoded.push_back(static_cast<char>((high << 4) | low));
    }
    value = std::move(decoded);
    return true;
}

std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0u;
    while (true) {
        const auto separator = line.find('\t', start);
        if (separator == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, separator - start));
        start = separator + 1u;
    }
    return fields;
}

template <typename Integer>
bool parseInteger(const std::string& value, Integer& output) {
    if (value.empty()) return false;
    Integer parsed{};
    const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size()) return false;
    output = parsed;
    return true;
}

bool parseDouble(const std::string& value, double& output) {
    if (value.empty()) return false;
    char* end = nullptr;
    const double parsed = std::strtod(value.c_str(), &end);
    if (end != value.c_str() + value.size() || !std::isfinite(parsed)) return false;
    output = parsed;
    return true;
}

std::string formatDouble(double value) {
    std::ostringstream out;
    out << std::setprecision(17) << value;
    return out.str();
}

bool regularFile(const std::filesystem::path& path, std::string& error,
                 std::uintmax_t maximumBytes) {
    std::error_code ec;
    const auto status = std::filesystem::symlink_status(path, ec);
    if (ec || std::filesystem::is_symlink(status) || !std::filesystem::is_regular_file(status)) {
        error = "Project media is missing, not a regular file, or is a symbolic link.";
        return false;
    }
    const auto bytes = std::filesystem::file_size(path, ec);
    if (ec || bytes > maximumBytes) {
        error = "Project media exceeds the supported file-size limit.";
        return false;
    }
    return true;
}

bool safeDirectory(const std::filesystem::path& path) {
    std::error_code ec;
    const auto status = std::filesystem::symlink_status(path, ec);
    return !ec && !std::filesystem::is_symlink(status) && std::filesystem::is_directory(status);
}

bool audioShapeValid(const AudioBuffer& audio, int expectedRate, std::string& error) {
    if ((audio.channels != 1 && audio.channels != 2)
        || audio.sampleRate != expectedRate
        || audio.sampleRate < 8000 || audio.sampleRate > 192000
        || audio.samples.empty()
        || audio.samples.size() % static_cast<std::size_t>(audio.channels) != 0u
        || audio.frames() > MaxProjectFrames) {
        error = "A clip has an unsupported channel count, sample rate, or frame length.";
        return false;
    }
    for (const float sample : audio.samples) {
        if (!std::isfinite(static_cast<double>(sample))) {
            error = "A clip contains a non-finite audio sample.";
            return false;
        }
    }
    return true;
}

bool validMidiNote(const MidiNoteEvent& note, std::size_t frames) {
    return note.frame < frames && note.durationFrames > 0u
        && note.durationFrames <= frames - note.frame
        && note.note >= 0 && note.note <= 127
        && note.velocity >= 1 && note.velocity <= 127
        && note.channel <= 15u
        && static_cast<unsigned>(note.part) <= static_cast<unsigned>(MidiPart::Melody);
}

std::size_t timelineFrames(const Project& project) {
    std::size_t frames = 0u;
    for (const auto& track : project.tracks) {
        for (const auto& clip : track.clips) {
            if (clip.startFrame > MaxProjectFrames
                || clip.audio.frames() > MaxProjectFrames - clip.startFrame)
                return MaxProjectFrames + 1u;
            frames = std::max(frames, clip.startFrame + clip.audio.frames());
        }
    }
    return frames;
}

void appendMidiForLane(Track& track, int bpm, int rootNote, int bars, int sampleRate) {
    if (track.clips.empty()) return;
    auto& notes = track.clips.front().audio.midiNotes;
    const std::size_t clipFrames = track.clips.front().audio.frames();

    if (track.part == TrackPart::Drums) {
        const double stepFrames = static_cast<double>(sampleRate) * 60.0
            / static_cast<double>(bpm) / 4.0;
        const std::size_t duration = static_cast<std::size_t>(
            std::max(1.0, std::round(stepFrames * 0.72)));
        for (int bar = 0; bar < bars; ++bar) {
            for (int step = 0; step < 16; ++step) {
                int note = -1;
                int velocity = 76;
                if (step == 0 || step == 8) {
                    note = 36;
                    velocity = step == 0 ? 112 : 100;
                } else if (step == 4 || step == 12) {
                    note = 38;
                    velocity = 98;
                } else if ((step % 2) == 0) {
                    note = 42;
                    velocity = (step % 4) == 0 ? 82 : 68;
                }
                if (note < 0) continue;
                const auto frame = static_cast<std::size_t>(std::round(
                    (static_cast<double>(bar) * 16.0 + static_cast<double>(step)) * stepFrames));
                if (frame <= clipFrames && duration <= clipFrames - frame)
                    notes.push_back({frame, duration, note, velocity, 9u, MidiPart::Drums});
            }
        }
    } else if (track.part == TrackPart::Bass) {
        const double beatFrames = static_cast<double>(sampleRate) * 60.0 / static_cast<double>(bpm);
        const std::size_t duration = static_cast<std::size_t>(
            std::max(1.0, std::round(beatFrames * 1.5)));
        for (int bar = 0; bar < bars; ++bar) {
            for (int beat : {0, 2}) {
                const auto frame = static_cast<std::size_t>(std::round(
                    (static_cast<double>(bar) * 4.0 + static_cast<double>(beat)) * beatFrames));
                if (frame <= clipFrames && duration <= clipFrames - frame)
                    notes.push_back({frame, duration, 36 + rootNote, 96, 0u, MidiPart::Bass});
            }
        }
    }
}

bool writeClipWave(const std::filesystem::path& path, const AudioBuffer& input,
                   std::string& error) {
    if (input.channels == 2) return writeWave(path, input, error);
    AudioBuffer stereo;
    stereo.sampleRate = input.sampleRate;
    stereo.channels = 2;
    stereo.samples.reserve(input.frames() * 2u);
    for (const float sample : input.samples) {
        stereo.samples.push_back(sample);
        stereo.samples.push_back(sample);
    }
    stereo.eventFrames = input.eventFrames;
    stereo.midiNotes = input.midiNotes;
    return writeWave(path, stereo, error);
}

bool renderTrackInternal(const Project& project, const Track& track,
                         AudioBuffer& output, std::string& error) {
    std::size_t frames = 0u;
    for (const auto& clip : track.clips)
        frames = std::max(frames, clip.startFrame + clip.audio.frames());
    if (frames == 0u || frames > MaxProjectFrames) {
        error = "A track must contain audio and stay within the project frame limit.";
        return false;
    }

    AudioBuffer rendered;
    rendered.sampleRate = project.parameters.sampleRate;
    rendered.channels = 2;
    rendered.samples.assign(frames * 2u, 0.0F);
    const double gain = std::pow(10.0, track.gainDb / 20.0);
    const double leftPan = std::sqrt((1.0 - track.pan) * 0.5);
    const double rightPan = std::sqrt((1.0 + track.pan) * 0.5);

    for (const auto& clip : track.clips) {
        if (!audioShapeValid(clip.audio, project.parameters.sampleRate, error)) return false;
        for (std::size_t frame = 0u; frame < clip.audio.frames(); ++frame) {
            const std::size_t source = frame * static_cast<std::size_t>(clip.audio.channels);
            const std::size_t destination = (clip.startFrame + frame) * 2u;
            const double left = static_cast<double>(clip.audio.samples[source]);
            const double right = clip.audio.channels == 1
                ? left : static_cast<double>(clip.audio.samples[source + 1u]);
            rendered.samples[destination] += static_cast<float>(left * gain * leftPan);
            rendered.samples[destination + 1u] += static_cast<float>(right * gain * rightPan);
        }
        for (const auto frame : clip.audio.eventFrames)
            rendered.eventFrames.push_back(clip.startFrame + frame);
        for (const auto& note : clip.audio.midiNotes) {
            auto shifted = note;
            shifted.frame += clip.startFrame;
            rendered.midiNotes.push_back(shifted);
        }
    }
    output = std::move(rendered);
    return true;
}

std::string makeManifest(const Project& project) {
    const auto& p = project.parameters;
    std::ostringstream out;
    out << "VENTUSAMPLE_PROJECT\t1\n";
    out << "project\t" << encodeHex(project.name) << '\n';
    const auto param = [&out](const char* key, const auto& value) {
        out << "param\t" << key << '\t' << value << '\n';
    };
    param("style", static_cast<unsigned>(p.style));
    param("scale", static_cast<unsigned>(p.scale));
    param("sampler", static_cast<unsigned>(p.sampler));
    param("timbre", static_cast<unsigned>(p.timbre));
    param("bpm", p.bpm);
    param("root_note", p.rootNote);
    param("bars", p.bars);
    param("seed", p.seed);
    param("swing", p.swingPercent);
    param("density", p.densityPercent);
    param("grit", p.gritPercent);
    param("saturation", p.saturationPercent);
    param("stereo", p.stereoPercent);
    param("high_pass", p.highPassHz);
    param("low_pass", p.lowPassHz);
    param("snare_offset_ms", p.snareOffsetMs);
    param("sample_rate", p.sampleRate);
    param("source_mix", p.sourceMixPercent);
    param("source_pitch", p.sourcePitchSemitones);
    param("compression_ratio", formatDouble(p.busCompressionRatio));
    param("tpdf_dither", p.tpdfDither ? 1 : 0);
    param("normalize_peak", p.normalizePeak ? 1 : 0);
    param("target_peak_dbfs", formatDouble(p.targetPeakDbfs));
    param("triplet_rolls", p.tripletRolls ? 1 : 0);
    param("micro_humanize", p.microHumanize ? 1 : 0);
    param("vinyl_dust", p.vinylDust ? 1 : 0);
    param("stochastic_enabled", p.stochasticEnabled ? 1 : 0);
    param("stochastic_intensity", p.stochasticIntensityPercent);
    param("stochastic_trigger", p.stochasticTriggerMode);
    param("stochastic_topology", p.stochasticTopology);
    param("stochastic_plugin_mask", p.stochasticPluginMask);
    param("strict_genre", p.strictGenreContract ? 1 : 0);
    param("mastering_enabled", p.masteringEnabled ? 1 : 0);
    out << "tracks\t" << project.tracks.size() << '\n';

    for (const auto& track : project.tracks) {
        out << "track\t" << track.id << '\t' << encodeHex(track.name) << '\t'
            << static_cast<unsigned>(track.part) << '\t'
            << formatDouble(track.gainDb) << '\t' << formatDouble(track.pan) << '\t'
            << (track.muted ? 1 : 0) << '\t' << (track.solo ? 1 : 0) << '\t'
            << track.clips.size() << '\n';
        for (std::size_t clipIndex = 0u; clipIndex < track.clips.size(); ++clipIndex) {
            const auto& clip = track.clips[clipIndex];
            out << "clip\t" << track.id << '\t' << clipIndex << '\t' << clip.startFrame << '\n';
            for (const auto& note : clip.audio.midiNotes) {
                out << "note\t" << track.id << '\t' << clipIndex << '\t'
                    << note.frame << '\t' << note.durationFrames << '\t'
                    << note.note << '\t' << note.velocity << '\t'
                    << static_cast<unsigned>(note.channel) << '\t'
                    << static_cast<unsigned>(note.part) << '\n';
            }
        }
    }
    return out.str();
}

bool writeManifest(const std::filesystem::path& path, const std::string& content,
                   std::string& error) {
    std::ofstream file(path, std::ios::binary | std::ios::out);
    if (!file) {
        error = "Could not create the project manifest.";
        return false;
    }
    file.write(content.data(), static_cast<std::streamsize>(content.size()));
    file.flush();
    if (!file.good()) {
        error = "Could not finish writing the project manifest.";
        return false;
    }
    return true;
}

bool parseParameter(const std::vector<std::string>& fields, Parameters& p,
                    std::set<std::string>& seen) {
    if (fields.size() != 3u || !seen.insert(fields[1]).second) return false;
    const auto& key = fields[1];
    const auto& value = fields[2];
    const auto integer = [&value](auto& target) { return parseInteger(value, target); };
    const auto boolean = [&value](bool& target) {
        int parsed = -1;
        if (!parseInteger(value, parsed) || (parsed != 0 && parsed != 1)) return false;
        target = parsed == 1;
        return true;
    };
    if (key == "style") {
        unsigned parsed{};
        if (!integer(parsed) || parsed > static_cast<unsigned>(Style::BillionaireGoldenEra)) return false;
        p.style = static_cast<Style>(parsed);
    } else if (key == "scale") {
        unsigned parsed{};
        if (!integer(parsed) || parsed > static_cast<unsigned>(Scale::MinorPentatonic)) return false;
        p.scale = static_cast<Scale>(parsed);
    } else if (key == "sampler") {
        unsigned parsed{};
        if (!integer(parsed) || parsed > static_cast<unsigned>(Sampler::MPC5000)) return false;
        p.sampler = static_cast<Sampler>(parsed);
    } else if (key == "timbre") {
        unsigned parsed{};
        if (!integer(parsed) || parsed > static_cast<unsigned>(Timbre::Strings)) return false;
        p.timbre = static_cast<Timbre>(parsed);
    } else if (key == "bpm") return integer(p.bpm);
    else if (key == "root_note") return integer(p.rootNote);
    else if (key == "bars") return integer(p.bars);
    else if (key == "seed") return integer(p.seed);
    else if (key == "swing") return integer(p.swingPercent);
    else if (key == "density") return integer(p.densityPercent);
    else if (key == "grit") return integer(p.gritPercent);
    else if (key == "saturation") return integer(p.saturationPercent);
    else if (key == "stereo") return integer(p.stereoPercent);
    else if (key == "high_pass") return integer(p.highPassHz);
    else if (key == "low_pass") return integer(p.lowPassHz);
    else if (key == "snare_offset_ms") return integer(p.snareOffsetMs);
    else if (key == "sample_rate") return integer(p.sampleRate);
    else if (key == "source_mix") return integer(p.sourceMixPercent);
    else if (key == "source_pitch") return integer(p.sourcePitchSemitones);
    else if (key == "compression_ratio") return parseDouble(value, p.busCompressionRatio);
    else if (key == "tpdf_dither") return boolean(p.tpdfDither);
    else if (key == "normalize_peak") return boolean(p.normalizePeak);
    else if (key == "target_peak_dbfs") return parseDouble(value, p.targetPeakDbfs);
    else if (key == "triplet_rolls") return boolean(p.tripletRolls);
    else if (key == "micro_humanize") return boolean(p.microHumanize);
    else if (key == "vinyl_dust") return boolean(p.vinylDust);
    else if (key == "stochastic_enabled") return boolean(p.stochasticEnabled);
    else if (key == "stochastic_intensity") return integer(p.stochasticIntensityPercent);
    else if (key == "stochastic_trigger") return integer(p.stochasticTriggerMode);
    else if (key == "stochastic_topology") return integer(p.stochasticTopology);
    else if (key == "stochastic_plugin_mask") return integer(p.stochasticPluginMask);
    else if (key == "strict_genre") return boolean(p.strictGenreContract);
    else if (key == "mastering_enabled") return boolean(p.masteringEnabled);
    else return false;
    return true;
}
} // namespace

bool validate(const Project& project, std::string& error) {
    error.clear();
    if (!validText(project.name, 128u)) {
        error = "Project name must contain 1–128 bytes and no control separators.";
        return false;
    }
    Parameters p = project.parameters;
    p.target = Target::FullLoop;
    p.variations = 1;
    p.sourceSamplePath.clear();
    p.exportMidi = false;
    if (const auto issue = ventu::validate(p); !issue.empty()) {
        error = "Project parameters are invalid: " + issue;
        return false;
    }
    if (project.tracks.empty() || project.tracks.size() > MaxTracks) {
        error = "A project must contain between 1 and 32 tracks.";
        return false;
    }

    std::set<std::string> identifiers;
    std::size_t memoryBytes = 0u;
    std::size_t midiCount = 0u;
    for (const auto& track : project.tracks) {
        if (!validTrackId(track.id) || !validText(track.name, 128u)
            || !identifiers.insert(track.id).second
            || static_cast<unsigned>(track.part) > static_cast<unsigned>(TrackPart::Audio)
            || !std::isfinite(track.gainDb) || track.gainDb < -60.0 || track.gainDb > 12.0
            || !std::isfinite(track.pan) || track.pan < -1.0 || track.pan > 1.0
            || track.clips.empty() || track.clips.size() > MaxClipsPerTrack) {
            error = "A track has invalid identity, mixer controls, part type, or clip count.";
            return false;
        }
        for (const auto& clip : track.clips) {
            if (!audioShapeValid(clip.audio, p.sampleRate, error)) return false;
            if (clip.startFrame > MaxProjectFrames
                || clip.audio.frames() > MaxProjectFrames - clip.startFrame) {
                error = "A clip placement exceeds the project frame limit.";
                return false;
            }
            if (clip.audio.samples.size() > MaxProjectAudioBytes / sizeof(float)) {
                error = "A source clip exceeds the project media budget.";
                return false;
            }
            const std::size_t clipBytes = clip.audio.samples.size() * sizeof(float);
            if (clipBytes > MaxProjectAudioBytes - memoryBytes) {
                error = "Project source media exceeds the 512 MiB in-memory budget.";
                return false;
            }
            memoryBytes += clipBytes;
            if (clip.audio.midiNotes.size() > kMaximumMidiNotes - midiCount) {
                error = "Project MIDI event count exceeds the supported limit.";
                return false;
            }
            midiCount += clip.audio.midiNotes.size();
            for (const auto& note : clip.audio.midiNotes) {
                if (!validMidiNote(note, clip.audio.frames())) {
                    error = "A MIDI note exceeds its source clip.";
                    return false;
                }
            }
            for (const auto frame : clip.audio.eventFrames) {
                if (frame >= clip.audio.frames()) {
                    error = "A musical event frame exceeds its source clip.";
                    return false;
                }
            }
        }
    }
    if (timelineFrames(project) > MaxProjectFrames) {
        error = "Project timeline exceeds the 20-million-frame limit.";
        return false;
    }
    return true;
}

bool createBeatProject(const Parameters& parameters, const std::string& name,
                       Project& project, std::string& error) {
    error.clear();
    Parameters base = parameters;
    const std::string sourcePath = parameters.sourceSamplePath;
    base.target = Target::FullLoop;
    base.variations = 1;
    base.exportMidi = false;
    base.sourceSamplePath.clear();
    if (const auto issue = ventu::validate(base); !issue.empty()) {
        error = "Cannot create a project from invalid generator settings: " + issue;
        return false;
    }
    if (!validText(name, 128u)) {
        error = "Choose a project name containing 1–128 bytes.";
        return false;
    }

    AudioBuffer sourceSample;
    const AudioBuffer* sourcePointer = nullptr;
    if (!sourcePath.empty()) {
        std::string loadError;
        sourceSample = loadWave(std::filesystem::u8path(sourcePath), loadError);
        if (!loadError.empty() || sourceSample.samples.empty()) {
            error = "Could not load the selected source sample: " + loadError;
            return false;
        }
        sourcePointer = &sourceSample;
    }

    Project created;
    created.name = name;
    created.parameters = base;
    const std::array<std::pair<Target, std::pair<const char*, const char*>>, 3> lanes{{
        {Target::Drums, {"drums", "Drums"}},
        {Target::Bass, {"bass", "Bass"}},
        {Target::Melody, {"melody", "Melody"}}
    }};

    for (const auto& lane : lanes) {
        Parameters laneParameters = base;
        laneParameters.target = lane.first;
        const AudioBuffer* laneSource = lane.first == Target::Melody ? sourcePointer : nullptr;
        AudioBuffer audio = ventu::render(laneParameters, 0, {}, laneSource);
        if (audio.samples.empty() || audio.channels != 2 || audio.sampleRate != base.sampleRate) {
            error = std::string("The local generator failed to render the ") + lane.second.second + " lane.";
            return false;
        }
        // The melody renderer can intentionally let its final pad ring beyond the loop edge.
        // A project clip cannot reference MIDI frames outside the exported WAV, so trim note tails.
        for (auto& note : audio.midiNotes) {
            if (note.frame >= audio.frames()) {
                note.durationFrames = 0u;
                continue;
            }
            note.durationFrames = std::min(note.durationFrames, audio.frames() - note.frame);
        }
        audio.midiNotes.erase(std::remove_if(audio.midiNotes.begin(), audio.midiNotes.end(),
            [](const MidiNoteEvent& note) { return note.durationFrames == 0u; }),
            audio.midiNotes.end());
        Track track;
        track.id = lane.second.first;
        track.name = lane.second.second;
        track.part = lane.first == Target::Drums ? TrackPart::Drums
            : lane.first == Target::Bass ? TrackPart::Bass : TrackPart::Melody;
        track.clips.push_back({0u, std::move(audio)});
        if (track.part == TrackPart::Drums || track.part == TrackPart::Bass)
            appendMidiForLane(track, base.bpm, base.rootNote, base.bars, base.sampleRate);
        created.tracks.push_back(std::move(track));
    }
    if (!validate(created, error)) return false;
    project = std::move(created);
    return true;
}

bool addAudioTrack(Project& project, const std::string& id, const std::string& name,
                   const AudioBuffer& audio, std::string& error) {
    error.clear();
    if (project.tracks.size() >= MaxTracks || !validTrackId(id) || !validText(name, 128u)) {
        error = "Audio lane identity is invalid or the project already has 32 tracks.";
        return false;
    }
    if (std::any_of(project.tracks.begin(), project.tracks.end(),
        [&id](const Track& track) { return track.id == id; })) {
        error = "Track identifiers must be unique.";
        return false;
    }
    if (!audioShapeValid(audio, project.parameters.sampleRate, error)) return false;
    Track track;
    track.id = id;
    track.name = name;
    track.part = TrackPart::Audio;
    track.clips.push_back({0u, audio});
    project.tracks.push_back(std::move(track));
    if (!validate(project, error)) {
        project.tracks.pop_back();
        return false;
    }
    return true;
}

bool renderTrack(const Project& project, const Track& track,
                 AudioBuffer& output, std::string& error) {
    error.clear();
    if (!validate(project, error)) return false;
    const auto found = std::find_if(project.tracks.begin(), project.tracks.end(),
        [&track](const Track& candidate) { return candidate.id == track.id; });
    if (found == project.tracks.end()) {
        error = "The requested track does not belong to this project.";
        return false;
    }
    return renderTrackInternal(project, *found, output, error);
}

bool renderMaster(const Project& project, AudioBuffer& output, std::string& error) {
    error.clear();
    if (!validate(project, error)) return false;
    const bool hasSolo = std::any_of(project.tracks.begin(), project.tracks.end(),
        [](const Track& track) { return track.solo && !track.muted; });

    const std::size_t frames = timelineFrames(project);
    AudioBuffer master;
    master.sampleRate = project.parameters.sampleRate;
    master.channels = 2;
    master.samples.assign(frames * 2u, 0.0F);

    for (const auto& track : project.tracks) {
        if (track.muted || (hasSolo && !track.solo)) continue;
        AudioBuffer lane;
        if (!renderTrackInternal(project, track, lane, error)) return false;
        if (lane.samples.size() > master.samples.size()) {
            error = "A rendered lane exceeds the project timeline.";
            return false;
        }
        for (std::size_t index = 0u; index < lane.samples.size(); ++index)
            master.samples[index] += lane.samples[index];
        master.eventFrames.insert(master.eventFrames.end(), lane.eventFrames.begin(), lane.eventFrames.end());
        if (lane.midiNotes.size() > kMaximumMidiNotes - master.midiNotes.size()) {
            error = "The combined arrangement exceeds the MIDI event limit.";
            return false;
        }
        master.midiNotes.insert(master.midiNotes.end(), lane.midiNotes.begin(), lane.midiNotes.end());
    }

    double peak = 0.0;
    for (const float sample : master.samples) {
        if (!std::isfinite(static_cast<double>(sample))) {
            error = "The master mix contains a non-finite sample.";
            return false;
        }
        peak = std::max(peak, std::abs(static_cast<double>(sample)));
    }
    if (peak > kMasterCeiling) {
        const double scale = kMasterCeiling / peak;
        for (float& sample : master.samples)
            sample = static_cast<float>(static_cast<double>(sample) * scale);
    }
    std::sort(master.eventFrames.begin(), master.eventFrames.end());
    output = std::move(master);
    return true;
}

bool exportProjectPackage(const Project& project, const std::filesystem::path& destination,
                          PackageReceipt& receipt, std::string& error) {
    receipt = {};
    error.clear();
    if (!validate(project, error)) return false;
    if (destination.empty() || destination.filename().empty()) {
        error = "Choose a destination folder for the project package.";
        return false;
    }

    std::size_t totalPcmBytes = 0u;
    for (const auto& track : project.tracks) {
        for (const auto& clip : track.clips) {
            const std::size_t bytes = clip.audio.samples.size() * sizeof(std::int16_t);
            if (bytes > MaxProjectAudioBytes - totalPcmBytes) {
                error = "The exported project source clips exceed the 512 MiB file budget.";
                return false;
            }
            totalPcmBytes += bytes;
        }
    }

    std::error_code ec;
    if (std::filesystem::exists(destination, ec) || ec) {
        error = "The project destination already exists or cannot be checked; no files were overwritten.";
        return false;
    }
    const auto parent = destination.parent_path().empty()
        ? std::filesystem::current_path(ec) : destination.parent_path();
    if (ec) {
        error = "Could not resolve the project destination parent folder.";
        return false;
    }
    std::filesystem::create_directories(parent, ec);
    if (ec) {
        error = "Could not create the project destination parent folder.";
        return false;
    }

    auto staging = destination;
    staging += ".staging";
    if (std::filesystem::exists(staging, ec) || ec) {
        error = "A staging folder already exists; inspect or remove it before exporting again.";
        return false;
    }
    if (!std::filesystem::create_directories(staging / "audio", ec) || ec) {
        error = "Could not create the project staging folder.";
        return false;
    }
    if (!std::filesystem::create_directories(staging / "stems", ec) || ec) {
        std::error_code ignored;
        std::filesystem::remove_all(staging, ignored);
        error = "Could not create the stems folder.";
        return false;
    }
    if (!std::filesystem::create_directories(staging / "renders", ec) || ec) {
        std::error_code ignored;
        std::filesystem::remove_all(staging, ignored);
        error = "Could not create the renders folder.";
        return false;
    }

    PackageReceipt completed;
    completed.projectDirectory = destination;
    completed.manifest = destination / "project.vsp";
    completed.masterWave = destination / "renders" / "master.wav";
    const auto fail = [&staging, &error](const std::string& message) {
        std::error_code ignored;
        std::filesystem::remove_all(staging, ignored);
        error = message;
        return false;
    };

    for (const auto& track : project.tracks) {
        AudioBuffer stem;
        if (!renderTrackInternal(project, track, stem, error))
            return fail(error.empty() ? "Could not render a project stem." : error);
        const auto stemPath = staging / "stems" / (track.id + ".wav");
        WavExportOptions options;
        options.normalizePeak = false;
        options.tpdfDither = project.parameters.tpdfDither;
        options.ditherSeed = deriveSeed(static_cast<std::uint32_t>(project.parameters.seed),
            static_cast<int>(completed.stems.size()), SeedDomain::Noise);
        if (!writeWave(stemPath, stem, error, options))
            return fail(error.empty() ? "Could not export a track stem." : error);
        completed.stems.push_back(destination / "stems" / (track.id + ".wav"));

        for (std::size_t index = 0u; index < track.clips.size(); ++index) {
            const auto clipPath = staging / "audio"
                / (track.id + "_" + std::to_string(index) + ".wav");
            if (!writeClipWave(clipPath, track.clips[index].audio, error))
                return fail(error.empty() ? "Could not store an editable project clip." : error);
        }
    }

    AudioBuffer master;
    if (!renderMaster(project, master, error))
        return fail(error.empty() ? "Could not render the project master." : error);
    if (!writeWave(staging / "renders" / "master.wav", master, error))
        return fail(error.empty() ? "Could not export the project master WAV." : error);

    if (!master.midiNotes.empty()) {
        Parameters midiParameters = project.parameters;
        midiParameters.target = Target::FullLoop;
        midiParameters.variations = 1;
        midiParameters.sourceSamplePath.clear();
        if (!writeMidiFile(staging / "renders" / "arrangement.mid",
                           midiParameters, master, error))
            return fail(error.empty() ? "Could not export the arrangement MIDI." : error);
        completed.midiFile = destination / "renders" / "arrangement.mid";
    }

    const std::string manifest = makeManifest(project);
    if (manifest.size() > kMaximumManifestBytes)
        return fail("The generated project manifest exceeds its size limit.");
    if (!writeManifest(staging / "project.vsp", manifest, error))
        return fail(error.empty() ? "Could not write the project manifest." : error);

    if (std::filesystem::exists(destination, ec) || ec)
        return fail("The project destination appeared during export; no existing data was replaced.");
    std::filesystem::rename(staging, destination, ec);
    if (ec) return fail("Could not publish the completed project folder.");
    receipt = std::move(completed);
    return true;
}

bool loadProjectPackage(const std::filesystem::path& directory, Project& project,
                        std::string& error) {
    error.clear();
    if (!safeDirectory(directory)) {
        error = "Choose a VentuSample project folder, not a file or symbolic link.";
        return false;
    }
    const auto manifestPath = directory / "project.vsp";
    if (!regularFile(manifestPath, error, kMaximumManifestBytes)) return false;
    if (!safeDirectory(directory / "audio")) {
        error = "The project audio folder is missing or is a symbolic link.";
        return false;
    }

    std::ifstream file(manifestPath, std::ios::binary);
    if (!file) {
        error = "Could not open the project manifest.";
        return false;
    }
    std::string line;
    if (!std::getline(file, line) || line != "VENTUSAMPLE_PROJECT\t1") {
        error = "Unsupported or malformed VentuSample project format.";
        return false;
    }

    struct PendingNote {
        std::string trackId;
        std::size_t clipIndex{0u};
        MidiNoteEvent note;
    };

    Project loaded;
    bool hasName = false;
    bool hasTrackCount = false;
    std::size_t declaredTracks = 0u;
    std::set<std::string> seenParameters;
    std::map<std::string, std::size_t> trackIndexes;
    std::map<std::string, std::size_t> expectedClipCounts;
    std::map<std::string, std::vector<std::pair<std::size_t, std::size_t>>> clipRecords;
    std::vector<PendingNote> notes;
    std::size_t lineCount = 0u;

    while (std::getline(file, line)) {
        if (++lineCount > 150000u || line.size() > 4096u) {
            error = "The project manifest exceeds its line-count or line-length limit.";
            return false;
        }
        if (line.empty()) continue;
        const auto fields = splitTabs(line);
        if (fields[0] == "project") {
            if (hasName || fields.size() != 2u || !decodeHex(fields[1], loaded.name)
                || !validText(loaded.name, 128u)) {
                error = "The project name record is invalid or duplicated.";
                return false;
            }
            hasName = true;
        } else if (fields[0] == "param") {
            if (!parseParameter(fields, loaded.parameters, seenParameters)) {
                error = "A project parameter is unknown, duplicated, or malformed.";
                return false;
            }
        } else if (fields[0] == "tracks") {
            if (hasTrackCount || fields.size() != 2u
                || !parseInteger(fields[1], declaredTracks)
                || declaredTracks == 0u || declaredTracks > MaxTracks) {
                error = "The declared track count is invalid.";
                return false;
            }
            hasTrackCount = true;
        } else if (fields[0] == "track") {
            if (fields.size() != 9u || loaded.tracks.size() >= MaxTracks
                || !validTrackId(fields[1]) || trackIndexes.contains(fields[1])) {
                error = "A project track record is malformed or duplicated.";
                return false;
            }
            Track track;
            track.id = fields[1];
            if (!decodeHex(fields[2], track.name) || !validText(track.name, 128u)) {
                error = "A project track name is malformed.";
                return false;
            }
            unsigned part = 0u;
            int muted = -1;
            int solo = -1;
            std::size_t clipCount = 0u;
            if (!parseInteger(fields[3], part) || part > static_cast<unsigned>(TrackPart::Audio)
                || !parseDouble(fields[4], track.gainDb) || !parseDouble(fields[5], track.pan)
                || !parseInteger(fields[6], muted) || (muted != 0 && muted != 1)
                || !parseInteger(fields[7], solo) || (solo != 0 && solo != 1)
                || !parseInteger(fields[8], clipCount)
                || clipCount == 0u || clipCount > MaxClipsPerTrack) {
                error = "A project track has invalid mixer controls or clip count.";
                return false;
            }
            track.part = static_cast<TrackPart>(part);
            track.muted = muted == 1;
            track.solo = solo == 1;
            track.clips.reserve(clipCount);
            trackIndexes.emplace(track.id, loaded.tracks.size());
            expectedClipCounts.emplace(track.id, clipCount);
            clipRecords.emplace(track.id, std::vector<std::pair<std::size_t, std::size_t>>{});
            loaded.tracks.push_back(std::move(track));
        } else if (fields[0] == "clip") {
            if (fields.size() != 4u || !trackIndexes.contains(fields[1])) {
                error = "A clip references an unknown track or has an invalid record.";
                return false;
            }
            std::size_t index = 0u;
            std::size_t startFrame = 0u;
            if (!parseInteger(fields[2], index) || !parseInteger(fields[3], startFrame)
                || startFrame > MaxProjectFrames) {
                error = "A clip has an invalid index or timeline position.";
                return false;
            }
            auto& records = clipRecords[fields[1]];
            if (records.size() >= expectedClipCounts[fields[1]]
                || std::any_of(records.begin(), records.end(),
                    [index](const auto& record) { return record.first == index; })) {
                error = "A track contains duplicate clip indexes or too many clips.";
                return false;
            }
            records.emplace_back(index, startFrame);
        } else if (fields[0] == "note") {
            if (fields.size() != 9u || !trackIndexes.contains(fields[1])
                || notes.size() >= kMaximumMidiNotes) {
                error = "A note references an unknown track or exceeds the MIDI event limit.";
                return false;
            }
            PendingNote pending;
            pending.trackId = fields[1];
            unsigned channel = 0u;
            unsigned part = 0u;
            if (!parseInteger(fields[2], pending.clipIndex)
                || !parseInteger(fields[3], pending.note.frame)
                || !parseInteger(fields[4], pending.note.durationFrames)
                || !parseInteger(fields[5], pending.note.note)
                || !parseInteger(fields[6], pending.note.velocity)
                || !parseInteger(fields[7], channel) || channel > 15u
                || !parseInteger(fields[8], part)
                || part > static_cast<unsigned>(MidiPart::Melody)) {
                error = "A MIDI note record is malformed.";
                return false;
            }
            pending.note.channel = static_cast<std::uint8_t>(channel);
            pending.note.part = static_cast<MidiPart>(part);
            notes.push_back(std::move(pending));
        } else {
            error = "The project manifest contains an unsupported record.";
            return false;
        }
    }

    if (file.bad() || !hasName || !hasTrackCount || loaded.tracks.size() != declaredTracks) {
        error = "The project manifest is incomplete or could not be read.";
        return false;
    }
    constexpr std::size_t requiredParameters = 33u;
    if (seenParameters.size() != requiredParameters) {
        error = "The project manifest is missing required generator parameters.";
        return false;
    }
    loaded.parameters.target = Target::FullLoop;
    loaded.parameters.variations = 1;
    loaded.parameters.exportMidi = false;
    loaded.parameters.sourceSamplePath.clear();

    std::size_t totalPcmBytes = 0u;
    for (auto& track : loaded.tracks) {
        auto& records = clipRecords[track.id];
        if (records.size() != expectedClipCounts[track.id]) {
            error = "A track does not contain the number of clip records declared in the manifest.";
            return false;
        }
        std::sort(records.begin(), records.end());
        for (std::size_t index = 0u; index < records.size(); ++index) {
            if (records[index].first != index) {
                error = "Clip indexes must be contiguous and start at zero.";
                return false;
            }
            const auto mediaPath = directory / "audio"
                / (track.id + "_" + std::to_string(index) + ".wav");
            if (!regularFile(mediaPath, error, 128u * 1024u * 1024u)) return false;
            const auto bytes = std::filesystem::file_size(mediaPath, ec);
            if (ec || bytes > MaxProjectAudioBytes - totalPcmBytes) {
                error = "Project media exceeds the 512 MiB import budget.";
                return false;
            }
            totalPcmBytes += static_cast<std::size_t>(bytes);
            std::string loadError;
            AudioBuffer audio = loadWave(mediaPath, loadError);
            if (!loadError.empty() || audio.samples.empty()) {
                error = "Could not load project clip: " + loadError;
                return false;
            }
            if (audio.sampleRate != loaded.parameters.sampleRate) {
                error = "A project clip does not match the project's declared sample rate.";
                return false;
            }
            track.clips.push_back({records[index].second, std::move(audio)});
        }
    }

    for (const auto& pending : notes) {
        const auto trackIndex = trackIndexes.find(pending.trackId);
        if (trackIndex == trackIndexes.end()) {
            error = "A MIDI note refers to a missing track.";
            return false;
        }
        auto& track = loaded.tracks[trackIndex->second];
        if (pending.clipIndex >= track.clips.size()
            || !validMidiNote(pending.note, track.clips[pending.clipIndex].audio.frames())) {
            error = "A MIDI note refers to a missing clip or exceeds its bounds.";
            return false;
        }
        track.clips[pending.clipIndex].audio.midiNotes.push_back(pending.note);
    }

    if (!validate(loaded, error)) return false;
    project = std::move(loaded);
    return true;
}
} // namespace ventu::arrangement
