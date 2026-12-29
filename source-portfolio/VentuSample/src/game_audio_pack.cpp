#include "game_audio_pack.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <numbers>
#include <sstream>
#include <string_view>
#include <system_error>
#include <vector>

namespace ventu::game_audio {
namespace {

constexpr double kPi = std::numbers::pi_v<double>;
constexpr std::size_t kMaximumFrames = 9'500'000u;
constexpr std::size_t kMaximumProjectName = 64u;

struct Buffer {
    int sample_rate{48000};
    std::vector<float> samples;

    std::size_t frames() const noexcept { return samples.size() / 2u; }
};

struct Meter {
    double peak{0.0};
    double rms{0.0};
};

enum class EffectKind {
    SwordSwing, BladeImpact, Explosion, EnergyCharge, EnergyRelease,
    Footsteps, EngineRoom, PortalOpen, Startup, Shutdown,
    Notification, Success, Warning, Error, Navigation, Selection
};

struct EffectRecipe {
    const char* category;
    const char* name;
    double duration;
    bool loopable;
    EffectKind kind;
};

constexpr std::array<EffectRecipe, 16> kEffects{{
    {"game/combat", "sword_swing", 1.35, false, EffectKind::SwordSwing},
    {"game/combat", "blade_impact", 1.10, false, EffectKind::BladeImpact},
    {"game/combat", "explosion", 2.80, false, EffectKind::Explosion},
    {"game/energy", "energy_charge", 2.20, false, EffectKind::EnergyCharge},
    {"game/energy", "energy_release", 1.65, false, EffectKind::EnergyRelease},
    {"game/movement", "stone_footsteps", 2.40, false, EffectKind::Footsteps},
    {"game/environment", "dark_engine_room_loop", 4.00, true, EffectKind::EngineRoom},
    {"game/environment", "portal_open", 2.60, false, EffectKind::PortalOpen},
    {"duck-os", "startup", 3.20, false, EffectKind::Startup},
    {"duck-os", "shutdown", 2.40, false, EffectKind::Shutdown},
    {"duck-os", "notification", 0.85, false, EffectKind::Notification},
    {"duck-os", "success", 1.20, false, EffectKind::Success},
    {"duck-os", "warning", 1.25, false, EffectKind::Warning},
    {"duck-os", "error", 1.10, false, EffectKind::Error},
    {"duck-os", "navigation", 0.18, false, EffectKind::Navigation},
    {"duck-os", "selection", 0.42, false, EffectKind::Selection}
}};

std::string jsonEscape(std::string_view value) {
    std::string output;
    output.reserve(value.size() + 8u);
    for (const unsigned char ch : value) {
        switch (ch) {
        case '"': output += "\\\""; break;
        case '\\': output += "\\\\"; break;
        case '\b': output += "\\b"; break;
        case '\f': output += "\\f"; break;
        case '\n': output += "\\n"; break;
        case '\r': output += "\\r"; break;
        case '\t': output += "\\t"; break;
        default:
            if (ch < 0x20u) {
                constexpr char digits[] = "0123456789abcdef";
                output += "\\u00";
                output += digits[(ch >> 4u) & 0x0fu];
                output += digits[ch & 0x0fu];
            } else {
                output += static_cast<char>(ch);
            }
        }
    }
    return output;
}

std::string safeName(std::string_view name) {
    std::string result;
    result.reserve(name.size());
    for (const unsigned char ch : name) {
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9')) {
            result += static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch + ('a' - 'A') : ch);
        } else if (!result.empty() && result.back() != '-') {
            result += '-';
        }
    }
    while (!result.empty() && result.back() == '-') result.pop_back();
    if (result.empty()) result = "game-audio";
    return result;
}

std::uint32_t mixSeed(std::uint32_t seed, std::uint32_t stream) noexcept {
    std::uint32_t value = seed ^ (stream * 0x9e3779b9u) ^ 0x85ebca6bu;
    value ^= value >> 16u;
    value *= 0x7feb352du;
    value ^= value >> 15u;
    value *= 0x846ca68bu;
    return value ^ (value >> 16u);
}

float noiseAt(std::uint32_t seed, std::uint64_t index) noexcept {
    std::uint32_t value = seed ^ static_cast<std::uint32_t>(index)
        ^ static_cast<std::uint32_t>(index >> 32u);
    value ^= value >> 16u;
    value *= 0x7feb352du;
    value ^= value >> 15u;
    value *= 0x846ca68bu;
    value ^= value >> 16u;
    return static_cast<float>(static_cast<double>(value) / 2147483647.5 - 1.0);
}

void writeU16(std::ostream& out, std::uint16_t value) {
    out.put(static_cast<char>(value & 0xffu));
    out.put(static_cast<char>((value >> 8u) & 0xffu));
}

void writeU32(std::ostream& out, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32u; shift += 8u)
        out.put(static_cast<char>((value >> shift) & 0xffu));
}

bool writeWave(const std::filesystem::path& path, const Buffer& audio, std::string& error) {
    if (audio.sample_rate < 8000 || audio.sample_rate > 192000 || audio.frames() == 0u ||
        audio.samples.size() % 2u != 0u || audio.frames() > kMaximumFrames) {
        error = "Audio buffer has an unsupported sample rate, channel layout or frame count.";
        return false;
    }

    constexpr std::uint16_t channels = 2u;
    constexpr std::uint16_t bits = 24u;
    constexpr std::uint16_t block_align = channels * (bits / 8u);
    const auto data_size = static_cast<std::uint64_t>(audio.frames()) * block_align;
    if (data_size > std::numeric_limits<std::uint32_t>::max() - 36u) {
        error = "PCM24 WAV exceeds the RIFF 32-bit size limit.";
        return false;
    }

    const auto temporary = path.string() + ".partial";
    std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
    if (!out) {
        error = "Cannot create audio file: " + path.string();
        return false;
    }

    out.write("RIFF", 4);
    writeU32(out, static_cast<std::uint32_t>(36u + data_size));
    out.write("WAVEfmt ", 8);
    writeU32(out, 16u);
    writeU16(out, 1u);
    writeU16(out, channels);
    writeU32(out, static_cast<std::uint32_t>(audio.sample_rate));
    writeU32(out, static_cast<std::uint32_t>(audio.sample_rate) * block_align);
    writeU16(out, block_align);
    writeU16(out, bits);
    out.write("data", 4);
    writeU32(out, static_cast<std::uint32_t>(data_size));

    for (float value : audio.samples) {
        const float finite_value = std::isfinite(value) ? value : 0.0f;
        const float sample = std::clamp(finite_value, -1.0f, 0.999969f);
        const auto quantized = static_cast<std::int32_t>(std::lrint(sample * 8388607.0f));
        const auto packed = static_cast<std::uint32_t>(quantized);
        out.put(static_cast<char>(packed & 0xffu));
        out.put(static_cast<char>((packed >> 8u) & 0xffu));
        out.put(static_cast<char>((packed >> 16u) & 0xffu));
    }
    out.flush();
    if (!out) {
        out.close();
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        error = "A write error occurred while exporting: " + path.string();
        return false;
    }
    out.close();

    std::error_code ec;
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        std::filesystem::remove(temporary, ec);
        error = "Cannot publish completed WAV file: " + path.string();
        return false;
    }
    return true;
}

Meter measure(const Buffer& audio) {
    Meter meter;
    if (audio.samples.empty()) return meter;
    long double square_sum = 0.0L;
    for (float value : audio.samples) {
        const double sample = std::isfinite(value) ? static_cast<double>(value) : 0.0;
        meter.peak = std::max(meter.peak, std::abs(sample));
        square_sum += static_cast<long double>(sample) * static_cast<long double>(sample);
    }
    meter.rms = std::sqrt(static_cast<double>(square_sum / audio.samples.size()));
    return meter;
}

void normalize(Buffer& audio, float target_peak) {
    const auto meter = measure(audio);
    if (meter.peak <= 1.0e-8) return;
    const float gain = target_peak / static_cast<float>(meter.peak);
    for (float& sample : audio.samples) sample *= gain;
}

void setStereo(Buffer& buffer, std::size_t frame, double sample, double pan = 0.0) {
    if (frame >= buffer.frames()) return;
    pan = std::clamp(pan, -0.85, 0.85);
    const double left = std::sqrt((1.0 - pan) * 0.5);
    const double right = std::sqrt((1.0 + pan) * 0.5);
    buffer.samples[frame * 2u] += static_cast<float>(sample * left);
    buffer.samples[frame * 2u + 1u] += static_cast<float>(sample * right);
}

std::size_t frameCount(double seconds, int sample_rate) {
    const double requested = std::ceil(seconds * static_cast<double>(sample_rate));
    return static_cast<std::size_t>(std::clamp(requested, 1.0, static_cast<double>(kMaximumFrames)));
}

double chordFrequency(int midi_note) {
    return 440.0 * std::pow(2.0, (static_cast<double>(midi_note) - 69.0) / 12.0);
}

void renderMusicStem(const char* stem_name, Buffer& audio, int bpm,
                     int bars_per_section, std::uint32_t seed) {
    const double sr = static_cast<double>(audio.sample_rate);
    const double beat_seconds = 60.0 / static_cast<double>(bpm);
    const double bar_seconds = beat_seconds * 4.0;
    const int section_bars = bars_per_section;
    const int total_bars = section_bars * 8;
    const int section_index[] = {0, section_bars, section_bars * 2,
                                 section_bars * 4, section_bars * 5, section_bars * 7};
    const double section_energy[] = {0.28, 0.42, 0.82, 0.46, 1.0, 0.30};
    const int progression[] = {0, 8, 3, 10};
    const int motif[] = {0, 3, 7, 10, 12, 10, 7, 3, 5, 7, 10, 14, 12, 10, 7, 3};
    const std::string_view name(stem_name);
    const auto frames = audio.frames();
    const std::uint32_t noise_seed = mixSeed(seed, 11u);

    for (std::size_t frame = 0; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / sr;
        const double beat_position = time / beat_seconds;
        const int bar = std::min(total_bars - 1, static_cast<int>(beat_position / 4.0));
        const int beat = static_cast<int>(beat_position) % 4;
        const double beat_fraction = beat_position - std::floor(beat_position);
        int section = 0;
        for (int candidate = 1; candidate < 6; ++candidate) {
            if (bar >= section_index[candidate]) section = candidate;
        }
        const int chord = progression[(bar / 2) % 4];
        double energy = section_energy[section];
        if (section == 1) energy *= 0.65 + 0.35 * std::clamp(
            static_cast<double>(bar - section_index[1]) / std::max(1, section_bars - 1), 0.0, 1.0);
        if (section == 5) energy *= 1.0 - 0.55 * std::clamp(
            static_cast<double>(bar - section_index[5]) / std::max(1, section_bars - 1), 0.0, 1.0);

        double value = 0.0;
        const double noise = static_cast<double>(noiseAt(noise_seed, frame));
        if (name == "strings") {
            const double pad_attack = std::min(1.0, std::fmod(time, bar_seconds * 2.0) / 1.4 + 0.18);
            const double vibrato = 0.003 * std::sin(2.0 * kPi * 4.7 * time);
            const int notes[] = {48 + chord, 51 + chord, 55 + chord, 60 + chord, 67 + chord};
            for (int i = 0; i < 5; ++i) {
                const double frequency = chordFrequency(notes[i] + 12) * (1.0 + vibrato + i * 0.0007);
                const double phase = 2.0 * kPi * frequency * time;
                value += std::sin(phase) * (0.72 / (1.0 + i * 0.22));
                value += std::sin(phase * 2.0 + i * 0.13) * (0.16 / (1.0 + i * 0.35));
            }
            value *= 0.16 * energy * pad_attack;
        } else if (name == "bass") {
            const bool trigger = beat == 0 || beat == 2;
            const double beat_time = beat_fraction * beat_seconds;
            const double decay = std::exp(-beat_time * 3.6);
            const double frequency = chordFrequency(36 + chord);
            value = trigger ? (std::sin(2.0 * kPi * frequency * beat_time) * 0.74 +
                               std::sin(2.0 * kPi * frequency * 2.0 * beat_time) * 0.16) * decay : 0.0;
            if (section == 0 || section == 3 || section == 5) value *= 0.75;
            value *= 0.42 * energy;
        } else if (name == "lead") {
            if (section >= 2 && section <= 4) {
                const double step = std::floor(beat_position * 2.0);
                const int step_index = static_cast<int>(step) % 16;
                const double step_time = (beat_position * 2.0 - step) * beat_seconds * 0.5;
                const double note_hz = chordFrequency(72 + chord + motif[step_index]);
                const double note_envelope = std::exp(-step_time * 5.4);
                const double phase = 2.0 * kPi * note_hz * step_time;
                const double pluck = std::sin(phase) * 0.72 + std::sin(phase * 2.0) * 0.22 +
                                     std::sin(phase * 3.0) * 0.06;
                const bool sparse = (step_index % 8 == 7 && section != 4);
                value = sparse ? 0.0 : pluck * note_envelope * 0.24 * energy;
            }
        } else if (name == "percussion") {
            const double beat_time = beat_fraction * beat_seconds;
            const double half_step = std::fmod(beat_position * 2.0, 1.0);
            const double kick = (beat == 0 || beat == 2)
                ? std::sin(2.0 * kPi * (47.0 + 85.0 * std::exp(-beat_time * 34.0)) * beat_time)
                    * std::exp(-beat_time * 13.0) * 0.8 : 0.0;
            const double snare_time = beat_time;
            const double snare = (beat == 1 || beat == 3)
                ? (noise * std::exp(-snare_time * 31.0) * 0.34 +
                   std::sin(2.0 * kPi * 190.0 * snare_time) * std::exp(-snare_time * 20.0) * 0.25) : 0.0;
            const double hat = (half_step < 0.16)
                ? noise * std::exp(-half_step * 85.0) * 0.10 : 0.0;
            value = (kick + snare + hat) * energy;
            if (section == 0 || section == 3 || section == 5) value *= 0.55;
        } else if (name == "atmosphere") {
            const double drone_hz = chordFrequency(60 + chord);
            const double shimmer = std::sin(2.0 * kPi * (drone_hz * 2.01) * time + 0.6);
            const double slow = 0.5 + 0.5 * std::sin(2.0 * kPi * 0.11 * time);
            const double sweep = (section == 1 || section == 4)
                ? std::clamp(static_cast<double>(bar - section_index[section] + 1) /
                             static_cast<double>(section_bars), 0.0, 1.0) : 0.22;
            value = (std::sin(2.0 * kPi * drone_hz * time) * 0.52 + shimmer * 0.18 +
                     noise * (0.10 + sweep * 0.12)) * slow * energy * 0.16;
        }
        const double pan = name == "lead" ? 0.10 * std::sin(time * 0.23)
                         : name == "strings" ? -0.05 : 0.0;
        setStereo(audio, frame, value, pan);
    }

    const auto meter = measure(audio);
    if (meter.peak > 0.000001) normalize(audio, 0.48f);
}

Buffer makeEffect(const EffectRecipe& recipe, int sample_rate, std::uint32_t seed) {
    Buffer audio;
    audio.sample_rate = sample_rate;
    const auto frames = frameCount(recipe.duration, sample_rate);
    audio.samples.assign(frames * 2u, 0.0f);
    const std::uint32_t noise_seed = mixSeed(seed, static_cast<std::uint32_t>(recipe.kind) + 101u);

    for (std::size_t frame = 0; frame < frames; ++frame) {
        const double time = static_cast<double>(frame) / sample_rate;
        const double position = time / recipe.duration;
        const double noise = static_cast<double>(noiseAt(noise_seed, frame));
        double value = 0.0;
        double pan = 0.0;
        switch (recipe.kind) {
        case EffectKind::SwordSwing: {
            const double sweep = 1150.0 - 850.0 * position;
            const double blade = std::sin(2.0 * kPi * sweep * time) * 0.25;
            const double air = noise * std::exp(-time * 4.8) * std::sin(kPi * position);
            value = (blade * std::exp(-time * 2.5) + air * 0.65) * (1.0 - position * 0.3);
            pan = 0.35 * std::sin(position * kPi);
            break;
        }
        case EffectKind::BladeImpact: {
            const double decay = std::exp(-time * 5.0);
            const double metal = std::sin(2.0 * kPi * 730.0 * time) * 0.36 +
                std::sin(2.0 * kPi * 1130.0 * time) * 0.22 +
                std::sin(2.0 * kPi * 1690.0 * time) * 0.12;
            const double thump = std::sin(2.0 * kPi * (72.0 + 60.0 * std::exp(-time * 30.0)) * time)
                * std::exp(-time * 18.0) * 0.70;
            value = metal * decay + thump + noise * std::exp(-time * 48.0) * 0.22;
            break;
        }
        case EffectKind::Explosion: {
            const double sub = std::sin(2.0 * kPi * (36.0 + 55.0 * std::exp(-time * 2.5)) * time)
                * std::exp(-time * 2.3);
            const double blast = noise * std::exp(-time * 1.7) * (0.5 + 0.5 * std::exp(-time * 9.0));
            value = sub * 0.65 + blast * 0.42;
            break;
        }
        case EffectKind::EnergyCharge: {
            const double sweep = 180.0 + 1120.0 * position * position;
            const double phase = 2.0 * kPi * (180.0 * time + 560.0 * time * time / recipe.duration);
            const double rise = std::pow(position, 1.6);
            value = (std::sin(phase) * 0.28 + noise * 0.12) * rise;
            value += std::sin(2.0 * kPi * sweep * time) * 0.08 * rise;
            break;
        }
        case EffectKind::EnergyRelease: {
            const double sweep = 1300.0 - 900.0 * position;
            const double phase = 2.0 * kPi * (sweep * time);
            value = (std::sin(phase) * 0.38 + noise * 0.35) * std::exp(-time * 2.6);
            value += std::sin(2.0 * kPi * 52.0 * time) * std::exp(-time * 8.0) * 0.32;
            break;
        }
        case EffectKind::Footsteps: {
            const double step = std::fmod(time, 0.58);
            const double impact = std::exp(-step * 35.0);
            const double heel = std::sin(2.0 * kPi * (78.0 + 20.0 * static_cast<double>(frame / static_cast<std::size_t>(sample_rate * 0.58) % 2u)) * step)
                * impact;
            const double grit = noise * std::exp(-step * 44.0) * 0.16;
            value = (heel * 0.58 + grit) * (time < 2.1 ? 0.78 : 0.0);
            pan = (static_cast<int>(time / 0.58) % 2 == 0) ? -0.22 : 0.22;
            break;
        }
        case EffectKind::EngineRoom: {
            const double phase = 2.0 * kPi * position;
            value = std::sin(phase * 2.0) * 0.18 + std::sin(phase * 5.0 + 0.4) * 0.07 +
                    std::sin(phase * 9.0 + 1.1) * 0.025;
            value += (std::sin(phase * 13.0 + 0.2) + std::sin(phase * 23.0 + 0.4)) * 0.012;
            pan = std::sin(phase) * 0.08;
            break;
        }
        case EffectKind::PortalOpen: {
            const double sweep = 90.0 + 1050.0 * position;
            value = std::sin(2.0 * kPi * (90.0 * time + 525.0 * time * time / recipe.duration))
                * (0.2 + 0.45 * position);
            value += noise * std::sin(kPi * position) * 0.22;
            value += std::sin(2.0 * kPi * sweep * time) * 0.06;
            break;
        }
        case EffectKind::Startup:
        case EffectKind::Shutdown:
        case EffectKind::Notification:
        case EffectKind::Success:
        case EffectKind::Warning:
        case EffectKind::Error:
        case EffectKind::Navigation:
        case EffectKind::Selection: {
            const auto tone = [&](double start, double frequency, double length, double gain) {
                const double local = time - start;
                if (local < 0.0 || local >= length) return 0.0;
                const double decay = std::exp(-local * (recipe.kind == EffectKind::Navigation ? 24.0 : 4.8));
                return std::sin(2.0 * kPi * frequency * local) * decay * gain;
            };
            switch (recipe.kind) {
            case EffectKind::Startup:
                value = tone(0.12, 392.0, 0.70, 0.30) + tone(0.62, 523.25, 0.80, 0.28) +
                        tone(1.25, 783.99, 1.25, 0.27) + tone(1.28, 1174.66, 0.85, 0.08);
                break;
            case EffectKind::Shutdown:
                value = tone(0.10, 783.99, 0.60, 0.23) + tone(0.58, 523.25, 0.65, 0.24) +
                        tone(1.10, 392.0, 1.00, 0.25);
                break;
            case EffectKind::Notification:
                value = tone(0.02, 880.0, 0.36, 0.28) + tone(0.22, 1174.66, 0.52, 0.24);
                break;
            case EffectKind::Success:
                value = tone(0.03, 523.25, 0.34, 0.23) + tone(0.23, 659.25, 0.38, 0.22) +
                        tone(0.43, 783.99, 0.65, 0.25);
                break;
            case EffectKind::Warning:
                value = tone(0.02, 740.0, 0.42, 0.28) + tone(0.60, 740.0, 0.42, 0.28);
                break;
            case EffectKind::Error:
                value = tone(0.03, 311.13, 0.65, 0.28) + tone(0.08, 370.0, 0.58, 0.16) +
                        tone(0.55, 277.18, 0.50, 0.22);
                break;
            case EffectKind::Navigation:
                value = tone(0.0, 1320.0, 0.12, 0.24) + noise * std::exp(-time * 80.0) * 0.025;
                break;
            case EffectKind::Selection:
                value = tone(0.02, 1046.5, 0.34, 0.24);
                break;
            default: break;
            }
            break;
        }
        }
        setStereo(audio, frame, value, pan);
    }
    normalize(audio, recipe.loopable ? 0.42f : 0.72f);
    return audio;
}

bool writeAsset(const std::filesystem::path& root, const std::string& category,
                const std::string& file_name, Buffer& audio, bool loopable,
                std::vector<AssetInfo>& assets, std::string& error) {
    const auto path = root / category / file_name;
    std::error_code ec;
    std::filesystem::create_directories(path.parent_path(), ec);
    if (ec) {
        error = "Cannot create asset directory: " + path.parent_path().string();
        return false;
    }
    if (!writeWave(path, audio, error)) return false;
    const auto meter = measure(audio);
    assets.push_back({category, file_name, static_cast<double>(audio.frames()) / audio.sample_rate,
                      meter.peak, meter.rms, loopable});
    return true;
}

} // namespace

std::string validate(const PackSettings& settings) {
    if (settings.output_directory.empty()) return "Choose an output directory.";
    if (settings.project_name.empty() || settings.project_name.size() > kMaximumProjectName)
        return "Project name must contain 1..64 UTF-8 bytes.";
    if (settings.project_name.find('\0') != std::string::npos)
        return "Project name cannot contain NUL.";
    if (settings.sample_rate != 44100 && settings.sample_rate != 48000)
        return "Sample rate must be 44100 or 48000 Hz.";
    if (settings.bpm < 60 || settings.bpm > 190)
        return "BPM must be within 60..190.";
    if (settings.bars_per_section < 1 || settings.bars_per_section > 6)
        return "Bars per section must be within 1..6 to keep render memory bounded.";
    if (settings.seed == 0u) return "Seed must be non-zero.";
    return {};
}

PackResult generate(const PackSettings& settings) {
    PackResult result;
    if (const auto issue = validate(settings); !issue.empty()) {
        result.error = issue;
        return result;
    }

    std::error_code ec;
    std::filesystem::create_directories(settings.output_directory, ec);
    if (ec) {
        result.error = "Cannot create output directory: " + ec.message();
        return result;
    }

    std::ostringstream folder_name;
    folder_name << safeName(settings.project_name) << "_seed_" << settings.seed;
    const auto final_directory = settings.output_directory / folder_name.str();
    const auto staging_directory = settings.output_directory / (folder_name.str() + ".staging");
    if (std::filesystem::exists(final_directory) || std::filesystem::exists(staging_directory)) {
        result.error = "The target pack or its staging directory already exists; existing content was preserved.";
        return result;
    }
    if (!std::filesystem::create_directory(staging_directory, ec) || ec) {
        result.error = "Cannot create pack staging directory: " + ec.message();
        return result;
    }

    const auto cleanup = [&] {
        std::error_code ignored;
        std::filesystem::remove_all(staging_directory, ignored);
    };

    try {
        const int total_bars = settings.bars_per_section * 8;
        const double duration = static_cast<double>(total_bars) * 4.0 * 60.0 /
            static_cast<double>(settings.bpm);
        const auto music_frames = frameCount(duration, settings.sample_rate);
        if (music_frames > kMaximumFrames) {
            result.error = "Requested music render exceeds the frame budget.";
            cleanup();
            return result;
        }

        const std::array<const char*, 5> stem_names{{"strings", "lead", "bass", "percussion", "atmosphere"}};
        Buffer master;
        master.sample_rate = settings.sample_rate;
        master.samples.assign(music_frames * 2u, 0.0f);

        for (std::size_t stem_index = 0; stem_index < stem_names.size(); ++stem_index) {
            Buffer stem;
            stem.sample_rate = settings.sample_rate;
            stem.samples.assign(music_frames * 2u, 0.0f);
            renderMusicStem(stem_names[stem_index], stem, settings.bpm, settings.bars_per_section,
                            mixSeed(settings.seed, static_cast<std::uint32_t>(stem_index + 1u)));
            const float mix_gain = stem_index == 3u ? 0.84f : stem_index == 2u ? 0.92f : 0.78f;
            for (std::size_t i = 0; i < stem.samples.size(); ++i)
                master.samples[i] += stem.samples[i] * mix_gain;
            if (!writeAsset(staging_directory, "music/stems", std::string(stem_names[stem_index]) + ".wav",
                            stem, false, result.assets, result.error)) {
                cleanup();
                return result;
            }
        }

        for (float& sample : master.samples) sample = std::tanh(sample * 0.78f);
        normalize(master, 0.88f);
        if (!writeAsset(staging_directory, "music", "main_theme_full.wav", master, false,
                        result.assets, result.error)) {
            cleanup();
            return result;
        }

        for (std::size_t index = 0; index < kEffects.size(); ++index) {
            const auto& recipe = kEffects[index];
            Buffer effect = makeEffect(recipe, settings.sample_rate,
                                       mixSeed(settings.seed, static_cast<std::uint32_t>(100u + index)));
            if (!writeAsset(staging_directory, recipe.category, std::string(recipe.name) + ".wav",
                            effect, recipe.loopable, result.assets, result.error)) {
                cleanup();
                return result;
            }
        }

        {
            std::ofstream readme(staging_directory / "PACK_README.txt", std::ios::binary | std::ios::trunc);
            readme << "VentuSample AAA Game + Duck OS Audio Starter Pack\n\n"
                   << "Music: Apex of Dusk — 120-second cinematic instrumental cue, 96 BPM.\n"
                   << "Master: music/main_theme_full.wav\n"
                   << "Stems: strings, lead, bass, percussion, atmosphere.\n"
                   << "Game SFX: combat, energy, movement and environment.\n"
                   << "Duck OS sound theme: startup, shutdown, notification, success, warning, error, navigation and selection.\n\n"
                   << "Format: stereo 48 kHz / 24-bit PCM WAV.\n"
                   << "See game_audio_manifest.json for provenance and measured output metadata.\n"
                   << "Original deterministic procedural synthesis; not a final shipping mix/master approval.\n";
            if (!readme) {
                result.error = "Could not write pack readme.";
                cleanup();
                return result;
            }
        }

        result.manifest_path = staging_directory / "game_audio_manifest.json";
        {
            std::ofstream manifest(result.manifest_path, std::ios::binary | std::ios::trunc);
            if (!manifest) {
                result.error = "Cannot create game audio manifest.";
                cleanup();
                return result;
            }
            manifest << "{\n"
                     << "  \"schema\": \"ventusample.game-audio-pack.v1\",\n"
                     << "  \"project\": \"" << jsonEscape(settings.project_name) << "\",\n"
                     << "  \"generator\": \"VentuSample native offline C++20 synthesis\",\n"
                     << "  \"provenance\": \"original procedural synthesis; no external samples or model-generated source audio\",\n"
                     << "  \"seed\": " << settings.seed << ",\n"
                     << "  \"music\": {\"title\": \"Apex of Dusk\", \"bpm\": " << settings.bpm
                     << ", \"sections\": [\"intro\", \"build\", \"main_theme\", \"bridge\", \"finale\", \"outro\"], \"bars_per_section\": "
                     << settings.bars_per_section << ", \"total_bars\": " << settings.bars_per_section * 8
                     << ", \"duration_seconds\": " << std::fixed << std::setprecision(3) << duration << "},\n"
                     << "  \"audio_format\": {\"container\": \"WAV\", \"encoding\": \"PCM signed 24-bit\", \"sample_rate_hz\": "
                     << settings.sample_rate << ", \"channels\": 2},\n"
                     << "  \"assets\": [\n";
            for (std::size_t i = 0; i < result.assets.size(); ++i) {
                const auto& asset = result.assets[i];
                manifest << "    {\"category\": \"" << jsonEscape(asset.category)
                         << "\", \"file\": \"" << jsonEscape(asset.category + "/" + asset.file)
                         << "\", \"duration_seconds\": " << std::setprecision(4) << asset.duration_seconds
                         << ", \"peak\": " << std::setprecision(6) << asset.peak
                         << ", \"rms\": " << asset.rms
                         << ", \"loopable\": " << (asset.loopable ? "true" : "false") << "}"
                         << (i + 1u == result.assets.size() ? "\n" : ",\n");
            }
            manifest << "  ],\n"
                     << "  \"quality_boundary\": \"Procedural starter content for integration and iteration; final shipping mix, game-context tuning, loudness targets and platform compliance require project-specific audio direction and review.\",\n"
                     << "  \"os_boundary\": \"Duck OS entries are standalone sound-theme WAV files only; this pack does not alter operating-system settings or device state.\"\n"
                     << "}\n";
            manifest.flush();
            if (!manifest) {
                result.error = "Could not complete game audio manifest.";
                cleanup();
                return result;
            }
        }

        const auto staged_manifest = result.manifest_path;
        std::filesystem::rename(staging_directory, final_directory, ec);
        if (ec) {
            result.error = "Cannot publish completed pack directory: " + ec.message();
            cleanup();
            return result;
        }
        result.pack_directory = final_directory;
        result.manifest_path = final_directory / staged_manifest.filename();
        result.success = true;
    } catch (const std::bad_alloc&) {
        result.error = "Not enough memory to render this pack.";
        cleanup();
    } catch (const std::filesystem::filesystem_error& exception) {
        result.error = std::string("Filesystem error: ") + exception.what();
        cleanup();
    }
    return result;
}

} // namespace ventu::game_audio
