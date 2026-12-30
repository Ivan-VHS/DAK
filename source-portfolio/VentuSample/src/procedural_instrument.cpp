#include "procedural_instrument.hpp"

#include "generator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <locale>
#include <sstream>
#include <unordered_map>
#include <utility>

namespace ventu {
namespace {

constexpr std::uintmax_t kMaximumRecipeBytes = 4096u;
constexpr std::size_t kMaximumLineLength = 160u;
constexpr double kPi = 3.14159265358979323846;
constexpr std::array<const char*, 19> kKnownFields{
    "id", "name", "family", "partials", "inharmonicity", "spectral_tilt",
    "attack_ms", "decay_ms", "sustain", "release_ms", "transient", "noise",
    "body", "breath", "vibrato_cents", "vibrato_hz", "drift_cents",
    "detune_cents", "stereo_spread"
};

double randomUnit(std::mt19937& random) {
    return static_cast<double>(random()) / 4294967296.0;
}

double randomRange(std::mt19937& random, double minimum, double maximum) {
    return minimum + (maximum - minimum) * randomUnit(random);
}

bool parseInteger(const std::unordered_map<std::string, std::string>& fields,
                  const char* name, int& result, std::string& error) {
    const auto found = fields.find(name);
    if (found == fields.end()) {
        error = std::string("Missing required field: ") + name;
        return false;
    }

    std::istringstream input(found->second);
    input.imbue(std::locale::classic());
    int value = 0;
    input >> value;
    if (!input || !input.eof()) {
        error = std::string("Invalid integer field: ") + name;
        return false;
    }
    result = value;
    return true;
}

bool parseDecimal(const std::unordered_map<std::string, std::string>& fields,
                  const char* name, double& result, std::string& error) {
    const auto found = fields.find(name);
    if (found == fields.end()) {
        error = std::string("Missing required field: ") + name;
        return false;
    }

    std::istringstream input(found->second);
    input.imbue(std::locale::classic());
    double value = 0.0;
    input >> value;
    if (!input || !input.eof() || !std::isfinite(value)) {
        error = std::string("Invalid finite decimal field: ") + name;
        return false;
    }
    result = value;
    return true;
}

bool safeId(const std::string& value) {
    if (value.size() < 3u || value.size() > 64u || value.front() == '-' || value.back() == '-')
        return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char character) {
        return (character >= 'a' && character <= 'z')
            || (character >= '0' && character <= '9') || character == '-';
    });
}

bool safeLabel(const std::string& value) {
    if (value.empty() || value.size() > 64u)
        return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char character) {
        return (character >= 'a' && character <= 'z')
            || (character >= 'A' && character <= 'Z')
            || (character >= '0' && character <= '9')
            || character == ' ' || character == '-' || character == '\'';
    });
}

bool supportedFamily(const std::string& value) {
    static const std::array<const char*, 10> families{
        "keyboard", "bell", "pluck", "bowed", "brass",
        "voice", "organ", "mallet", "bass", "hybrid"
    };
    return std::any_of(families.begin(), families.end(), [&](const char* family) {
        return value == family;
    });
}

double envelopeAt(double time, double attackSeconds, double decaySeconds, double sustain) {
    const double attack = 1.0 - std::exp(-time / attackSeconds);
    const double decay = sustain + (1.0 - sustain) * std::exp(-time / decaySeconds);
    return attack * decay;
}

void addStereo(AudioBuffer& audio, std::size_t frame, double sample, double pan) {
    if (frame >= audio.frames() || audio.channels != 2)
        return;
    const double boundedPan = std::clamp(pan, -1.0, 1.0);
    const double left = std::sqrt((1.0 - boundedPan) * 0.5);
    const double right = std::sqrt((1.0 + boundedPan) * 0.5);
    const std::size_t base = frame * 2u;
    audio.samples[base] += static_cast<float>(sample * left);
    audio.samples[base + 1u] += static_cast<float>(sample * right);
}

} // namespace

bool validateProceduralInstrument(const ProceduralInstrument& value, std::string& error) {
    error.clear();
    const auto bounded = [](double number, double minimum, double maximum) {
        return std::isfinite(number) && number >= minimum && number <= maximum;
    };

    if (!safeId(value.id)) { error = "Instrument id must be a 3–64 character lowercase slug."; return false; }
    if (!safeLabel(value.name)) { error = "Instrument name must contain 1–64 safe visible characters."; return false; }
    if (!supportedFamily(value.family)) { error = "Instrument family is not supported by VTI v1."; return false; }
    if (value.partials < 4 || value.partials > 24) { error = "Partial count must be between 4 and 24."; return false; }
    if (!bounded(value.inharmonicity, 0.0, 0.03)) { error = "Inharmonicity must be between 0 and 0.03."; return false; }
    if (!bounded(value.spectralTilt, 0.2, 2.2)) { error = "Spectral tilt must be between 0.2 and 2.2."; return false; }
    if (!bounded(value.attackMs, 0.2, 300.0)) { error = "Attack must be between 0.2 and 300 ms."; return false; }
    if (!bounded(value.decayMs, 20.0, 8000.0)) { error = "Decay must be between 20 and 8000 ms."; return false; }
    if (!bounded(value.sustain, 0.0, 1.0)) { error = "Sustain must be between 0 and 1."; return false; }
    if (!bounded(value.releaseMs, 10.0, 8000.0)) { error = "Release must be between 10 and 8000 ms."; return false; }
    if (!bounded(value.transient, 0.0, 0.9)) { error = "Transient amount must be between 0 and 0.9."; return false; }
    if (!bounded(value.noise, 0.0, 0.3)) { error = "Noise amount must be between 0 and 0.3."; return false; }
    if (!bounded(value.body, 0.0, 1.0)) { error = "Body amount must be between 0 and 1."; return false; }
    if (!bounded(value.breath, 0.0, 0.3)) { error = "Breath amount must be between 0 and 0.3."; return false; }
    if (!bounded(value.vibratoCents, 0.0, 40.0)) { error = "Vibrato depth must be between 0 and 40 cents."; return false; }
    if (!bounded(value.vibratoHz, 0.1, 12.0)) { error = "Vibrato rate must be between 0.1 and 12 Hz."; return false; }
    if (!bounded(value.driftCents, 0.0, 18.0)) { error = "Pitch drift must be between 0 and 18 cents."; return false; }
    if (!bounded(value.detuneCents, 0.0, 24.0)) { error = "Voice detune must be between 0 and 24 cents."; return false; }
    if (!bounded(value.stereoSpread, 0.0, 1.0)) { error = "Stereo spread must be between 0 and 1."; return false; }
    return true;
}

bool loadProceduralInstrument(const std::filesystem::path& path,
                              ProceduralInstrument& instrument,
                              std::string& error) {
    error.clear();
    std::error_code fileError;
    const std::uintmax_t fileBytes = std::filesystem::file_size(path, fileError);
    if (fileError || fileBytes < 64u || fileBytes > kMaximumRecipeBytes) {
        error = "VTI recipe is missing, too small or larger than 4096 bytes.";
        return false;
    }

    std::ifstream file(path, std::ios::binary);
    if (!file) {
        error = "Could not open VTI recipe.";
        return false;
    }

    std::string line;
    if (!std::getline(file, line)) {
        error = "VTI recipe is empty.";
        return false;
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line != "VENTU_INSTRUMENT_V1") {
        error = "Unsupported VTI header; expected VENTU_INSTRUMENT_V1.";
        return false;
    }

    std::unordered_map<std::string, std::string> fields;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.size() > kMaximumLineLength) {
            error = "VTI recipe contains an empty or overlong field line.";
            return false;
        }
        if (!std::all_of(line.begin(), line.end(), [](unsigned char c) {
            return c >= 0x20u && c <= 0x7Eu;
        })) {
            error = "VTI recipe must contain printable ASCII only.";
            return false;
        }

        const std::size_t separator = line.find('=');
        if (separator == std::string::npos || separator == 0u || separator + 1u >= line.size()) {
            error = "VTI field must use key=value syntax.";
            return false;
        }
        const std::string key = line.substr(0u, separator);
        const std::string value = line.substr(separator + 1u);
        if (std::find_if(kKnownFields.begin(), kKnownFields.end(), [&](const char* item) {
                return key == item;
            }) == kKnownFields.end()) {
            error = "Unknown VTI field: " + key;
            return false;
        }
        if (!fields.emplace(key, value).second) {
            error = "Duplicate VTI field: " + key;
            return false;
        }
    }

    if (file.bad() || fields.size() != kKnownFields.size()) {
        error = "VTI recipe is truncated or has an invalid field count.";
        return false;
    }

    ProceduralInstrument candidate;
    const auto readText = [&](const char* key, std::string& target) {
        const auto found = fields.find(key);
        if (found == fields.end()) {
            error = std::string("Missing required field: ") + key;
            return false;
        }
        target = found->second;
        return true;
    };

    if (!readText("id", candidate.id) || !readText("name", candidate.name)
        || !readText("family", candidate.family)
        || !parseInteger(fields, "partials", candidate.partials, error)
        || !parseDecimal(fields, "inharmonicity", candidate.inharmonicity, error)
        || !parseDecimal(fields, "spectral_tilt", candidate.spectralTilt, error)
        || !parseDecimal(fields, "attack_ms", candidate.attackMs, error)
        || !parseDecimal(fields, "decay_ms", candidate.decayMs, error)
        || !parseDecimal(fields, "sustain", candidate.sustain, error)
        || !parseDecimal(fields, "release_ms", candidate.releaseMs, error)
        || !parseDecimal(fields, "transient", candidate.transient, error)
        || !parseDecimal(fields, "noise", candidate.noise, error)
        || !parseDecimal(fields, "body", candidate.body, error)
        || !parseDecimal(fields, "breath", candidate.breath, error)
        || !parseDecimal(fields, "vibrato_cents", candidate.vibratoCents, error)
        || !parseDecimal(fields, "vibrato_hz", candidate.vibratoHz, error)
        || !parseDecimal(fields, "drift_cents", candidate.driftCents, error)
        || !parseDecimal(fields, "detune_cents", candidate.detuneCents, error)
        || !parseDecimal(fields, "stereo_spread", candidate.stereoSpread, error))
        return false;

    if (!validateProceduralInstrument(candidate, error))
        return false;

    instrument = std::move(candidate);
    return true;
}

void addProceduralTone(AudioBuffer& audio, std::size_t startFrame, double frequency,
                       double seconds, double amplitude, double pan, double width,
                       const ProceduralInstrument& instrument, std::mt19937& random) {
    if (audio.channels != 2 || audio.sampleRate < 8000 || audio.sampleRate > 192000
        || audio.samples.empty() || !std::isfinite(frequency) || frequency <= 0.0
        || !std::isfinite(seconds) || seconds <= 0.0
        || !std::isfinite(amplitude) || amplitude <= 0.0)
        return;

    std::string validationError;
    if (!validateProceduralInstrument(instrument, validationError))
        return;

    const double sampleRate = static_cast<double>(audio.sampleRate);
    const std::size_t availableFrames = audio.frames() > startFrame
        ? audio.frames() - startFrame : 0u;
    const std::size_t noteFrames = static_cast<std::size_t>(std::min(
        static_cast<double>(availableFrames), std::ceil(seconds * sampleRate)));
    if (noteFrames == 0u)
        return;

    std::array<double, 28> phases{};
    const double voiceDetune = randomRange(random, -instrument.detuneCents, instrument.detuneCents);
    const double vibratoPhase = randomRange(random, 0.0, 2.0 * kPi);
    const double driftPhase = randomRange(random, 0.0, 2.0 * kPi);
    const double stereoPhase = randomRange(random, 0.0, 2.0 * kPi);
    const double transientColor = randomRange(random, 0.7, 1.3);
    const double attackSeconds = std::max(0.0002, instrument.attackMs / 1000.0);
    const double decaySeconds = std::max(0.02, instrument.decayMs / 1000.0);
    const double releaseSeconds = std::max(0.01, instrument.releaseMs / 1000.0);
    const double gateSeconds = std::max(0.0, seconds - std::min(releaseSeconds, seconds * 0.45));
    const double gateEnvelope = envelopeAt(gateSeconds, attackSeconds, decaySeconds, instrument.sustain);

    std::array<double, 25> weights{};
    double weightSum = 0.0;
    for (int partial = 1; partial <= instrument.partials; ++partial) {
        const double weight = std::pow(static_cast<double>(partial), -instrument.spectralTilt);
        weights[static_cast<std::size_t>(partial)] = weight;
        weightSum += weight;
    }
    if (weightSum <= std::numeric_limits<double>::epsilon())
        return;

    double previousNoise = 0.0;
    const std::array<double, 3> bodyRatios{1.4142, 2.37, 3.91};
    const std::array<double, 3> bodyLevels{0.19, 0.115, 0.065};

    for (std::size_t frame = 0; frame < noteFrames; ++frame) {
        const double time = static_cast<double>(frame) / sampleRate;
        const double envelope = time <= gateSeconds
            ? envelopeAt(time, attackSeconds, decaySeconds, instrument.sustain)
            : gateEnvelope * std::exp(-(time - gateSeconds) / releaseSeconds);
        const double vibratoFade = std::min(1.0, time / 0.24);
        const double vibrato = instrument.vibratoCents * vibratoFade
            * std::sin(2.0 * kPi * instrument.vibratoHz * time + vibratoPhase);
        const double drift = instrument.driftCents
            * std::sin(2.0 * kPi * 0.31 * time + driftPhase);
        const double pitch = frequency * std::exp2((voiceDetune + vibrato + drift) / 1200.0);

        double tonal = 0.0;
        for (int partial = 1; partial <= instrument.partials; ++partial) {
            const std::size_t slot = static_cast<std::size_t>(partial);
            const double order = static_cast<double>(partial);
            const double ratio = order * std::sqrt(1.0 + instrument.inharmonicity * order * order);
            const double partialHz = pitch * ratio;
            if (partialHz >= sampleRate * 0.49)
                continue;

            phases[slot] += 2.0 * kPi * partialHz / sampleRate;
            const double upperDamping = std::exp(-time * (0.14 + order * 0.105));
            const double slightMotion = 1.0 + 0.018 * std::sin(time * 2.0 * kPi * (0.13 + order * 0.017) + vibratoPhase * order);
            tonal += weights[slot] * upperDamping * slightMotion * std::sin(phases[slot]);
        }

        double bodyTone = 0.0;
        for (std::size_t mode = 0; mode < bodyRatios.size(); ++mode) {
            const double modeFrequency = pitch * bodyRatios[mode];
            if (modeFrequency >= sampleRate * 0.49)
                continue;
            const std::size_t slot = 25u + mode;
            phases[slot] += 2.0 * kPi * modeFrequency / sampleRate;
            const double damping = std::exp(-time * (1.3 + static_cast<double>(mode) * 1.1));
            bodyTone += bodyLevels[mode] * damping * std::sin(phases[slot] + 0.13 * static_cast<double>(mode));
        }

        const double whiteNoise = randomRange(random, -1.0, 1.0);
        const double exciterNoise = (whiteNoise - previousNoise * 0.84)
            * instrument.noise * instrument.transient * transientColor
            * std::exp(-time * 155.0);
        const double breathNoise = whiteNoise * instrument.breath
            * (0.5 + 0.5 * std::sin(2.0 * kPi * (2.0 + instrument.vibratoHz * 0.23) * time))
            * (0.25 + 0.75 * envelope);
        previousNoise = whiteNoise;

        const double body = bodyTone * instrument.body;
        const double transient = exciterNoise + whiteNoise * instrument.transient
            * 0.018 * std::exp(-time * 72.0);
        const double normalizedTone = (tonal / weightSum) + body + transient + breathNoise;
        const double shaped = std::tanh(normalizedTone * (1.0 + instrument.noise * 1.7))
            * envelope * amplitude;
        const double movingPan = std::sin(2.0 * kPi * 0.17 * time + stereoPhase)
            * instrument.stereoSpread * 0.14;
        const double finalPan = std::clamp(pan + movingPan, -1.0, 1.0);
        addStereo(audio, startFrame + frame, shaped, finalPan * std::clamp(width, 0.0, 1.0));
    }
}

} // namespace ventu
