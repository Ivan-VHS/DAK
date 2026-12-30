#include "generator.hpp"
#include "poly_blep_oscillator.hpp"
#include "audio_loudness.hpp"
#include "mastering.hpp"
#include "living_audio_enhancer.hpp"
#include "living_instrument_forge.hpp"
#include "procedural_instrument.hpp"
#include "stochastic_router.hpp"
#include "audio_telemetry.hpp"
#include "genre_contract.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <limits>
#include <random>
#include <optional>
#include <sstream>
#include <system_error>

namespace ventu {

std::uint32_t deriveSeed(std::uint32_t masterSeed, int variation, SeedDomain domain) noexcept {
    std::uint32_t value = masterSeed
        ^ ((static_cast<std::uint32_t>(variation) + 1u) * 0x9E3779B9u)
        ^ static_cast<std::uint32_t>(domain);
    value += 0x9E3779B9u;
    value = (value ^ (value >> 16u)) * 0x85EBCA6Bu;
    value = (value ^ (value >> 13u)) * 0xC2B2AE35u;
    return value ^ (value >> 16u);
}

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kCeiling = 0.96605087899; // -0.3 dBFS sample-peak ceiling
constexpr std::uint64_t kMaxSourceBytes = 128ull * 1024ull * 1024ull;
constexpr std::size_t kMaxSourceFrames = 20u * 1000u * 1000u;

struct StyleProfile {
    std::array<int, 6> kicks;
    int kickCount;
    int snareA;
    int snareB;
    bool halfTime;
    double hatProbability;
    double toneDecay;
    double bassWeight;
    double kickWeight{1.0};
    double snareWeight{1.0};
    double hatWeight{1.0};
};

StyleProfile profile(Style style) {
    switch (style) {
    case Style::BoomBap:       return {{{0, 6, 8, 14, 0, 0}}, 4, 4, 12, false, 0.48, 0.85, 0.72};
    case Style::EastCoast:     return {{{0, 5, 8, 11, 14, 0}}, 5, 4, 12, false, 0.52, 0.78, 0.76};
    case Style::HarlemDipTrap: return {{{0, 6, 10, 14, 0, 0}}, 4, 4, 12, false, 0.58, 0.92, 0.82};
    case Style::GUnit:         return {{{0, 7, 8, 14, 0, 0}}, 4, 4, 12, false, 0.43, 0.72, 0.90};
    case Style::ModernTrap:    return {{{0, 7, 10, 14, 0, 0}}, 4, 8, -1, true, 0.72, 0.52, 1.00};
    case Style::AtlantaTrap:   return {{{0, 6, 10, 12, 14, 0}}, 5, 8, -1, true, 0.78, 0.48, 1.00};
    case Style::UKDrill:        return {{{0, 3, 7, 10, 14, 0}}, 5, 8, -1, true, 0.66, 0.56, 1.00};
    case Style::UKGrime:        return {{{0, 4, 7, 11, 14, 0}}, 5, 4, 12, false, 0.68, 0.55, 0.90};
    case Style::Memphis:       return {{{0, 5, 8, 13, 0, 0}}, 4, 8, -1, true, 0.74, 0.44, 1.00};
    case Style::JazzRap:       return {{{0, 7, 10, 14, 0, 0}}, 4, 4, 12, false, 0.45, 1.15, 0.65};
    case Style::Gfunk:         return {{{0, 6, 8, 12, 14, 0}}, 5, 4, 12, false, 0.50, 1.00, 0.82};
    case Style::BoomTrap:      return {{{0, 6, 8, 10, 14, 0}}, 5, 4, 12, false, 0.65, 0.74, 0.96};
    case Style::CrippleTrill:  return {{{0, 3, 8, 11, 14, 0}}, 5, 4, 12, false, 0.70, 0.62, 0.95};
    case Style::BillionaireGoldenEra:
        return {{{0, 6, 8, 14, 0, 0}}, 4, 4, 12, false, 0.34, 0.90, 0.95,
                1.10, 1.12, 0.78};
    }
    return {{{0, 5, 8, 14, 0, 0}}, 4, 4, 12, false, 0.52, 0.8, 0.8};
}

std::vector<int> scaleIntervals(Scale scale) {
    switch (scale) {
    case Scale::NaturalMinor: return {0, 2, 3, 5, 7, 8, 10};
    case Scale::HarmonicMinor: return {0, 2, 3, 5, 7, 8, 11};
    case Scale::Dorian: return {0, 2, 3, 5, 7, 9, 10};
    case Scale::Phrygian: return {0, 1, 3, 5, 7, 8, 10};
    case Scale::Major: return {0, 2, 4, 5, 7, 9, 11};
    case Scale::MinorPentatonic: return {0, 3, 5, 7, 10};
    }
    return {0, 2, 3, 5, 7, 8, 10};
}

double midiHz(int midi) { return 440.0 * std::pow(2.0, (static_cast<double>(midi) - 69.0) / 12.0); }
double uniform(std::mt19937& rng, double lo, double hi) {
    constexpr double scale = 1.0 / 4294967296.0;
    return lo + (hi - lo) * (static_cast<double>(rng()) * scale);
}
int choose(std::mt19937& rng, int lo, int hi) {
    if (hi <= lo) return lo;
    const auto range = static_cast<std::uint32_t>(hi - lo) + 1u;
    const std::uint32_t threshold = (std::uint32_t{0} - range) % range;
    std::uint32_t value = 0u;
    do {
        value = rng();
    } while (value < threshold);
    return lo + static_cast<int>(value % range);
}

void addMidiNote(AudioBuffer& audio, std::size_t frame, double seconds,
                  int note, int velocity, int channel) {
    if (frame >= audio.frames() || !std::isfinite(seconds) || seconds <= 0.0 ||
        note < 0 || note > 127 || velocity < 1 || velocity > 127 ||
        channel < 0 || channel > 15) {
        return;
    }
    const double requestedFrames = std::max(1.0, std::round(seconds * audio.sampleRate));
    const auto availableFrames = audio.frames() - frame;
    const auto duration = static_cast<std::size_t>(std::min(
        requestedFrames, static_cast<double>(availableFrames)));
    if (duration == 0u) return;
    audio.midiNotes.push_back({
        frame, duration, static_cast<std::uint8_t>(note),
        static_cast<std::uint8_t>(velocity), static_cast<std::uint8_t>(channel)
    });
}

void addStereo(AudioBuffer& audio, std::size_t frame, double value, double pan, double width) {
    if (frame >= audio.frames()) return;
    pan = std::clamp(pan * width, -1.0, 1.0);
    const double left = std::sqrt((1.0 - pan) * 0.5);
    const double right = std::sqrt((1.0 + pan) * 0.5);
    const auto base = frame * 2;
    audio.samples[base] += static_cast<float>(value * left);
    audio.samples[base + 1] += static_cast<float>(value * right);
}

void addKick(AudioBuffer& audio, std::size_t start, double amp, std::mt19937& rng, double width) {
    const int rate = audio.sampleRate;
    const auto length = static_cast<std::size_t>(rate * 0.48);
    double phase = 0.0;
    const double click = uniform(rng, 0.03, 0.12);
    for (std::size_t i = 0; i < length && start + i < audio.frames(); ++i) {
        const double t = static_cast<double>(i) / rate;
        const double frequency = 43.0 + 105.0 * std::exp(-t * 24.0);
        phase += 2.0 * kPi * frequency / rate;
        const double body = std::sin(phase) * std::exp(-t * 7.8);
        const double transient = (i < static_cast<std::size_t>(rate * 0.008))
            ? click * std::exp(-t * 520.0) * uniform(rng, -1.0, 1.0) : 0.0;
        addStereo(audio, start + i, std::tanh((body + transient) * 1.55) * amp, 0.0, width);
    }
}

void addSnare(AudioBuffer& audio, std::size_t start, double amp, std::mt19937& rng, double pan, double width) {
    const int rate = audio.sampleRate;
    const auto length = static_cast<std::size_t>(rate * 0.32);
    double previous = 0.0;
    double phase = 0.0;
    for (std::size_t i = 0; i < length && start + i < audio.frames(); ++i) {
        const double t = static_cast<double>(i) / rate;
        const double noise = uniform(rng, -1.0, 1.0);
        const double high = noise - previous * 0.86;
        previous = noise;
        phase += 2.0 * kPi * (178.0 + 14.0 * std::exp(-t * 22.0)) / rate;
        const double body = std::sin(phase) * std::exp(-t * 19.0) * 0.34;
        const double snap = high * std::exp(-t * 15.0) * 0.68;
        addStereo(audio, start + i, std::tanh((body + snap) * 1.15) * amp, pan, width);
    }
}

void addHat(AudioBuffer& audio, std::size_t start, double amp, std::mt19937& rng, double pan, double width, double decay = 0.055) {
    const int rate = audio.sampleRate;
    const auto length = static_cast<std::size_t>(rate * decay);
    double previous = 0.0;
    for (std::size_t i = 0; i < length && start + i < audio.frames(); ++i) {
        const double t = static_cast<double>(i) / rate;
        const double noise = uniform(rng, -1.0, 1.0);
        const double high = noise - previous * 0.94;
        previous = noise;
        const double metal = 0.12 * std::sin(2.0 * kPi * 6240.0 * t)
                           + 0.08 * std::sin(2.0 * kPi * 9130.0 * t);
        const double env = std::exp(-t * (decay < 0.03 ? 90.0 : 48.0));
        addStereo(audio, start + i, (high * 0.55 + metal) * env * amp, pan, width);
    }
}

void addPerc(AudioBuffer& audio, std::size_t start, double amp, std::mt19937& pitchRng,
            std::mt19937& noiseRng, double pan, double width) {
    const int rate = audio.sampleRate;
    const auto length = static_cast<std::size_t>(rate * 0.19);
    const double f = uniform(pitchRng, 620.0, 1450.0);
    for (std::size_t i = 0; i < length && start + i < audio.frames(); ++i) {
        const double t = static_cast<double>(i) / rate;
        const double tone = std::sin(2.0 * kPi * f * t) * std::exp(-t * 27.0);
        const double tick = (i < static_cast<std::size_t>(rate * 0.003)) ? uniform(noiseRng, -0.3, 0.3) : 0.0;
        addStereo(audio, start + i, (tone + tick) * amp, pan, width);
    }
}

double releaseFade(std::size_t frame, std::size_t length,
                  std::size_t fadeSamples) noexcept {
    if (length <= 1u || fadeSamples == 0u) return 1.0;
    fadeSamples = std::min(fadeSamples, length);
    const std::size_t fadeStart = length - fadeSamples;
    if (frame < fadeStart) return 1.0;
    if (fadeSamples <= 1u) return 0.0;
    const double position = static_cast<double>(length - 1u - frame) /
                            static_cast<double>(fadeSamples - 1u);
    const double x = std::clamp(position, 0.0, 1.0);
    return x * x * (3.0 - 2.0 * x);
}

double safeSinePartial(double phase, double fundamentalHz, double ratio,
                       double sampleRate, double amplitude) noexcept {
    return fundamentalHz * ratio >= sampleRate * 0.48
        ? 0.0 : amplitude * std::sin(phase * ratio);
}

LivingInstrumentPatch makeLivingPatch(Timbre timbre, std::uint32_t seed,
                                      double grit, double stereoWidth) noexcept {
    LivingInstrumentModel model = LivingInstrumentModel::PluckedString;
    switch (timbre) {
    case Timbre::Keys:       model = LivingInstrumentModel::ModalMetal; break;
    case Timbre::Bell:       model = LivingInstrumentModel::ModalMetal; break;
    case Timbre::Pluck:      model = LivingInstrumentModel::PluckedString; break;
    case Timbre::Organ:      model = LivingInstrumentModel::Breath; break;
    case Timbre::Brass:      model = LivingInstrumentModel::Brass; break;
    case Timbre::Strings:    model = LivingInstrumentModel::BowedString; break;
    case Timbre::Procedural: model = LivingInstrumentModel::Reed; break;
    }
    auto patch = forgeLivingInstrument(model, seed);
    patch.brightness = std::clamp(patch.brightness + grit * 0.10, 0.0, 1.0);
    patch.damping = std::clamp(patch.damping - grit * 0.08, 0.0, 1.0);
    patch.stereoSpreadCents = std::clamp(
        patch.stereoSpreadCents + stereoWidth * 3.0, 0.0, 20.0);
    return patch;
}

void addTone(AudioBuffer& audio, std::size_t start, double frequency, double seconds,
             double amp, Timbre timbre, double pan, double width, double grit,
             std::mt19937& noiseRng, const LivingInstrumentPatch* sharedPatch = nullptr) {
    if (start >= audio.frames() || !std::isfinite(frequency) || frequency <= 0.0 ||
        !std::isfinite(seconds) || seconds <= 0.0 || !std::isfinite(amp) || amp <= 0.0) return;

    const int rate = audio.sampleRate;
    if (audio.channels != 2 || rate < 8000 || rate > 192000 ||
        start >= audio.frames()) return;

    if (sharedPatch != nullptr) {
        const auto requestedDuration = static_cast<std::size_t>(
            std::max(0.02, seconds) * static_cast<double>(rate));
        const auto duration = std::min(requestedDuration, audio.frames() - start);
        const auto release = static_cast<std::size_t>(
            std::ceil(sharedPatch->releaseSeconds * static_cast<double>(rate)));
        const auto renderFrames = std::min(audio.frames() - start, duration + release);
        const auto midi = static_cast<int>(std::llround(
            69.0 + 12.0 * std::log2(frequency / 440.0)));
        LivingInstrumentNote note{};
        note.startFrame = 0u;
        note.durationFrames = duration;
        note.midiNote = std::clamp(midi, 24, 108);
        note.velocity = std::clamp(static_cast<int>(std::llround(
            amp * 127.0 / 0.25)), 1, 127);
        note.pan = std::clamp(pan, -1.0, 1.0);
        note.seed = static_cast<std::uint32_t>(start) ^ sharedPatch->seed;
        LivingInstrumentBuffer rendered;
        const auto report = renderLivingInstrument(
            *sharedPatch, {note}, rate, 2, renderFrames, rendered);
        if (report && rendered.samples.size() == renderFrames * 2u) {
            for (std::size_t frame = 0u; frame < renderFrames; ++frame) {
                const auto source = frame * 2u;
                const auto destination = (start + frame) * 2u;
                audio.samples[destination] += rendered.samples[source];
                audio.samples[destination + 1u] += rendered.samples[source + 1u];
            }
            return;
        }
    }

    if (!std::isfinite(frequency) || frequency <= 0.0 ||
        !std::isfinite(seconds) || seconds <= 0.0 ||
        !std::isfinite(amp) || amp <= 0.0) return;

    const auto requestedLength = static_cast<std::size_t>(
        std::max(0.02, seconds) * static_cast<double>(rate));
    const auto length = std::min(requestedLength, audio.frames() - start);
    const auto releaseSamples = std::min(length, static_cast<std::size_t>(rate / 250));
    PolyBlepOscillator coloredOscillator(static_cast<double>(rate));
    const double attack = 0.008;

    for (std::size_t i = 0; i < length; ++i) {
        const double t = static_cast<double>(i) / rate;
        const double env = std::min(1.0, t / attack) *
                           std::exp(-t / std::max(0.04, seconds * 0.62));
        const double phase = 2.0 * kPi * frequency * t;
        const double fundamental = std::sin(phase);
        double wave = fundamental;
        switch (timbre) {
        case Timbre::Keys:    wave = 0.72 * std::sin(phase) + 0.20 * std::sin(phase * 2.01) + 0.08 * std::sin(phase * 3.98); break;
        case Timbre::Bell:    wave = 0.58 * std::sin(phase) + 0.28 * std::sin(phase * 2.76) + 0.14 * std::sin(phase * 5.41); break;
        case Timbre::Pluck:   wave = 0.72 * std::sin(phase) + 0.28 * std::sin(phase * 2.0); break;
        case Timbre::Organ:   wave = std::sin(phase) + 0.28 * std::sin(phase * 2.0) + 0.12 * std::sin(phase * 3.0); break;
        case Timbre::Brass:   wave = std::sin(phase) + 0.24 * std::sin(phase * 2.0) + 0.15 * std::sin(phase * 3.0); wave = std::tanh(wave * 0.72); break;
        case Timbre::Strings: wave = 0.7 * std::sin(phase) + 0.2 * std::sin(phase * 2.0) + 0.1 * std::sin(phase * 4.0); break;
        case Timbre::Procedural: wave = 0.0; break; // Recipe voices bypass the legacy oscillator.
        }
        const double noise = grit > 0.0
            ? uniform(noiseRng, -1.0, 1.0) * grit * 0.035 : 0.0;
        addStereo(audio, start + i,
                  (wave + noise) * env * releaseFade(i, length, releaseSamples) * amp,
                  pan, width);
    }
}

void addBass(AudioBuffer& audio, std::size_t start, double frequency, double seconds,
             double amp, double pan, double width, double glideSemitones = 0.0) {
    const int rate = audio.sampleRate;
    if (start >= audio.frames() || !std::isfinite(frequency) || frequency <= 0.0 ||
        !std::isfinite(seconds) || seconds <= 0.0) return;
    const auto requestedLength = static_cast<std::size_t>(
        std::max(0.035, seconds) * static_cast<double>(rate));
    const auto length = std::min(requestedLength, audio.frames() - start);
    const auto releaseSamples = std::min(length, static_cast<std::size_t>(rate / 250));
    double phase = 0.0;
    for (std::size_t i = 0; i < length; ++i) {
        const double t = static_cast<double>(i) / rate;
        const double slide = glideSemitones * (1.0 - std::exp(-t * 12.0));
        const double hz = frequency * std::pow(2.0, slide / 12.0);
        phase += 2.0 * kPi * hz / rate;
        const double fundamental = std::sin(phase);
        const double harmonic = safeSinePartial(phase, hz, 2.0, rate, 0.22)
                              + safeSinePartial(phase, hz, 3.0, rate, 0.10);
        const double env = std::min(1.0, t / 0.006) * std::exp(-t * 3.3);
        addStereo(audio, start + i,
                  std::tanh((fundamental + harmonic) * 1.25) * env *
                      releaseFade(i, length, releaseSamples) * amp,
                  pan, width);
    }
}

void mixSourceChops(AudioBuffer& output, const AudioBuffer& source, const Parameters& p,
                    int variation) {
    if (source.samples.empty() || source.frames() < 4u
        || (source.channels != 1 && source.channels != 2)) return;
    const std::size_t sliceCount = static_cast<std::size_t>(p.sourceChopSteps);
    if (sliceCount < 4u || source.frames() < sliceCount) return;
    const std::size_t sliceFrames = source.frames() / sliceCount;
    if (sliceFrames == 0u) return;

    const double pitchRatio = std::pow(2.0, static_cast<double>(p.sourcePitchSemitones) / 12.0);
    const double rateRatio = (static_cast<double>(source.sampleRate) / output.sampleRate) * pitchRatio;
    const double gain = static_cast<double>(p.sourceMixPercent) / 100.0 * 0.72;
    const double beatFrames = (60.0 / p.bpm) * output.sampleRate;
    const double width = static_cast<double>(p.stereoPercent) / 100.0;
    constexpr std::array<std::size_t, 4> goldenEraOrder{0u, 2u, 1u, 3u};

    // Four is the legacy quarter-note chop grid. Higher settings divide the
    // source into eighth-, sixteenth- or thirty-second-note cuts per bar.
    for (int bar = 0; bar < p.bars; ++bar) {
        const std::size_t rotation = static_cast<std::size_t>(
            (variation * 3 + bar * 2) % p.sourceChopSteps);
        for (std::size_t step = 0u; step < sliceCount; ++step) {
            const std::size_t sliceIndex = p.style == Style::BillionaireGoldenEra
                    && sliceCount == 4u
                ? goldenEraOrder[step]
                : (step + rotation) % sliceCount;
            const std::size_t sourceStart = sliceIndex * sliceFrames;
            const std::size_t sourceLength = sliceIndex + 1u == sliceCount
                ? source.frames() - sourceStart : sliceFrames;
            const double beatPosition = static_cast<double>(bar * 4)
                + static_cast<double>(step) * 4.0 / static_cast<double>(sliceCount);
            const auto outputStart = static_cast<std::size_t>(std::llround(beatPosition * beatFrames));
            const auto maxOutputFrames = static_cast<std::size_t>(
                std::max(1.0, std::round(beatFrames * 4.0 / static_cast<double>(sliceCount))));
            const auto availableOutputFrames = static_cast<std::size_t>(
                std::ceil(static_cast<double>(sourceLength) / std::max(0.01, rateRatio)));
            const std::size_t frames = std::min(maxOutputFrames, availableOutputFrames);
            const double pan = (step % 2u == 0u ? -0.12 : 0.12) * width;

            for (std::size_t frame = 0u;
                 frame < frames && outputStart + frame < output.frames(); ++frame) {
                const double sourcePosition = static_cast<double>(frame) * rateRatio;
                const auto sourceIndex = static_cast<std::size_t>(sourcePosition);
                if (sourceIndex >= sourceLength) break;
                const auto nextIndex = std::min(sourceIndex + 1u, sourceLength - 1u);
                const double fraction = sourcePosition - static_cast<double>(sourceIndex);
                const auto baseA = (sourceStart + sourceIndex) * static_cast<std::size_t>(source.channels);
                const auto baseB = (sourceStart + nextIndex) * static_cast<std::size_t>(source.channels);
                const double leftA = source.samples[baseA];
                const double leftB = source.samples[baseB];
                const double rightA = source.channels == 2 ? source.samples[baseA + 1u] : leftA;
                const double rightB = source.channels == 2 ? source.samples[baseB + 1u] : leftB;
                double left = leftA + (leftB - leftA) * fraction;
                double right = rightA + (rightB - rightA) * fraction;
                const double attack = std::min(1.0,
                    static_cast<double>(frame) / (output.sampleRate * 0.004));
                const double remaining = static_cast<double>(frames - frame)
                    / (output.sampleRate * 0.018);
                const double release = std::min(1.0, remaining);
                const double envelope = std::min(attack, release) * gain;
                const double mid = (left + right) * 0.5;
                const double side = (left - right) * 0.5 * width;
                left = mid + side;
                right = mid - side;
                const double panL = std::sqrt((1.0 - pan) * 0.5);
                const double panR = std::sqrt((1.0 + pan) * 0.5);
                const auto destination = (outputStart + frame) * 2u;
                output.samples[destination] += static_cast<float>(
                    left * envelope * panL * 1.41421356237);
                output.samples[destination + 1u] += static_cast<float>(
                    right * envelope * panR * 1.41421356237);
            }
        }
    }
}
std::filesystem::path pathFromUtf8(const std::string& value) {
    const auto* first = reinterpret_cast<const char8_t*>(value.data());
    return std::filesystem::path(std::u8string(first, first + value.size()));
}

std::uint16_t readU16(const unsigned char* p) {
    return static_cast<std::uint16_t>(p[0] | (static_cast<std::uint16_t>(p[1]) << 8u));
}
std::uint32_t readU32(const unsigned char* p) {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8u) |
           (static_cast<std::uint32_t>(p[2]) << 16u) |
           (static_cast<std::uint32_t>(p[3]) << 24u);
}

void applySamplerColor(AudioBuffer& audio, Sampler sampler, int gritPercent) {
    int bits = 16;
    int hold = 1;
    double drive = 1.0 + static_cast<double>(gritPercent) / 140.0;
    if (sampler == Sampler::MPC2500) { bits = 12; hold = 2; drive += 0.18; }
    if (sampler == Sampler::MPC3000XL) { bits = 14; hold = 1; drive += 0.10; }
    if (sampler == Sampler::MPC5000) { bits = 16; hold = 1; drive += 0.04; }
    const double levels = std::pow(2.0, bits - 1);
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        if (hold > 1 && frame % static_cast<std::size_t>(hold) == 1 && frame > 0) {
            audio.samples[frame * 2] = audio.samples[(frame - 1) * 2];
            audio.samples[frame * 2 + 1] = audio.samples[(frame - 1) * 2 + 1];
        }
        for (int channel = 0; channel < 2; ++channel) {
            auto& x = audio.samples[frame * 2 + static_cast<std::size_t>(channel)];
            const double shaped = std::tanh(static_cast<double>(x) * drive) / std::tanh(drive);
            x = static_cast<float>(std::round(shaped * levels) / levels);
        }
    }
}

void applyMaster(AudioBuffer& audio, const Parameters& p) {
    const double hpAlpha = std::exp(-2.0 * kPi * p.highPassHz / audio.sampleRate);
    const double lpAlpha = 1.0 - std::exp(-2.0 * kPi * p.lowPassHz / audio.sampleRate);
    std::array<double, 2> previousInput{0.0, 0.0};
    std::array<double, 2> previousLow{0.0, 0.0};
    double envelope = 0.0;
    const double threshold = 0.72;
    const double ratio = std::clamp(p.busCompressionRatio, 1.0, 12.0);
    const double attack = 1.0 - std::exp(-1.0 / (0.004 * audio.sampleRate));
    const double release = 1.0 - std::exp(-1.0 / (0.085 * audio.sampleRate));
    const double saturation = 1.0 + static_cast<double>(p.saturationPercent) / 45.0;

    // A single detector and gain link both channels. This keeps stereo balance
    // stable when one side contains a stronger transient than the other.
    for (std::size_t frame = 0; frame < audio.frames(); ++frame) {
        std::array<double, 2> filtered{};
        double detector = 0.0;
        for (int channel = 0; channel < 2; ++channel) {
            const auto index = static_cast<std::size_t>(channel);
            const double input = audio.samples[frame * 2 + index];
            const double high = input - hpAlpha * previousInput[index];
            previousInput[index] = input;
            previousLow[index] += lpAlpha * (high - previousLow[index]);
            filtered[index] = previousLow[index];
            detector = std::max(detector, std::abs(filtered[index]));
        }

        const double coefficient = detector > envelope ? attack : release;
        envelope += coefficient * (detector - envelope);
        double gain = 1.0;
        if (envelope > threshold) {
            gain = std::pow(threshold / envelope, 1.0 - 1.0 / ratio);
        }

        for (int channel = 0; channel < 2; ++channel) {
            const auto index = static_cast<std::size_t>(channel);
            const double compressed = filtered[index] * gain;
            const double shaped = std::tanh(compressed * saturation) / std::tanh(saturation);
            audio.samples[frame * 2 + index] = static_cast<float>(shaped);
        }
    }

    // This is a sample-peak ceiling, not an oversampled true-peak limiter.
    const auto peak = measure(audio).peak;
    if (peak > kCeiling) {
        const double gain = kCeiling / peak;
        for (auto& sample : audio.samples) sample = static_cast<float>(sample * gain);
    }
}

std::string jsonEscape(const std::string& input) {
    std::ostringstream out;
    for (unsigned char c : input) {
        switch (c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default: if (c < 0x20) out << ' '; else out << static_cast<char>(c);
        }
    }
    return out.str();
}

std::string slug(const std::string& value) {
    std::string result;
    for (unsigned char c : value) {
        if (std::isalnum(c)) result.push_back(static_cast<char>(std::tolower(c)));
        else if (c == ' ' || c == '-' || c == '_') result.push_back('_');
    }
    while (!result.empty() && result.back() == '_') result.pop_back();
    return result;
}

std::string modeLabel(Scale scale) {
    switch (scale) {
    case Scale::NaturalMinor: return "Minor";
    case Scale::HarmonicMinor: return "Harmonic Minor";
    case Scale::Dorian: return "Dorian";
    case Scale::Phrygian: return "Phrygian";
    case Scale::Major: return "Major";
    case Scale::MinorPentatonic: return "Minor Pentatonic";
    }
    return "Minor";
}

std::string modeFamily(Scale scale) {
    switch (scale) {
    case Scale::Major: return "major";
    case Scale::NaturalMinor:
    case Scale::HarmonicMinor:
    case Scale::MinorPentatonic: return "minor";
    case Scale::Dorian:
    case Scale::Phrygian: return "modal";
    }
    return "minor";
}

std::string musicalKeyLabel(int rootNote, Scale scale) {
    static constexpr std::array<const char*, 12> names{
        "C", "Csharp", "D", "Dsharp", "E", "F", "Fsharp", "G", "Gsharp", "A", "Asharp", "B"
    };
    const auto index = static_cast<std::size_t>(std::clamp(rootNote, 0, 11));
    return std::string(names[index]) + " " + modeLabel(scale);
}

std::string musicalKeyFileTag(int rootNote, Scale scale) {
    auto label = musicalKeyLabel(rootNote, scale);
    std::replace(label.begin(), label.end(), ' ', '_');
    return label;
}

void addOneShot(AudioBuffer& audio, const Parameters& p, const std::string& name,
                std::mt19937& pitchRng, std::mt19937& noiseRng) {
    if (name == "kick") addKick(audio, 0, 0.88, noiseRng, 0.0);
    else if (name == "snare") addSnare(audio, 0, 0.76, noiseRng, 0.0, 0.0);
    else if (name == "hat") addHat(audio, 0, 0.62, noiseRng, 0.0, 0.0, 0.07);
    else if (name == "clap") {
        addSnare(audio, 0, 0.54, noiseRng, 0.0, 0.0);
        addSnare(audio, static_cast<std::size_t>(audio.sampleRate * 0.012), 0.35, noiseRng, 0.0, 0.0);
    } else if (name == "rim") addPerc(audio, 0, 0.82, pitchRng, noiseRng, 0.0, 0.0);
    else if (name == "perc") {
        addPerc(audio, 0, 0.68, pitchRng, noiseRng, 0.0, 0.0);
        addHat(audio, static_cast<std::size_t>(audio.sampleRate * 0.025), 0.22, noiseRng, 0.0, 0.0, 0.025);
    } else if (name == "bass") addBass(audio, 0, midiHz(36 + p.rootNote), 0.72, 0.94, 0.0, 0.0, -2.0);
    else if (name == "pluck") addTone(audio, 0, midiHz(60 + p.rootNote), 0.82, 0.78, Timbre::Pluck, 0.0, 0.0, p.gritPercent / 100.0, noiseRng);
    else if (name == "fx") {
        addTone(audio, 0, midiHz(72 + p.rootNote), 0.7, 0.5, Timbre::Bell, 0.0, 0.0, 0.1, noiseRng);
        addHat(audio, static_cast<std::size_t>(audio.sampleRate * 0.09), 0.22, noiseRng, 0.0, 0.0, 0.23);
    }
}

void appendSeedStreams(std::ostream& output, const Parameters& p, int variation) {
    const auto masterSeed = static_cast<std::uint32_t>(p.seed);
    output << ", \"seed_streams\": {\"algorithm\": \"vhs-domain-mix32-mt19937-v1\""
           << ", \"pattern\": " << deriveSeed(masterSeed, variation, SeedDomain::Pattern)
           << ", \"pitch\": " << deriveSeed(masterSeed, variation, SeedDomain::Pitch)
           << ", \"envelope\": " << deriveSeed(masterSeed, variation, SeedDomain::Envelope)
           << ", \"noise\": " << deriveSeed(masterSeed, variation, SeedDomain::Noise)
           << ", \"modulation\": " << deriveSeed(masterSeed, variation, SeedDomain::Modulation)
           << ", \"jitter\": " << deriveSeed(masterSeed, variation, SeedDomain::Jitter)
           << ", \"instrument\": " << deriveSeed(masterSeed, variation, SeedDomain::Instrument);
    if (p.livingEnhancementEnabled) {
        output << ", \"audio_enhancement\": "
               << deriveSeed(masterSeed, variation, SeedDomain::AudioEnhancement);
    }
    output << "}";
}

} // namespace

std::string toString(Style value) {
    switch (value) {
    case Style::BoomBap: return "Boom Bap";
    case Style::EastCoast: return "East Coast";
    case Style::HarlemDipTrap: return "Harlem Dip-Trap";
    case Style::GUnit: return "G-Unit";
    case Style::ModernTrap: return "Modern Trap";
    case Style::AtlantaTrap: return "Atlanta Trap";
    case Style::UKDrill: return "UK Drill";
    case Style::UKGrime: return "UK Grime";
    case Style::Memphis: return "Memphis";
    case Style::JazzRap: return "Jazz Rap";
    case Style::Gfunk: return "G-Funk";
    case Style::BoomTrap: return "Boom Trap";
    case Style::CrippleTrill: return "Cripple Trill";
    case Style::BillionaireGoldenEra: return "Billionaire Golden Era";
    }
    return "East Coast";
}
std::string toString(Target value) {
    switch (value) {
    case Target::FullLoop: return "Full Loop";
    case Target::Melody: return "Melody";
    case Target::Drums: return "Drums";
    case Target::Bass: return "Bass";
    case Target::OneShotKit: return "One-Shot Kit";
    }
    return "Full Loop";
}
std::string toString(Scale value) {
    switch (value) {
    case Scale::NaturalMinor: return "Natural Minor";
    case Scale::HarmonicMinor: return "Harmonic Minor";
    case Scale::Dorian: return "Dorian";
    case Scale::Phrygian: return "Phrygian";
    case Scale::Major: return "Major";
    case Scale::MinorPentatonic: return "Minor Pentatonic";
    }
    return "Natural Minor";
}
std::string toString(Sampler value) {
    switch (value) {
    case Sampler::Clean: return "Clean";
    case Sampler::MPC2500: return "MPC 2500";
    case Sampler::MPC3000XL: return "MPC 3000XL";
    case Sampler::MPC5000: return "MPC 5000";
    }
    return "MPC 3000XL";
}
std::string toString(Timbre value) {
    switch (value) {
    case Timbre::Keys: return "Keys";
    case Timbre::Bell: return "Bell";
    case Timbre::Pluck: return "Pluck";
    case Timbre::Organ: return "Organ";
    case Timbre::Brass: return "Brass";
    case Timbre::Strings: return "Strings";
    case Timbre::Procedural: return "Procedural";
    }
    return "Keys";
}

std::string validate(const Parameters& p) {
    if (p.exportMidi && p.target == Target::OneShotKit)
        return "MIDI-экспорт нот доступен для лупов и отдельных музыкальных слоёв, но не для one-shot набора.";
    if (p.bpm < 60 || p.bpm > 190) return "BPM должен находиться в диапазоне 60–190.";
    if (p.rootNote < 0 || p.rootNote > 11) return "Тональность должна быть в диапазоне 0–11.";
    if (p.bars < 1 || p.bars > 16) return "Длина должна составлять 1–16 тактов.";
    if (p.variations < 1 || p.variations > 32) return "Количество вариантов должно быть в диапазоне 1–32.";
    if (p.swingPercent < 50 || p.swingPercent > 68) return "Swing должен находиться в диапазоне 50–68%.";
    if (p.densityPercent < 0 || p.densityPercent > 100 || p.gritPercent < 0 || p.gritPercent > 100 ||
        p.saturationPercent < 0 || p.saturationPercent > 100 || p.stereoPercent < 0 || p.stereoPercent > 100)
        return "Проценты плотности, зерна, сатурации и ширины должны находиться в диапазоне 0–100.";
    if (p.livingWarmthPercent < 0 || p.livingWarmthPercent > 100 ||
        p.livingTransientPunchPercent < 0 || p.livingTransientPunchPercent > 100 ||
        p.livingStereoWidthPercent < 0 || p.livingStereoWidthPercent > 100 ||
        p.livingDeHarshPercent < 0 || p.livingDeHarshPercent > 100)
        return "Параметры Living Audio Enhancement должны находиться в диапазоне 0–100%.";
    if (p.highPassHz < 20 || p.highPassHz > 300 || p.lowPassHz < 2000 || p.lowPassHz > 20000 || p.lowPassHz <= p.highPassHz || p.lowPassHz > static_cast<int>(p.sampleRate * 0.49))
        return "Проверьте фильтры: HP 20–300 Гц, LP 2–20 кГц и ниже частоты Найквиста.";
    if (p.snareOffsetMs < -30 || p.snareOffsetMs > 30) return "Смещение малого барабана должно быть в диапазоне ±30 мс.";
    if (p.sampleRate != 22050 && p.sampleRate != 44100 && p.sampleRate != 48000 && p.sampleRate != 96000)
        return "Поддерживаются частоты дискретизации 22050, 44100, 48000 и 96000 Гц.";
    if (p.sourceMixPercent < 0 || p.sourceMixPercent > 100 || p.sourcePitchSemitones < -12 || p.sourcePitchSemitones > 12)
        return "Уровень исходного сэмпла должен быть 0–100%, а транспонирование — ±12 полутонов.";
    if (p.sourceChopSteps != 4 && p.sourceChopSteps != 8
        && p.sourceChopSteps != 16 && p.sourceChopSteps != 32)
        return "Сетка исходной нарезки должна быть 4, 8, 16 или 32 среза на такт.";
    if (p.stochasticIntensityPercent < 0 || p.stochasticIntensityPercent > 100 ||
        p.stochasticTriggerMode < 0 || p.stochasticTriggerMode > 2)
        return "Параметры stochastic routing должны находиться в допустимом диапазоне.";
    if (!std::isfinite(p.targetPeakDbfs) || p.targetPeakDbfs < -36.0 || p.targetPeakDbfs > 0.0)
        return "Target peak должен находиться в диапазоне от -36 до 0 dBFS.";
    if (!std::isfinite(p.busCompressionRatio) || p.busCompressionRatio < 1.0 || p.busCompressionRatio > 12.0)
        return "Коэффициент компрессии должен находиться в диапазоне 1:1–12:1.";
    const double durationSeconds = p.target == Target::OneShotKit ? 1.35 : (60.0 / p.bpm) * 4.0 * p.bars;
    const double outputCount = static_cast<double>(p.variations) * (p.target == Target::OneShotKit ? 8.0 : 1.0);
    const double estimatedBytes = durationSeconds * p.sampleRate * 4.0 * outputCount;
    if (estimatedBytes > 512.0 * 1024.0 * 1024.0)
        return "Расчётный объём sample pack превышает лимит 512 МиБ. Уменьши длину, частоту дискретизации или число вариаций.";
    if (p.strictGenreContract) {
        if (const auto issue = validateGenreContractStrict(p); !issue.empty()) return issue;
    }
    return {};
}

AudioBuffer loadWave(const std::filesystem::path& path, std::string& error) {
    error.clear();
    AudioBuffer audio;
    std::error_code fileError;
    const auto fileBytes = std::filesystem::file_size(path, fileError);
    if (fileError || fileBytes < 44u || fileBytes > kMaxSourceBytes) {
        error = "Исходный WAV отсутствует, слишком мал или превышает лимит 128 МиБ.";
        return {};
    }
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        error = "Не удалось открыть исходный WAV: " + path.string();
        return {};
    }

    std::array<unsigned char, 12> riff{};
    file.read(reinterpret_cast<char*>(riff.data()), static_cast<std::streamsize>(riff.size()));
    if (!file || std::string(reinterpret_cast<const char*>(riff.data()), 4) != "RIFF" ||
        std::string(reinterpret_cast<const char*>(riff.data() + 8), 4) != "WAVE") {
        error = "Исходный файл не является RIFF/WAVE.";
        return {};
    }
    const std::uint64_t riffPayloadBytes = readU32(riff.data() + 4);
    if (riffPayloadBytes < 36u || riffPayloadBytes > fileBytes - 8u) {
        error = "Некорректный RIFF-размер исходного WAV.";
        return {};
    }
    const std::uint64_t riffEnd = 8u + riffPayloadBytes;

    unsigned format = 0u, channels = 0u, sampleRate = 0u;
    unsigned byteRate = 0u, bits = 0u, blockAlign = 0u;
    std::vector<unsigned char> pcm;
    bool sawFormat = false, sawData = false;

    while (true) {
        const auto position = file.tellg();
        if (position == std::streampos(-1)) {
            error = "Не удалось определить позицию WAV-блока.";
            return {};
        }
        const auto chunkPosition = static_cast<std::uint64_t>(
            static_cast<std::streamoff>(position));
        if (chunkPosition == riffEnd) break;
        if (chunkPosition > riffEnd || riffEnd - chunkPosition < 8u) {
            error = "Заголовок WAV-блока выходит за границы RIFF-контейнера.";
            return {};
        }

        std::array<unsigned char, 8> chunk{};
        file.read(reinterpret_cast<char*>(chunk.data()), static_cast<std::streamsize>(chunk.size()));
        if (!file) {
            error = "Не удалось прочитать заголовок WAV-блока.";
            return {};
        }
        const std::uint32_t chunkSize = readU32(chunk.data() + 4);
        const auto payloadPosition = static_cast<std::uint64_t>(
            static_cast<std::streamoff>(file.tellg()));
        const std::uint64_t paddedSize =
            static_cast<std::uint64_t>(chunkSize) + (chunkSize & 1u);
        if (payloadPosition > riffEnd || paddedSize > riffEnd - payloadPosition) {
            error = "Размер WAV-блока выходит за объявленные границы RIFF.";
            return {};
        }

        const std::string chunkId(reinterpret_cast<const char*>(chunk.data()), 4);
        if (chunkId == "fmt ") {
            if (sawFormat || chunkSize < 16u || chunkSize > 4096u) {
                error = "Некорректный или повторный fmt-блок WAV.";
                return {};
            }
            std::array<unsigned char, 16> fmt{};
            file.read(reinterpret_cast<char*>(fmt.data()), static_cast<std::streamsize>(fmt.size()));
            if (!file) {
                error = "Не удалось прочитать fmt-блок WAV.";
                return {};
            }
            format = readU16(fmt.data());
            channels = readU16(fmt.data() + 2u);
            sampleRate = readU32(fmt.data() + 4u);
            byteRate = readU32(fmt.data() + 8u);
            blockAlign = readU16(fmt.data() + 12u);
            bits = readU16(fmt.data() + 14u);
            sawFormat = true;
        } else if (chunkId == "data") {
            if (sawData || chunkSize == 0u) {
                error = "WAV должен содержать один непустой data-блок.";
                return {};
            }
            pcm.resize(chunkSize);
            file.read(reinterpret_cast<char*>(pcm.data()), static_cast<std::streamsize>(pcm.size()));
            if (!file) {
                error = "Не удалось прочитать PCM-данные исходного WAV.";
                return {};
            }
            sawData = true;
        }

        const std::uint64_t nextPosition = payloadPosition + paddedSize;
        file.clear();
        file.seekg(static_cast<std::streamoff>(nextPosition), std::ios::beg);
        if (!file) {
            error = "Не удалось перейти к следующему WAV-блоку.";
            return {};
        }
    }

    const bool pcm16 = format == 1u && bits == 16u;
    const bool pcm24 = format == 1u && bits == 24u;
    const bool float32 = format == 3u && bits == 32u;
    const unsigned bytesPerSample = bits / 8u;
    if (!sawFormat || !sawData || (!pcm16 && !pcm24 && !float32) ||
        (channels != 1u && channels != 2u) ||
        sampleRate < 8000u || sampleRate > 192000u || bytesPerSample == 0u ||
        blockAlign != channels * bytesPerSample ||
        byteRate != sampleRate * blockAlign || pcm.size() % blockAlign != 0u) {
        error = "Поддерживаются PCM16/PCM24 и IEEE Float32 WAV: mono/stereo, 8–192 кГц.";
        return {};
    }

    const std::size_t frames = pcm.size() / blockAlign;
    if (frames < 4u || frames > kMaxSourceFrames) {
        error = "Длительность исходного WAV должна составлять от 4 кадров до 20 млн кадров.";
        return {};
    }
    audio.sampleRate = static_cast<int>(sampleRate);
    audio.channels = static_cast<int>(channels);
    audio.samples.resize(frames * channels);

    for (std::size_t i = 0u; i < audio.samples.size(); ++i) {
        double value = 0.0;
        if (pcm16) {
            const std::uint16_t raw = readU16(pcm.data() + i * 2u);
            const std::int32_t signedSample = raw >= 0x8000u
                ? static_cast<std::int32_t>(raw) - 0x10000
                : static_cast<std::int32_t>(raw);
            value = static_cast<double>(signedSample) / 32768.0;
        } else if (pcm24) {
            const std::size_t offset = i * 3u;
            const std::uint32_t raw = static_cast<std::uint32_t>(pcm[offset]) |
                (static_cast<std::uint32_t>(pcm[offset + 1u]) << 8u) |
                (static_cast<std::uint32_t>(pcm[offset + 2u]) << 16u);
            const std::int32_t signedSample = (raw & 0x800000u) != 0u
                ? static_cast<std::int32_t>(raw) - 0x01000000
                : static_cast<std::int32_t>(raw);
            value = static_cast<double>(signedSample) / 8388608.0;
        } else {
            const std::uint32_t raw = readU32(pcm.data() + i * 4u);
            float floatSample = 0.0F;
            std::memcpy(&floatSample, &raw, sizeof(floatSample));
            if (!std::isfinite(floatSample)) {
                error = "IEEE Float WAV содержит NaN или бесконечность.";
                return {};
            }
            value = static_cast<double>(floatSample);
        }
        audio.samples[i] = static_cast<float>(value);
    }
    return audio;
}

AudioBuffer render(const Parameters& p, int variation, const std::string& oneShot, const AudioBuffer* sourceSample) {
    AudioBuffer audio;
    if (!validate(p).empty()) return audio;
    audio.sampleRate = p.sampleRate;
    const bool kitHit = !oneShot.empty();
    const double duration = kitHit ? 1.35 : (60.0 / p.bpm) * 4.0 * p.bars;
    const auto frameCount = static_cast<std::size_t>(std::max(1.0, std::ceil(duration * p.sampleRate)));
    audio.samples.assign(frameCount * 2, 0.0F);
    std::mt19937 patternRng(deriveSeed(static_cast<std::uint32_t>(p.seed), variation, SeedDomain::Pattern));
    std::mt19937 pitchRng(deriveSeed(static_cast<std::uint32_t>(p.seed), variation, SeedDomain::Pitch));
    std::mt19937 envelopeRng(deriveSeed(static_cast<std::uint32_t>(p.seed), variation, SeedDomain::Envelope));
    std::mt19937 noiseRng(deriveSeed(static_cast<std::uint32_t>(p.seed), variation, SeedDomain::Noise));
    std::mt19937 modulationRng(deriveSeed(static_cast<std::uint32_t>(p.seed), variation, SeedDomain::Modulation));
    std::mt19937 jitterRng(deriveSeed(static_cast<std::uint32_t>(p.seed), variation, SeedDomain::Jitter));
    std::mt19937 instrumentRng(deriveSeed(static_cast<std::uint32_t>(p.seed), variation, SeedDomain::Instrument));
    std::optional<ProceduralInstrument> proceduralInstrument;
    const bool rendersMelody = p.target == Target::FullLoop || p.target == Target::Melody;
    if (p.timbre == Timbre::Procedural && rendersMelody) {
        ProceduralInstrument loaded;
        std::string instrumentError;
        if (!loadProceduralInstrument(pathFromUtf8(p.proceduralInstrumentPath),
                                      loaded, instrumentError))
            return {};
        proceduralInstrument = std::move(loaded);
    }
    const double width = static_cast<double>(p.stereoPercent) / 100.0;
    const double density = static_cast<double>(p.densityPercent) / 100.0;
    const double grit = static_cast<double>(p.gritPercent) / 100.0;
    const auto instrumentPatch = makeLivingPatch(p.timbre,
        deriveSeed(static_cast<std::uint32_t>(p.seed), variation, SeedDomain::Instrument),
        grit, width);
    const auto renderTone = [&](std::size_t start, double hz, double seconds, double amp,
                                double pan, double stereoWidth, double voiceGrit) {
        if (proceduralInstrument) {
            addProceduralTone(audio, start, hz, seconds, amp, pan, stereoWidth,
                              *proceduralInstrument, instrumentRng);
        } else {
            addTone(audio, start, hz, seconds, amp, p.timbre, pan, stereoWidth,
                    voiceGrit, noiseRng, &instrumentPatch);
        }
    };
    const double stepFrames = (60.0 / p.bpm) * p.sampleRate / 4.0;

    if (kitHit) {
        addOneShot(audio, p, oneShot, pitchRng, noiseRng);
    } else {
        const auto spec = profile(p.style);
        const auto intervals = scaleIntervals(p.scale);
        const int rootMidi = 48 + p.rootNote;
        const bool drumsOn = p.target == Target::FullLoop || p.target == Target::Drums;
        const bool melodyOn = p.target == Target::FullLoop || p.target == Target::Melody;
        const bool bassOn = p.target == Target::FullLoop || p.target == Target::Bass;
        const double barFrames = stepFrames * 16.0;
        const auto swingOffsetForStep = [&p, stepFrames](int step) {
            return (step % 4) == 2
                ? stepFrames * 4.0 * static_cast<double>(p.swingPercent - 50) / 100.0
                : 0.0;
        };

        for (int bar = 0; bar < p.bars; ++bar) {
            const bool phraseTurnaround = ((bar + 1) % 4) == 0;
            for (int step = 0; step < 16; ++step) {
                double onset = bar * barFrames + step * stepFrames + swingOffsetForStep(step);
                if (p.microHumanize) onset += uniform(jitterRng, -0.002, 0.002) * p.sampleRate;
                if (onset < 0.0) onset = 0.0;
                const auto at = static_cast<std::size_t>(onset);

                const bool baseKick = std::find(spec.kicks.begin(), spec.kicks.begin() + spec.kickCount, step) != spec.kicks.begin() + spec.kickCount;
                const bool cadenceKick = phraseTurnaround && step == 15 && density >= 0.38 && p.style != Style::JazzRap;
                const bool kick = baseKick || cadenceKick;
                const bool baseSnare = step == spec.snareA || step == spec.snareB;
                const bool ghostSnare = drumsOn && phraseTurnaround && step == 10 && density >= 0.68
                    && uniform(patternRng, 0.0, 1.0) < 0.18;
                const bool snare = baseSnare || ghostSnare;

                if (drumsOn && kick) {
                    audio.eventFrames.push_back(at);
                    const double kickLevel = (cadenceKick && !baseKick)
                        ? 0.58 : 0.74 + uniform(envelopeRng, -0.08, 0.08);
                    addKick(audio, at, kickLevel * spec.kickWeight, noiseRng, width);
                }
                if (drumsOn && snare) {
                    audio.eventFrames.push_back(at);
                    const auto offset = static_cast<long long>(p.snareOffsetMs) * p.sampleRate / 1000;
                    const auto shifted = static_cast<std::size_t>(std::max<long long>(0, static_cast<long long>(at) + offset));
                    const double snareLevel = ghostSnare
                        ? 0.28 : 0.64 + uniform(envelopeRng, -0.07, 0.07);
                    addSnare(audio, shifted, snareLevel * spec.snareWeight,
                             noiseRng, uniform(modulationRng, -0.08, 0.08), width);
                }

                const bool regularHat = drumsOn && (step % 2 == 0
                    || uniform(patternRng, 0.0, 1.0) < density * spec.hatProbability);
                const bool turnaroundHat = phraseTurnaround && step >= 13 && density >= 0.40;
                if (drumsOn && (regularHat || turnaroundHat)) {
                    audio.eventFrames.push_back(at);
                    const double accent = ((step % 4 == 0) ? 0.52
                        : (turnaroundHat ? 0.27 : 0.34)) * spec.hatWeight;
                    const double decay = turnaroundHat ? 0.026 : (step % 4 == 0 ? 0.065 : 0.042);
                    addHat(audio, at, accent, noiseRng, uniform(modulationRng, -0.78, 0.78), width, decay);
                }
                if (drumsOn && step % 4 == 3 && uniform(patternRng, 0.0, 1.0) < density * 0.25) {
                    audio.eventFrames.push_back(at);
                    addPerc(audio, at, 0.22, pitchRng, noiseRng, uniform(modulationRng, -0.85, 0.85), width);
                }
                if (drumsOn && p.tripletRolls && (p.style == Style::ModernTrap || p.style == Style::AtlantaTrap || p.style == Style::UKDrill || p.style == Style::Memphis || p.style == Style::CrippleTrill) && (step == 7 || step == 15)) {
                    for (int roll = 1; roll <= 2; ++roll) {
                        const auto rollAt = at + static_cast<std::size_t>(stepFrames * roll / 3.0);
                        if (rollAt < audio.frames()) addHat(audio, rollAt, 0.22, noiseRng, uniform(modulationRng, -0.8, 0.8), width, 0.023);
                    }
                }
            }

            const auto barStart = static_cast<std::size_t>(bar * barFrames);
            const int chordDegree = intervals[static_cast<std::size_t>((bar % 4 == 2) ? 3 : (bar % 4 == 3 ? 4 : 0))];
            if (melodyOn) {
                audio.eventFrames.push_back(barStart);
                const int third = intervals[std::min<std::size_t>(2, intervals.size() - 1)];
                const int fifth = intervals[std::min<std::size_t>(4, intervals.size() - 1)];
                const int chordNotes[] = {0, third, fifth};
                const double padLength = (60.0 / p.bpm) * 1.65;
                for (int i = 0; i < 3; ++i) {
                    const int degree = (chordNotes[i] + chordDegree) % 12;
                    const int midi = rootMidi + degree + (i == 2 ? 12 : 0);
                    audio.midiNotes.push_back({barStart,
                        static_cast<std::size_t>(std::max(1.0, padLength * p.sampleRate)),
                        midi, 68, 1u, MidiPart::Melody});
                    renderTone(barStart, midiHz(midi), padLength, 0.12 + density * 0.04,
                               (i - 1) * 0.34, width, grit);
                }
                const int notesPerBar = density < 0.3 ? 2 : (density < 0.7 ? 4 : 6);
                for (int n = 0; n < notesPerBar; ++n) {
                    const int step = (n * 16 / notesPerBar) + choose(jitterRng, 0, 1);
                    const int degree = intervals[static_cast<std::size_t>(choose(pitchRng, 0, static_cast<int>(intervals.size()) - 1))];
                    const int octave = choose(pitchRng, 0, 1) * 12;
                    double noteOnset = bar * barFrames + step * stepFrames + swingOffsetForStep(step);
                    if (p.microHumanize) noteOnset += uniform(jitterRng, -0.001, 0.001) * p.sampleRate;
                    const auto noteAt = static_cast<std::size_t>(std::max(0.0, noteOnset));
                    audio.eventFrames.push_back(noteAt);
                    renderTone(noteAt, midiHz(rootMidi + degree + octave),
                               (60.0 / p.bpm) * uniform(envelopeRng, 0.12, 0.42),
                               uniform(envelopeRng, 0.12, 0.27),
                               uniform(modulationRng, -0.66, 0.66), width, grit);
                }
            }
            if (bassOn) {
                for (int step : {0, 8}) {
                    const auto bassAt = static_cast<std::size_t>(bar * barFrames + step * stepFrames);
                    audio.eventFrames.push_back(bassAt);
                    const double slide = (p.style == Style::UKDrill || p.style == Style::ModernTrap || p.style == Style::AtlantaTrap) ? uniform(modulationRng, -5.0, 7.0) : 0.0;
                    const int octave = (p.style == Style::JazzRap || p.style == Style::Gfunk) ? 1 : 0;
                    addBass(audio, bassAt, midiHz(rootMidi - 12 + octave * 12), (60.0 / p.bpm) * 1.6,
                            0.38 * spec.bassWeight, uniform(modulationRng, -0.08, 0.08), width, slide);
                }
            }
        }
        if (sourceSample && p.sourceMixPercent > 0) mixSourceChops(audio, *sourceSample, p, variation);
        if (p.vinylDust && p.gritPercent > 0) {
            const auto specks = static_cast<int>(audio.frames() / static_cast<std::size_t>(p.sampleRate / 8));
            for (int i = 0; i < specks; ++i) {
                const auto at = static_cast<std::size_t>(choose(jitterRng, 0, static_cast<int>(audio.frames() - 1)));
                addPerc(audio, at, grit * 0.025, pitchRng, noiseRng, uniform(modulationRng, -1.0, 1.0), width);
            }
        }
    }

    applySamplerColor(audio, p.sampler, p.gritPercent);
    applyMaster(audio, p);
    return audio;
}


CadenceStats analyzeCadence(const AudioBuffer& audio, int bpm, int swingPercent, double toleranceMs) {
    CadenceStats result;
    if (audio.sampleRate < 8000 || audio.sampleRate > 192000 || audio.channels != 2 ||
        audio.samples.empty() || audio.samples.size() % static_cast<std::size_t>(audio.channels) != 0 ||
        bpm < 60 || bpm > 190 || swingPercent < 50 || swingPercent > 68 ||
        !std::isfinite(toleranceMs) || toleranceMs <= 0.0 || toleranceMs > 50.0 ||
        audio.eventFrames.size() > 1000000u) {
        result.error = "Некорректные параметры аудио или сетки для анализа ритма.";
        return result;
    }
    result.valid = true;
    if (audio.eventFrames.empty()) return result;

    const double stepFrames = (60.0 / static_cast<double>(bpm)) *
                              static_cast<double>(audio.sampleRate) / 4.0;
    const double toleranceFrames = toleranceMs * static_cast<double>(audio.sampleRate) / 1000.0;
    double deviationSum = 0.0;
    result.eventCount = audio.eventFrames.size();
    for (const std::size_t frame : audio.eventFrames) {
        if (frame >= audio.frames()) {
            result.valid = false;
            result.error = "Событие выходит за границы аудиобуфера.";
            return result;
        }
        const auto nearestStep = static_cast<long long>(
            std::llround(static_cast<double>(frame) / stepFrames));
        double bestDeviation = std::numeric_limits<double>::max();
        for (long long candidate = nearestStep - 1; candidate <= nearestStep + 1; ++candidate) {
            if (candidate < 0) continue;
            const auto stepInBar = static_cast<int>(candidate % 16);
            double expectedFrame = static_cast<double>(candidate) * stepFrames;
            if ((stepInBar % 4) == 2) {
                expectedFrame += stepFrames * 4.0 *
                    static_cast<double>(swingPercent - 50) / 100.0;
            }
            bestDeviation = std::min(bestDeviation,
                std::abs(static_cast<double>(frame) - expectedFrame));
        }
        if (!std::isfinite(bestDeviation)) {
            result.valid = false;
            result.error = "Не удалось сопоставить событие с музыкальной сеткой.";
            return result;
        }
        deviationSum += bestDeviation;
        result.maxDeviationMs = std::max(
            result.maxDeviationMs,
            bestDeviation * 1000.0 / static_cast<double>(audio.sampleRate));
        if (bestDeviation <= toleranceFrames) ++result.onGridCount;
    }
    result.offGridCount = result.eventCount - result.onGridCount;
    result.meanDeviationMs = deviationSum * 1000.0 /
        (static_cast<double>(audio.sampleRate) * static_cast<double>(result.eventCount));
    result.gridAccuracyPercent = 100.0 * static_cast<double>(result.onGridCount) /
        static_cast<double>(result.eventCount);
    result.analyzed = true;
    return result;
}

AudioStats measure(const AudioBuffer& audio) {
    AudioStats stats;
    if (audio.samples.empty()) return stats;
    double sum = 0.0;
    double square = 0.0;
    for (float sample : audio.samples) {
        const double value = std::isfinite(sample) ? static_cast<double>(sample) : 0.0;
        stats.peak = std::max(stats.peak, std::abs(value));
        sum += value;
        square += value * value;
    }

    stats.interSamplePeakEstimate = stats.peak;
    if (audio.channels > 0) {
        const auto channelCount = static_cast<std::size_t>(audio.channels);
        if (audio.samples.size() % channelCount == 0u && stats.peak > 0.0) {
            const auto frameCount = audio.samples.size() / channelCount;
            constexpr int oversample = 4;
            constexpr int tapStart = -3;
            constexpr int tapCount = 8;
            constexpr int radius = 4;
            constexpr double pi = 3.14159265358979323846;
            std::array<std::array<double, tapCount>, oversample - 1> weights{};
            for (int phase = 1; phase < oversample; ++phase) {
                const double fraction = static_cast<double>(phase) / oversample;
                double weightSum = 0.0;
                for (int tap = tapStart; tap < tapStart + tapCount; ++tap) {
                    const double distance = fraction - tap;
                    const double sinc = std::abs(distance) < 1e-12
                        ? 1.0 : std::sin(pi * distance) / (pi * distance);
                    const double window = 0.42
                        + 0.5 * std::cos(pi * distance / radius)
                        + 0.08 * std::cos(2.0 * pi * distance / radius);
                    const auto weightIndex = static_cast<std::size_t>(tap - tapStart);
                    weights[static_cast<std::size_t>(phase - 1)][weightIndex] = sinc * window;
                    weightSum += sinc * window;
                }
                if (std::abs(weightSum) > 1e-12) {
                    for (double& weight : weights[static_cast<std::size_t>(phase - 1)])
                        weight /= weightSum;
                }
            }

            const double candidateFloor = stats.peak * 0.5;
            for (std::size_t frame = 0u; frame + 1u < frameCount; ++frame) {
                for (std::size_t channel = 0u; channel < channelCount; ++channel) {
                    const auto firstIndex = frame * channelCount + channel;
                    const auto secondIndex = firstIndex + channelCount;
                    const double first = std::isfinite(audio.samples[firstIndex])
                        ? std::abs(static_cast<double>(audio.samples[firstIndex])) : 0.0;
                    const double second = std::isfinite(audio.samples[secondIndex])
                        ? std::abs(static_cast<double>(audio.samples[secondIndex])) : 0.0;
                    if (std::max(first, second) < candidateFloor) continue;

                    for (int phase = 1; phase < oversample; ++phase) {
                        double interpolated = 0.0;
                        double usedWeight = 0.0;
                        const auto& phaseWeights = weights[static_cast<std::size_t>(phase - 1)];
                        for (int tap = tapStart; tap < tapStart + tapCount; ++tap) {
                            const auto sampleFrame = static_cast<std::int64_t>(frame) + tap;
                            if (sampleFrame < 0 ||
                                sampleFrame >= static_cast<std::int64_t>(frameCount)) {
                                continue;
                            }
                            const auto sampleIndex =
                                static_cast<std::size_t>(sampleFrame) * channelCount + channel;
                            const double sample = std::isfinite(audio.samples[sampleIndex])
                                ? static_cast<double>(audio.samples[sampleIndex]) : 0.0;
                            const double weight = phaseWeights[static_cast<std::size_t>(tap - tapStart)];
                            interpolated += sample * weight;
                            usedWeight += weight;
                        }
                        if (std::abs(usedWeight) > 1e-12) {
                            stats.interSamplePeakEstimate = std::max(
                                stats.interSamplePeakEstimate,
                                std::abs(interpolated / usedWeight));
                        }
                    }
                }
            }
        }
    }

    stats.rms = std::sqrt(square / static_cast<double>(audio.samples.size()));
    stats.crestDb = stats.rms > 0.0 && stats.peak > 0.0
        ? 20.0 * std::log10(stats.peak / stats.rms) : 0.0;
    if (audio.channels == 2 && audio.samples.size() % 2u == 0u) {
        const std::size_t frames = audio.samples.size() / 2u;
        if (frames != 0u) {
            double leftSum = 0.0, rightSum = 0.0;
            double leftSquare = 0.0, rightSquare = 0.0, cross = 0.0;
            for (std::size_t frame = 0u; frame < frames; ++frame) {
                const double left = std::isfinite(audio.samples[frame * 2u])
                    ? static_cast<double>(audio.samples[frame * 2u]) : 0.0;
                const double right = std::isfinite(audio.samples[frame * 2u + 1u])
                    ? static_cast<double>(audio.samples[frame * 2u + 1u]) : 0.0;
                leftSum += left;
                rightSum += right;
                leftSquare += left * left;
                rightSquare += right * right;
                cross += left * right;
            }
            const double count = static_cast<double>(frames);
            stats.leftRms = std::sqrt(leftSquare / count);
            stats.rightRms = std::sqrt(rightSquare / count);
            const double leftMean = leftSum / count;
            const double rightMean = rightSum / count;
            const double covariance = cross / count - leftMean * rightMean;
            const double leftVariance = std::max(0.0, leftSquare / count - leftMean * leftMean);
            const double rightVariance = std::max(0.0, rightSquare / count - rightMean * rightMean);
            const double denominator = std::sqrt(leftVariance * rightVariance);
            stats.stereoCorrelation = denominator > 1.0e-18
                ? std::clamp(covariance / denominator, -1.0, 1.0) : 0.0;
        }
    }
    return stats;
}

bool writeWave(const std::filesystem::path& path, const AudioBuffer& audio, std::string& error,
               const WavExportOptions& options, WavExportMetadata* metadata) {
    error.clear();
    if (audio.channels != 2 || audio.samples.size() % 2u != 0u ||
        audio.frames() == 0u || audio.sampleRate < 8000 || audio.sampleRate > 192000) {
        error = "Некорректная структура PCM-аудио.";
        return false;
    }
    if (!std::isfinite(options.targetPeakDbfs) ||
        options.targetPeakDbfs < -36.0 || options.targetPeakDbfs > 0.0) {
        error = "Target peak must be finite and between -36 and 0 dBFS.";
        return false;
    }

    unsigned formatCode = 1u;
    unsigned bitsPerSample = 16u;
    switch (options.sampleFormat) {
    case WavSampleFormat::Pcm16: bitsPerSample = 16u; break;
    case WavSampleFormat::Pcm24: bitsPerSample = 24u; break;
    case WavSampleFormat::Float32:
        formatCode = 3u;
        bitsPerSample = 32u;
        break;
    default:
        error = "Unsupported WAV sample format.";
        return false;
    }
    if (options.sampleFormat == WavSampleFormat::Float32 && options.tpdfDither) {
        error = "TPDF dither is only available for integer PCM export.";
        return false;
    }
    if (options.normalizeTruePeak && !options.normalizePeak) {
        error = "True-peak normalization requires normalizePeak to be enabled.";
        return false;
    }

    const std::uint64_t sampleCount = static_cast<std::uint64_t>(audio.samples.size());
    const std::uint64_t bytesPerSample = bitsPerSample / 8u;
    if (sampleCount > std::numeric_limits<std::uint64_t>::max() / bytesPerSample) {
        error = "WAV data size calculation overflowed.";
        return false;
    }
    const std::uint64_t dataBytes64 = sampleCount * bytesPerSample;
    const std::uint32_t factChunkBytes = formatCode == 3u ? 12u : 0u;
    const std::uint64_t riffOverhead = 36u + factChunkBytes;
    if (dataBytes64 > std::numeric_limits<std::uint32_t>::max() - riffOverhead) {
        error = "WAV exceeds the RIFF container size limit.";
        return false;
    }

    double samplePeak = 0.0;
    for (const float sample : audio.samples) {
        if (!std::isfinite(sample)) {
            error = "PCM audio contains a non-finite sample.";
            return false;
        }
        samplePeak = std::max(samplePeak, std::abs(static_cast<double>(sample)));
    }
    double normalizationPeak = samplePeak;
    if (options.normalizeTruePeak && samplePeak > 0.0)
        normalizationPeak = measure(audio).interSamplePeakEstimate;

    double gain = 1.0;
    const bool normalizationSkipped = options.normalizePeak && normalizationPeak <= 1.0e-12;
    if (options.normalizePeak && !normalizationSkipped) {
        gain = std::pow(10.0, options.targetPeakDbfs / 20.0) / normalizationPeak;
        if (!std::isfinite(gain) || gain <= 0.0) {
            error = "Peak-normalization gain is not finite.";
            return false;
        }
    }

    std::mt19937 dither(options.ditherSeed);
    const auto tpdf = [&dither, bytesPerSample]() {
        const std::uint32_t mask = bytesPerSample == 2u ? 0xFFFFu : 0xFFFFFFu;
        const double scale = 1.0 / (static_cast<double>(mask) + 1.0);
        const double first = static_cast<double>(dither() & mask);
        const double second = static_cast<double>(dither() & mask);
        return (first - second) * scale;
    };

    const auto blockAlign = static_cast<std::uint16_t>(2u * bytesPerSample);
    const auto byteRate = static_cast<std::uint32_t>(audio.sampleRate) * blockAlign;
    const auto dataBytes = static_cast<std::uint32_t>(dataBytes64);
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        error = "Could not open WAV output: " + path.string();
        return false;
    }

    const auto write16 = [&file](std::uint16_t value) {
        file.put(static_cast<char>(value & 0xFFu));
        file.put(static_cast<char>((value >> 8u) & 0xFFu));
    };
    const auto write32 = [&file](std::uint32_t value) {
        for (unsigned shift = 0u; shift < 32u; shift += 8u)
            file.put(static_cast<char>((value >> shift) & 0xFFu));
    };

    file.write("RIFF", 4);
    write32(36u + factChunkBytes + dataBytes);
    file.write("WAVEfmt ", 8);
    write32(16u);
    write16(static_cast<std::uint16_t>(formatCode));
    write16(2u);
    write32(static_cast<std::uint32_t>(audio.sampleRate));
    write32(byteRate);
    write16(blockAlign);
    write16(static_cast<std::uint16_t>(bitsPerSample));
    if (formatCode == 3u) {
        file.write("fact", 4);
        write32(4u);
        write32(static_cast<std::uint32_t>(audio.frames()));
    }
    file.write("data", 4);
    write32(dataBytes);

    for (const float sample : audio.samples) {
        const double gained = static_cast<double>(sample) * gain;
        if (!std::isfinite(gained)) {
            error = "WAV output contains a non-finite value after gain.";
            file.close();
            std::error_code cleanupError;
            std::filesystem::remove(path, cleanupError);
            return false;
        }
        if (options.sampleFormat == WavSampleFormat::Float32) {
            if (std::abs(gained) > static_cast<double>(std::numeric_limits<float>::max())) {
                error = "Float32 WAV sample exceeds the representable range.";
                file.close();
                std::error_code cleanupError;
                std::filesystem::remove(path, cleanupError);
                return false;
            }
            const float output = static_cast<float>(gained);
            std::uint32_t raw = 0u;
            std::memcpy(&raw, &output, sizeof(raw));
            write32(raw);
            continue;
        }

        const double clipped = std::clamp(gained, -1.0, 1.0);
        if (options.sampleFormat == WavSampleFormat::Pcm16) {
            const double scaled = clipped * 32767.0 + (options.tpdfDither ? tpdf() : 0.0);
            const auto quantized = static_cast<std::int32_t>(
                std::clamp(std::lrint(scaled), -32768l, 32767l));
            write16(static_cast<std::uint16_t>(static_cast<std::int16_t>(quantized)));
        } else {
            const double scaled = clipped * 8388608.0 + (options.tpdfDither ? tpdf() : 0.0);
            const auto quantized = static_cast<std::int32_t>(
                std::clamp(std::llround(scaled), -8388608ll, 8388607ll));
            const auto raw = static_cast<std::uint32_t>(quantized) & 0x00FFFFFFu;
            file.put(static_cast<char>(raw & 0xFFu));
            file.put(static_cast<char>((raw >> 8u) & 0xFFu));
            file.put(static_cast<char>((raw >> 16u) & 0xFFu));
        }
    }

    file.flush();
    if (!file.good()) {
        error = "WAV write failed: " + path.string();
        return false;
    }
    file.close();
    if (file.fail()) {
        error = "WAV finalization failed: " + path.string();
        return false;
    }
    if (metadata != nullptr) {
        metadata->normalized = options.normalizePeak && !normalizationSkipped &&
            std::abs(gain - 1.0) > 1.0e-12;
        metadata->normalizationSkipped = normalizationSkipped;
        metadata->ditherSeed = options.tpdfDither ? options.ditherSeed : 0u;
    }
    return true;
}
bool writeMidi(const std::filesystem::path& path, const AudioBuffer& audio,
               int bpm, std::string& error) {
    error.clear();
    if (audio.sampleRate < 8000 || audio.sampleRate > 192000 ||
        audio.channels != 2 || audio.samples.empty() ||
        audio.samples.size() % 2u != 0u || bpm < 60 || bpm > 190 ||
        audio.midiNotes.empty() || audio.midiNotes.size() > 500000u) {
        error = "Некорректные параметры или пустой список MIDI-событий.";
        return false;
    }

    struct Event {
        std::uint64_t tick;
        std::uint8_t status;
        std::uint8_t note;
        std::uint8_t velocity;
        unsigned order;
    };
    std::vector<Event> events;
    events.reserve(audio.midiNotes.size() * 2u);
    const long double ticksPerFrame =
        static_cast<long double>(bpm) * 480.0L /
        (60.0L * static_cast<long double>(audio.sampleRate));

    for (const auto& note : audio.midiNotes) {
        if (note.frame >= audio.frames() || note.durationFrames == 0u ||
            note.note < 0 || note.note > 127 ||
            note.velocity < 1 || note.velocity > 127 ||
            note.channel > 15u) {
            error = "MIDI-событие содержит недопустимую ноту, канал или длительность.";
            return false;
        }
        const auto endFrame = note.frame + note.durationFrames;
        if (endFrame < note.frame) {
            error = "Переполнение длительности MIDI-события.";
            return false;
        }
        const auto startTick = static_cast<std::uint64_t>(std::llround(
            static_cast<long double>(note.frame) * ticksPerFrame));
        const auto endTick = std::max(startTick + 1u, static_cast<std::uint64_t>(
            std::llround(static_cast<long double>(endFrame) * ticksPerFrame)));
        events.push_back({startTick, static_cast<std::uint8_t>(0x90u | note.channel),
                          static_cast<std::uint8_t>(note.note),
                          static_cast<std::uint8_t>(note.velocity),
                          static_cast<std::uint8_t>(1u)});
        events.push_back({endTick, static_cast<std::uint8_t>(0x80u | note.channel),
                          static_cast<std::uint8_t>(note.note),
                          static_cast<std::uint8_t>(0u),
                          static_cast<std::uint8_t>(0u)});
    }
    std::stable_sort(events.begin(), events.end(), [](const Event& left, const Event& right) {
        if (left.tick != right.tick) return left.tick < right.tick;
        if (left.order != right.order) return left.order < right.order;
        if (left.status != right.status) return left.status < right.status;
        return left.note < right.note;
    });

    std::vector<std::uint8_t> track;
    track.reserve(events.size() * 5u + 64u);
    const auto appendByte = [&track](std::uint8_t value) { track.push_back(value); };
    const auto appendVlq = [&track](std::uint32_t value) -> bool {
        if (value > 0x0FFFFFFFu) return false;
        std::uint32_t buffer = value & 0x7Fu;
        while ((value >>= 7u) != 0u) {
            buffer <<= 8u;
            buffer |= ((value & 0x7Fu) | 0x80u);
        }
        while (true) {
            track.push_back(static_cast<std::uint8_t>(buffer & 0xFFu));
            if ((buffer & 0x80u) == 0u) break;
            buffer >>= 8u;
        }
        return true;
    };

    const auto microsPerQuarter =
        static_cast<std::uint32_t>(std::llround(60000000.0 / bpm));
    appendByte(0x00u); appendByte(0xFFu); appendByte(0x51u); appendByte(0x03u);
    appendByte(static_cast<std::uint8_t>((microsPerQuarter >> 16u) & 0xFFu));
    appendByte(static_cast<std::uint8_t>((microsPerQuarter >> 8u) & 0xFFu));
    appendByte(static_cast<std::uint8_t>(microsPerQuarter & 0xFFu));
    appendByte(0x00u); appendByte(0xFFu); appendByte(0x03u);
    const std::string trackName = "VentuSample generated events";
    appendByte(static_cast<std::uint8_t>(trackName.size()));
    track.insert(track.end(), trackName.begin(), trackName.end());

    std::uint64_t previousTick = 0u;
    for (const auto& event : events) {
        if (event.tick < previousTick || event.tick - previousTick > 0x0FFFFFFFu) {
            error = "Слишком большой интервал между MIDI-событиями.";
            return false;
        }
        if (!appendVlq(static_cast<std::uint32_t>(event.tick - previousTick))) {
            error = "Не удалось закодировать временной интервал MIDI.";
            return false;
        }
        appendByte(event.status);
        appendByte(event.note);
        appendByte(event.velocity);
        previousTick = event.tick;
    }
    appendByte(0x00u); appendByte(0xFFu); appendByte(0x2Fu); appendByte(0x00u);
    if (track.size() > std::numeric_limits<std::uint32_t>::max()) {
        error = "MIDI-трек превышает допустимый размер.";
        return false;
    }

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        error = "Не удалось открыть MIDI-файл для записи: " + path.string();
        return false;
    }
    const auto write16 = [&file](std::uint16_t value) {
        file.put(static_cast<char>((value >> 8u) & 0xFFu));
        file.put(static_cast<char>(value & 0xFFu));
    };
    const auto write32 = [&file](std::uint32_t value) {
        file.put(static_cast<char>((value >> 24u) & 0xFFu));
        file.put(static_cast<char>((value >> 16u) & 0xFFu));
        file.put(static_cast<char>((value >> 8u) & 0xFFu));
        file.put(static_cast<char>(value & 0xFFu));
    };
    file.write("MThd", 4);
    write32(6u);
    write16(0u);
    write16(1u);
    write16(480u);
    file.write("MTrk", 4);
    write32(static_cast<std::uint32_t>(track.size()));
    for (const auto value : track) file.put(static_cast<char>(value));
    file.flush();
    if (!file.good()) {
        error = "Ошибка записи MIDI-файла: " + path.string();
        return false;
    }
    return true;
}

static BatchResult generatePackImpl(
    const Parameters& p,
    const std::filesystem::path& outputDirectory,
    const AudioBuffer* suppliedSource,
    const MasteringOptions* suppliedMastering,
    const std::atomic_bool* cancelRequested,
    ProgressCallback progress
) {
    BatchResult result;
    if (const auto issue = validate(p); !issue.empty()) { result.error = issue; return result; }
    const std::size_t filesPerVariation =
        p.target == Target::OneShotKit ? 8u : 1u;
    result.totalFiles = static_cast<std::size_t>(p.variations) * filesPerVariation;
    const auto cancellationRequested = [&]() noexcept {
        return cancelRequested != nullptr &&
               cancelRequested->load(std::memory_order_relaxed);
    };
    const auto discardCancelledPack = [&]() {
        std::error_code cleanupError;
        for (const auto& file : result.files) {
            std::filesystem::remove(file, cleanupError);
            cleanupError.clear();
        }
        for (const auto& file : result.midiFiles) {
            std::filesystem::remove(file, cleanupError);
            cleanupError.clear();
        }
        result.files.clear();
        result.midiFiles.clear();
        result.cadence.clear();
        result.cancelled = true;
        result.error.clear();
    };
    const auto reportCompletedFile = [&]() {
        ++result.completedFiles;
        if (progress) {
            try {
                progress(result.completedFiles, result.totalFiles);
            } catch (...) {
                // A UI observer must not abort an otherwise valid offline render.
            }
        }
    };
    std::error_code ec;
    std::filesystem::create_directories(outputDirectory, ec);
    if (ec) { result.error = "Не удалось создать папку экспорта: " + ec.message(); return result; }
    AudioBuffer loadedSourceSample;
    const AudioBuffer* sourcePtr = suppliedSource;
    if (sourcePtr == nullptr && !p.sourceSamplePath.empty() && p.target != Target::OneShotKit) {
        std::string sourceError;
        loadedSourceSample = loadWave(pathFromUtf8(p.sourceSamplePath), sourceError);
        if (loadedSourceSample.samples.empty()) { result.error = sourceError; return result; }
        sourcePtr = &loadedSourceSample;
    }
    const std::array<const char*, 8> kitNames{"kick", "snare", "hat", "clap", "rim", "perc", "bass", "pluck"};
    const std::array<const char*, 12> noteNames{"C", "Csharp", "D", "Dsharp", "E", "F", "Fsharp", "G", "Gsharp", "A", "Asharp", "B"};
    const std::string basePrefix = "VentuSample_" + slug(toString(p.style)) + "_" + std::to_string(p.bpm) + "BPM";
    const bool tonalTarget = p.target != Target::Drums && p.target != Target::OneShotKit;
    const std::string packPrefix = basePrefix + (tonalTarget ? "_" + musicalKeyFileTag(p.rootNote, p.scale) : "");
    const std::string selectedKeyLabel = musicalKeyLabel(p.rootNote, p.scale);
    const auto manifestPath = outputDirectory / "ventusample_manifest.json";
    if (std::filesystem::exists(manifestPath, ec) || ec) {
        result.error = "В выбранной папке уже есть ventusample_manifest.json или невозможно проверить содержимое. Выбери пустую папку экспорта.";
        return result;
    }
    // Preflight every destination before writing the first WAV. A collision in a
    // later variation must not leave a half-generated pack in the user's folder.
    for (int variation = 0; variation < p.variations; ++variation) {
        if (p.target == Target::OneShotKit) {
            for (const auto* hit : kitNames) {
                const bool pitchedHit = std::string(hit) == "bass" || std::string(hit) == "pluck";
                const std::string hitKeyTag = pitchedHit ? "_" + std::string(noteNames[static_cast<std::size_t>(p.rootNote)]) : "";
                const auto path = outputDirectory / (packPrefix + hitKeyTag + "_v" + std::to_string(variation + 1) + "_" + hit + ".wav");
                if (std::filesystem::exists(path, ec) || ec) {
                    result.error = "Файл уже существует или недоступен: " + path.string();
                    return result;
                }
            }
        } else {
            const auto path = outputDirectory / (packPrefix + "_" + slug(toString(p.target)) + "_v" + std::to_string(variation + 1) + ".wav");
            if (std::filesystem::exists(path, ec) || ec) {
                result.error = "Файл уже существует или недоступен: " + path.string();
                return result;
            }
            if (p.exportMidi) {
                auto midiPath = path;
                midiPath.replace_extension(".mid");
                if (std::filesystem::exists(midiPath, ec) || ec) {
                    result.error = "MIDI-файл уже существует или недоступен: " + midiPath.string();
                    return result;
                }
            }
        }
    }
    MasteringOptions mastering = suppliedMastering != nullptr
        ? *suppliedMastering : MasteringOptions{};
    if (suppliedMastering == nullptr) mastering.enabled = p.masteringEnabled;
    std::size_t exportOrdinal = 0u;
    const auto prepareAudioForExport = [&](AudioBuffer& audio, int variation,
                                           StochasticResult& stochasticReport,
                                           WavExportMetadata& exportMetadata,
                                           MasteringReport& masteringReport,
                                           WavExportOptions& exportOptions,
                                           std::string& error) -> bool {
        if (p.stochasticEnabled) {
            StochasticConfig config{};
            config.seed = deriveSeed(static_cast<std::uint32_t>(p.seed), variation,
                                     SeedDomain::Modulation);
            config.intensity = static_cast<double>(p.stochasticIntensityPercent) / 100.0;
            config.blockFrames = std::max<std::size_t>(
                1u, static_cast<std::size_t>(audio.sampleRate));
            switch (p.stochasticTriggerMode) {
            case 0: config.triggerMode = StochasticTriggerMode::SinglePass; break;
            case 1: config.triggerMode = StochasticTriggerMode::FixedBlocks; break;
            case 2: config.triggerMode = StochasticTriggerMode::ScheduledOnsets; break;
            default:
                error = "Unknown stochastic trigger mode.";
                return false;
            }
            stochasticReport = processStochastic(audio, config);
            if (!stochasticReport.success) {
                error = stochasticReport.error.empty()
                    ? "Stochastic audio processing failed." : stochasticReport.error;
                return false;
            }
        }

        if (p.livingEnhancementEnabled) {
            LivingAudioOptions enhancement{};
            enhancement.enabled = true;
            enhancement.warmth = static_cast<float>(p.livingWarmthPercent) / 100.0F;
            enhancement.transientPunch = static_cast<float>(p.livingTransientPunchPercent) / 100.0F;
            enhancement.stereoWidth = static_cast<float>(p.livingStereoWidthPercent) / 100.0F;
            enhancement.deHarsh = static_cast<float>(p.livingDeHarshPercent) / 100.0F;
            enhancement.seed = deriveSeed(static_cast<std::uint32_t>(p.seed), variation,
                                          SeedDomain::AudioEnhancement);
            const auto enhancementReport = enhanceAudio(audio, enhancement, 2.0, 80.0, 4u);
            if (!enhancementReport.valid) {
                error = enhancementReport.message.empty()
                    ? "Living Audio Enhancement rejected the rendered audio."
                    : enhancementReport.message;
                return false;
            }
        }

        masteringReport = masterAudio(audio, mastering);
        if (!masteringReport.valid) {
            error = masteringReport.message.empty()
                ? "Mastering stage rejected the rendered audio." : masteringReport.message;
            return false;
        }

        exportOptions.normalizePeak = p.normalizePeak;
        exportOptions.targetPeakDbfs = p.targetPeakDbfs;
        exportOptions.tpdfDither = p.tpdfDither;
        exportOptions.ditherSeed = deriveSeed(
            static_cast<std::uint32_t>(p.seed),
            static_cast<int>(exportOrdinal++), SeedDomain::Noise);
        exportMetadata.mastered = masteringReport.processed;
        exportMetadata.inputTruePeakDbtp = masteringReport.inputTruePeakDbtp;
        exportMetadata.outputTruePeakDbtp = masteringReport.outputTruePeakDbtp;
        exportMetadata.maxGainReductionDb = masteringReport.maxGainReductionDb;
        exportMetadata.inputDcOffset = masteringReport.inputDcOffset;
        exportMetadata.outputDcOffset = masteringReport.outputDcOffset;
        return true;
    };

    std::optional<ProceduralInstrument> proceduralMetadata;
    if (p.timbre == Timbre::Procedural &&
        (p.target == Target::FullLoop || p.target == Target::Melody)) {
        ProceduralInstrument instrument;
        std::string instrumentError;
        if (!loadProceduralInstrument(pathFromUtf8(p.proceduralInstrumentPath),
                                      instrument, instrumentError)) {
            result.error = "Procedural instrument changed or became unreadable before export: "
                + instrumentError;
            return result;
        }
        proceduralMetadata = std::move(instrument);
    }

    std::ostringstream manifest;
    manifest << "{\n  \"schema\": \"ventusample.pack.v2\",\n  \"generator\": \"VentuSample native DSP 0.2.0\",\n  \"audio_format\": \"wav_pcm16_stereo\",\n";
    if (proceduralMetadata) {
        std::ostringstream profile;
        profile << std::setprecision(17)
                << "{\"id\":\"" << jsonEscape(proceduralMetadata->id)
                << "\",\"name\":\"" << jsonEscape(proceduralMetadata->name)
                << "\",\"family\":\"" << jsonEscape(proceduralMetadata->family)
                << "\",\"recipe_file\":\""
                << jsonEscape(pathFromUtf8(p.proceduralInstrumentPath).filename().string())
                << "\",\"partials\":" << proceduralMetadata->partials
                << ",\"inharmonicity\":" << proceduralMetadata->inharmonicity
                << ",\"spectral_tilt\":" << proceduralMetadata->spectralTilt
                << ",\"attack_ms\":" << proceduralMetadata->attackMs
                << ",\"decay_ms\":" << proceduralMetadata->decayMs
                << ",\"sustain\":" << proceduralMetadata->sustain
                << ",\"release_ms\":" << proceduralMetadata->releaseMs
                << ",\"transient\":" << proceduralMetadata->transient
                << ",\"noise\":" << proceduralMetadata->noise
                << ",\"body\":" << proceduralMetadata->body
                << ",\"breath\":" << proceduralMetadata->breath
                << ",\"vibrato_cents\":" << proceduralMetadata->vibratoCents
                << ",\"vibrato_hz\":" << proceduralMetadata->vibratoHz
                << ",\"drift_cents\":" << proceduralMetadata->driftCents
                << ",\"detune_cents\":" << proceduralMetadata->detuneCents
                << ",\"stereo_spread\":" << proceduralMetadata->stereoSpread << "}";
        manifest << "  \"procedural_instrument\": " << profile.str() << ",\n";
    }
    manifest << "  \"measurement_basis\": \""
             << (mastering.enabled ? "sample_domain_and_interpolated_true_peak" : "sample_domain") << "\",\n";
    manifest << "  \"loudness_standard\": \"ITU-R BS.1770-5\",\n";
    manifest << "  \"stochastic_enabled\": " << (p.stochasticEnabled ? "true" : "false")
             << ", \"stochastic_intensity_percent\": " << p.stochasticIntensityPercent
             << ", \"stochastic_trigger_mode\": \""
             << (p.stochasticTriggerMode == 0 ? "file" :
                 (p.stochasticTriggerMode == 1 ? "fixed-blocks" : "scheduled-onsets"))
             << "\",\n";
    if (mastering.enabled) {
        manifest << "  \"mastering_algorithm\": \"linked-lookahead-true-peak-v1\",\n";
        manifest << "  \"mastering_options\": {\"remove_dc\": "
                 << (mastering.removeDc ? "true" : "false")
                 << ", \"high_pass_hz\": " << mastering.highPassHz
                 << ", \"input_gain_db\": " << mastering.inputGainDb
                 << ", \"ceiling_dbtp\": " << mastering.ceilingDbtp
                 << ", \"lookahead_ms\": " << mastering.lookaheadMs
                 << ", \"release_ms\": " << mastering.releaseMs
                 << ", \"oversampling\": " << mastering.oversampling << "},\n";
    }
    if (p.livingEnhancementEnabled) {
        manifest << "  \"living_enhancement\": {\"algorithm\": \"living-audio-enhancer-4x-v1\", \"enabled\": true"
                 << ", \"warmth_percent\": " << p.livingWarmthPercent
                 << ", \"transient_punch_percent\": " << p.livingTransientPunchPercent
                 << ", \"stereo_width_percent\": " << p.livingStereoWidthPercent
                 << ", \"de_harsh_percent\": " << p.livingDeHarshPercent
                 << ", \"oversampling\": 4, \"lookahead_ms\": 2.0, \"release_ms\": 80.0"
                 << ", \"output_ceiling\": 0.98, \"noise_amount\": 0.00004"
                 << ", \"seed_domain\": \"AudioEnhancement\", \"seed_algorithm\": \"vhs-domain-mix32-mt19937-v1\"},\n";
    }
    manifest << "  \"instrument_engine\": {\"algorithm\": \"ventu-living-instrument-forge-v1\""
             << ", \"models\": [\"plucked-string\", \"bowed-string\", \"reed\", \"breath\", \"brass\", \"modal-metal\"]"
             << ", \"seed_domain\": \"Instrument\", \"seed_algorithm\": \"vhs-domain-mix32-mt19937-v1\""
             << ", \"patch_policy\": \"per-variation-with-per-note-articulation\"},\n";
    manifest << "  \"parameters\": {\"style\": \"" << jsonEscape(toString(p.style)) << "\", \"target\": \"" << jsonEscape(toString(p.target))
             << "\", \"bpm\": " << p.bpm << ", \"key\": \"" << noteNames[static_cast<std::size_t>(p.rootNote)]
             << "\", \"scale\": \"" << toString(p.scale) << "\", \"musical_key\": \"" << jsonEscape(selectedKeyLabel)
             << "\", \"mode_family\": \"" << modeFamily(p.scale) << "\", \"bars\": " << p.bars << ", \"variations\": " << p.variations << ", \"swing_percent\": " << p.swingPercent
             << ", \"density_percent\": " << p.densityPercent << ", \"grit_percent\": " << p.gritPercent
             << ", \"saturation_percent\": " << p.saturationPercent << ", \"stereo_percent\": " << p.stereoPercent
             << ", \"high_pass_hz\": " << p.highPassHz << ", \"low_pass_hz\": " << p.lowPassHz
             << ", \"snare_offset_ms\": " << p.snareOffsetMs << ", \"bus_compression_ratio\": " << p.busCompressionRatio
             << ", \"triplet_rolls\": " << (p.tripletRolls ? "true" : "false")
             << ", \"micro_humanize\": " << (p.microHumanize ? "true" : "false")
             << ", \"vinyl_dust\": " << (p.vinylDust ? "true" : "false")
             << ", \"seed\": " << p.seed << ", \"sample_rate\": " << p.sampleRate << ", \"sampler\": \"" << toString(p.sampler)
             << "\", \"timbre\": \"" << toString(p.timbre) << "\", \"source_mix_percent\": " << p.sourceMixPercent << ", \"source_pitch_semitones\": " << p.sourcePitchSemitones << ", \"source_chop_steps\": " << p.sourceChopSteps
             << "},\n  \"source_sample\": \"" << jsonEscape(sourcePtr == nullptr ? std::string{} : pathFromUtf8(p.sourceSamplePath).filename().string())
             << "\",\n  \"files\": [\n";
    bool first = true;
    for (int variation = 0; variation < p.variations; ++variation) {
        if (cancellationRequested()) {
            discardCancelledPack();
            return result;
        }
        if (p.target == Target::OneShotKit) {
            for (const auto* hit : kitNames) {
                if (cancellationRequested()) {
                    discardCancelledPack();
                    return result;
                }
                auto audio = render(p, variation, hit);
                const bool pitchedHit = std::string(hit) == "bass" || std::string(hit) == "pluck";
                const std::string hitKeyTag = pitchedHit ? "_" + std::string(noteNames[static_cast<std::size_t>(p.rootNote)]) : "";
                const auto path = outputDirectory / (packPrefix + hitKeyTag + "_v" + std::to_string(variation + 1) + "_" + hit + ".wav");
                std::string error;
                StochasticResult stochasticReport;
                WavExportMetadata exportMetadata;
                MasteringReport masteringReport;
                WavExportOptions exportOptions;
                if (!prepareAudioForExport(audio, variation, stochasticReport,
                                           exportMetadata, masteringReport, exportOptions, error) ||
                    !writeWave(path, audio, error, exportOptions, &exportMetadata)) {
                    result.error = error;
                    return result;
                }
                const auto stats = measure(audio);
                const auto loudness = analyzeIntegratedLoudness(audio);
                result.cadence.push_back(analyzeCadence(audio, p.bpm, p.swingPercent));
                result.files.push_back(path);
                if (!first) manifest << ",\n";
                first = false;
                manifest << "    {\"file\": \"" << jsonEscape(path.filename().string()) << "\", \"peak\": " << std::fixed << std::setprecision(6) << stats.peak
                         << ", \"inter_sample_peak_estimate\": " << stats.interSamplePeakEstimate
                         << ", \"rms\": " << stats.rms << ", \"crest_db\": " << stats.crestDb;
                manifest << ", \"integrated_lufs\": ";
                if (loudness.integratedLufs.has_value())
                    manifest << *loudness.integratedLufs;
                else
                    manifest << "null";
                manifest
                         << ", \"left_rms\": " << stats.leftRms << ", \"right_rms\": " << stats.rightRms
                         << ", \"stereo_correlation\": " << stats.stereoCorrelation << ", \"variation\": " << variation + 1
                         << ", \"dither\": " << (p.tpdfDither ? "\"tpdf\"" : "\"off\"")
                         << ", \"dither_seed\": " << (p.tpdfDither ? exportMetadata.ditherSeed : 0u)
                         << ", \"normalized\": " << (exportMetadata.normalized ? "true" : "false")
                         << ", \"normalization_skipped_silence\": " << (exportMetadata.normalizationSkipped ? "true" : "false");
                if (exportMetadata.mastered) {
                    manifest << ", \"mastering\": {\"input_true_peak_dbtp\": " << exportMetadata.inputTruePeakDbtp
                             << ", \"true_peak_dbtp\": " << exportMetadata.outputTruePeakDbtp
                             << ", \"max_gain_reduction_db\": " << exportMetadata.maxGainReductionDb
                             << ", \"input_dc_offset\": " << exportMetadata.inputDcOffset
                             << ", \"output_dc_offset\": " << exportMetadata.outputDcOffset << "}";
                }
                appendSeedStreams(manifest, p, variation);
                manifest << ", \"stochastic_routes\": [";
                for (std::size_t route = 0; route < stochasticReport.routes.size(); ++route) {
                    if (route != 0u) manifest << ", ";
                    manifest << "\"" << jsonEscape(stochasticReport.routes[route]) << "\"";
                }
                manifest << "], \"musical_key\": " << (pitchedHit ? "\"" + std::string(noteNames[static_cast<std::size_t>(p.rootNote)]) + "\"" : "null")
                         << ", \"scale\": null, \"mode_family\": " << (pitchedHit ? "\"pitched_note\"" : "null") << "}";
                reportCompletedFile();
            }
        } else {
            auto audio = render(p, variation, {}, sourcePtr);
            const auto path = outputDirectory / (packPrefix + "_" + slug(toString(p.target)) + "_v" + std::to_string(variation + 1) + ".wav");
            std::string error;
            StochasticResult stochasticReport;
            WavExportMetadata exportMetadata;
            MasteringReport masteringReport;
            WavExportOptions exportOptions;
            if (!prepareAudioForExport(audio, variation, stochasticReport,
                                       exportMetadata, masteringReport, exportOptions, error) ||
                !writeWave(path, audio, error, exportOptions, &exportMetadata)) {
                result.error = error;
                return result;
            }
            if (p.exportMidi) {
                auto midiPath = path;
                midiPath.replace_extension(".mid");
                if (!writeMidi(midiPath, audio, p.bpm, error)) {
                    result.error = error;
                    return result;
                }
                result.midiFiles.push_back(midiPath);
            }
            const auto stats = measure(audio);
            const auto loudness = analyzeIntegratedLoudness(audio);
            result.cadence.push_back(analyzeCadence(audio, p.bpm, p.swingPercent));
            result.files.push_back(path);
            if (!first) manifest << ",\n";
            first = false;
            manifest << "    {\"file\": \"" << jsonEscape(path.filename().string()) << "\", \"peak\": " << std::fixed << std::setprecision(6) << stats.peak
                     << ", \"inter_sample_peak_estimate\": " << stats.interSamplePeakEstimate
                     << ", \"rms\": " << stats.rms << ", \"crest_db\": " << stats.crestDb;
            manifest << ", \"integrated_lufs\": ";
            if (loudness.integratedLufs.has_value())
                manifest << *loudness.integratedLufs;
            else
                manifest << "null";
            manifest
                         << ", \"left_rms\": " << stats.leftRms << ", \"right_rms\": " << stats.rightRms
                         << ", \"stereo_correlation\": " << stats.stereoCorrelation << ", \"variation\": " << variation + 1
                     << ", \"dither\": " << (p.tpdfDither ? "\"tpdf\"" : "\"off\"")
                     << ", \"dither_seed\": " << (p.tpdfDither ? exportMetadata.ditherSeed : 0u)
                     << ", \"normalized\": " << (exportMetadata.normalized ? "true" : "false")
                     << ", \"normalization_skipped_silence\": " << (exportMetadata.normalizationSkipped ? "true" : "false");
            if (exportMetadata.mastered) {
                                manifest << ", \"mastering\": {\"input_true_peak_dbtp\": " << exportMetadata.inputTruePeakDbtp
                         << ", \"true_peak_dbtp\": " << exportMetadata.outputTruePeakDbtp
                         << ", \"max_gain_reduction_db\": " << exportMetadata.maxGainReductionDb
                         << ", \"input_dc_offset\": " << exportMetadata.inputDcOffset
                         << ", \"output_dc_offset\": " << exportMetadata.outputDcOffset << "}";
            }
            appendSeedStreams(manifest, p, variation);
            manifest << ", \"stochastic_routes\": [";
            for (std::size_t route = 0; route < stochasticReport.routes.size(); ++route) {
                if (route != 0u) manifest << ", ";
                manifest << "\"" << jsonEscape(stochasticReport.routes[route]) << "\"";
            }
            manifest << "], \"musical_key\": " << (tonalTarget ? "\"" + jsonEscape(selectedKeyLabel) + "\"" : "null")
                     << ", \"scale\": " << (tonalTarget ? "\"" + jsonEscape(toString(p.scale)) + "\"" : "null")
                     << ", \"mode_family\": " << (tonalTarget ? "\"" + modeFamily(p.scale) + "\"" : "null") << "}";
            reportCompletedFile();
        }
    }
    if (cancellationRequested()) {
        discardCancelledPack();
        return result;
    }
    manifest << "\n  ]\n}\n";
    std::ofstream json(manifestPath, std::ios::binary | std::ios::trunc);
    if (!json) { result.error = "Не удалось записать manifest.json."; return result; }
    json << manifest.str();
    json.flush();
    if (!json.good()) { result.error = "Ошибка записи manifest.json."; return result; }
    return result;
}


BatchResult generatePack(const Parameters& parameters,
                         const std::filesystem::path& outputDirectory,
                         const std::atomic_bool* cancelRequested,
                         ProgressCallback progress) {
    return generatePackImpl(
        parameters, outputDirectory, nullptr, nullptr, cancelRequested, progress);
}

BatchResult generatePack(const Parameters& parameters,
                         const std::filesystem::path& outputDirectory,
                         const AudioBuffer* sourceSample,
                         const MasteringOptions& masteringOptions,
                         const std::atomic_bool* cancelRequested,
                         ProgressCallback progress) {
    if (sourceSample != nullptr &&
        (sourceSample->channels != 2 || sourceSample->sampleRate <= 0 ||
         sourceSample->samples.empty() || sourceSample->samples.size() % 2u != 0u)) {
        BatchResult invalid;
        invalid.error = "Source sample must be a non-empty, valid stereo audio buffer.";
        return invalid;
    }
    return generatePackImpl(parameters, outputDirectory, sourceSample, &masteringOptions,
                            cancelRequested, progress);
}

} // namespace ventu