#include "composition_rework.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <utility>

namespace ventu {
namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kTwoPi = 2.0 * kPi;
constexpr std::size_t kMaxFrames = 3'100'000u;
constexpr std::array<int, 8> kCrateOrder{0, 2, 1, 3, 4, 6, 5, 7};

struct SectionState {
    CompositionBlockKind kind{CompositionBlockKind::Theme};
    int energy{70};
    double chordGain{1.0};
    double leadGain{1.0};
    double bassGain{1.0};
    double drumGain{1.0};
    double textureGain{1.0};
};

std::vector<int> intervalsFor(Scale scale) {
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

std::uint32_t seedFor(std::uint32_t seed, std::uint32_t lane) noexcept {
    std::uint32_t value = seed ^ (lane * 0x9E3779B9u) ^ 0xA341316Cu;
    value ^= value >> 16u;
    value *= 0x7FEB352Du;
    value ^= value >> 15u;
    value *= 0x846CA68Bu;
    value ^= value >> 16u;
    return value;
}

double randomUnit(std::mt19937& rng) {
    return static_cast<double>(rng()) / 4294967295.0;
}

int randomInt(std::mt19937& rng, int low, int high) {
    if (high <= low) return low;
    const auto range = static_cast<std::uint32_t>(high - low) + 1u;
    const std::uint32_t threshold = (std::uint32_t{0} - range) % range;
    std::uint32_t value = 0u;
    do {
        value = static_cast<std::uint32_t>(rng());
    } while (value < threshold);
    return low + static_cast<int>(value % range);
}

std::size_t frameAt(double beats, double framesPerBeat, std::size_t maxFrames) {
    if (!std::isfinite(beats) || beats <= 0.0) return 0u;
    const double raw = beats * framesPerBeat;
    if (raw >= static_cast<double>(maxFrames)) return maxFrames;
    return static_cast<std::size_t>(std::llround(raw));
}

AudioBuffer makeBuffer(int sampleRate, std::size_t frames) {
    AudioBuffer audio;
    audio.sampleRate = sampleRate;
    audio.channels = 2;
    audio.samples.assign(frames * 2u, 0.0F);
    return audio;
}

void addStereo(AudioBuffer& audio, std::size_t frame, double value, double pan) {
    if (frame >= audio.frames() || !std::isfinite(value)) return;
    const double boundedPan = std::clamp(pan, -1.0, 1.0);
    const double left = std::sqrt((1.0 - boundedPan) * 0.5);
    const double right = std::sqrt((1.0 + boundedPan) * 0.5);
    const std::size_t index = frame * 2u;
    audio.samples[index] += static_cast<float>(value * left);
    audio.samples[index + 1u] += static_cast<float>(value * right);
}

void addMidi(AudioBuffer& audio, std::size_t frame, std::size_t duration,
             int note, int velocity, MidiPart part, std::uint8_t channel) {
    if (frame >= audio.frames() || duration == 0u || note < 0 || note > 127 ||
        velocity < 1 || velocity > 127) return;
    const std::size_t safeDuration = std::min(duration, audio.frames() - frame);
    audio.midiNotes.push_back({frame, safeDuration, note, velocity, channel, part});
    audio.eventFrames.push_back(frame);
}

double midiFrequency(int note) {
    return 440.0 * std::pow(2.0, (static_cast<double>(note) - 69.0) / 12.0);
}

void synthNote(AudioBuffer& audio, std::size_t start, std::size_t duration,
               int note, double amplitude, double pan, int voice, std::mt19937& rng) {
    if (start >= audio.frames() || duration == 0u || note < 0 || note > 127) return;
    const std::size_t count = std::min(duration, audio.frames() - start);
    const double rate = static_cast<double>(audio.sampleRate);
    const double frequency = midiFrequency(note);
    const double attackSeconds = voice == 0 ? 0.085 : (voice == 1 ? 0.006 : 0.012);
    const double releaseSeconds = voice == 0 ? 0.22 : (voice == 1 ? 0.10 : 0.075);
    const double attackFrames = std::max(1.0, attackSeconds * rate);
    const double releaseFrames = std::max(1.0, releaseSeconds * rate);
    const double total = static_cast<double>(count);
    const double phaseOffset = randomUnit(rng) * 0.025;

    for (std::size_t i = 0u; i < count; ++i) {
        const double position = static_cast<double>(i);
        const double attack = std::min(1.0, position / attackFrames);
        const double release = std::min(1.0, (total - position) / releaseFrames);
        const double envelope = attack * release;
        const double time = position / rate;
        const double phase = kTwoPi * frequency * time + phaseOffset;
        double wave = 0.0;
        if (voice == 0) {
            wave = 0.70 * std::sin(phase)
                 + 0.20 * std::sin(phase * 2.002)
                 + 0.075 * std::sin(phase * 3.99)
                 + 0.025 * std::sin(phase * 5.98);
            wave *= 0.82 + 0.18 * std::sin(kTwoPi * 0.23 * time);
        } else if (voice == 1) {
            wave = 0.78 * std::sin(phase)
                 + 0.17 * std::sin(phase * 2.0)
                 + 0.05 * std::sin(phase * 3.0);
            wave = std::tanh(wave * 1.45);
        } else {
            wave = 0.86 * std::sin(phase) + 0.14 * std::sin(phase * 2.01);
            wave *= std::exp(-time * 0.65);
        }
        addStereo(audio, start + i, wave * envelope * amplitude, pan);
    }
}

void addKick(AudioBuffer& audio, std::size_t start, double amp, std::mt19937& rng) {
    const std::size_t length = static_cast<std::size_t>(audio.sampleRate) * 34u / 100u;
    double phase = 0.0;
    const double rate = static_cast<double>(audio.sampleRate);
    const double click = 0.025 + randomUnit(rng) * 0.055;
    for (std::size_t i = 0u; i < length && start + i < audio.frames(); ++i) {
        const double time = static_cast<double>(i) / rate;
        const double hz = 44.0 + 112.0 * std::exp(-time * 25.0);
        phase += kTwoPi * hz / rate;
        const double body = std::sin(phase) * std::exp(-time * 8.2);
        const double transient = i < static_cast<std::size_t>(rate * 0.006)
            ? (randomUnit(rng) * 2.0 - 1.0) * click * std::exp(-time * 480.0) : 0.0;
        addStereo(audio, start + i, std::tanh((body + transient) * 1.25) * amp, 0.0);
    }
}

void addSnare(AudioBuffer& audio, std::size_t start, double amp, std::mt19937& rng,
              bool ghost = false) {
    const std::size_t length = static_cast<std::size_t>(audio.sampleRate) * 22u / 100u;
    double previous = 0.0;
    double phase = 0.0;
    const double rate = static_cast<double>(audio.sampleRate);
    for (std::size_t i = 0u; i < length && start + i < audio.frames(); ++i) {
        const double time = static_cast<double>(i) / rate;
        const double noise = randomUnit(rng) * 2.0 - 1.0;
        const double high = noise - previous * 0.88;
        previous = noise;
        phase += kTwoPi * (176.0 + 18.0 * std::exp(-time * 23.0)) / rate;
        const double body = std::sin(phase) * std::exp(-time * 19.0) * 0.30;
        const double snap = high * std::exp(-time * (ghost ? 24.0 : 15.0)) * 0.68;
        addStereo(audio, start + i, std::tanh((body + snap) * 1.1) * amp, 0.0);
    }
}

void addHat(AudioBuffer& audio, std::size_t start, double amp, double pan,
            std::mt19937& rng, bool open = false) {
    const double decay = open ? 0.19 : 0.052;
    const std::size_t length = static_cast<std::size_t>(
        static_cast<double>(audio.sampleRate) * decay);
    double previous = 0.0;
    for (std::size_t i = 0u; i < length && start + i < audio.frames(); ++i) {
        const double time = static_cast<double>(i) / static_cast<double>(audio.sampleRate);
        const double noise = randomUnit(rng) * 2.0 - 1.0;
        const double high = noise - previous * 0.94;
        previous = noise;
        const double metallic = 0.09 * std::sin(kTwoPi * 6240.0 * time)
                              + 0.06 * std::sin(kTwoPi * 9130.0 * time);
        const double envelope = std::exp(-time * (open ? 18.0 : 52.0));
        addStereo(audio, start + i, (high * 0.48 + metallic) * envelope * amp, pan);
    }
}

void addBassNote(AudioBuffer& audio, std::size_t start, std::size_t duration,
                 int note, double amp, double glideSemitones = 0.0) {
    if (start >= audio.frames() || duration == 0u) return;
    const std::size_t count = std::min(duration, audio.frames() - start);
    const double rate = static_cast<double>(audio.sampleRate);
    double phase = 0.0;
    const double baseFrequency = midiFrequency(note);
    for (std::size_t i = 0u; i < count; ++i) {
        const double time = static_cast<double>(i) / rate;
        const double slide = glideSemitones * (1.0 - std::exp(-time * 11.0));
        const double hz = baseFrequency * std::pow(2.0, slide / 12.0);
        phase += kTwoPi * hz / rate;
        const double tone = std::sin(phase) + 0.19 * std::sin(phase * 2.0)
                          + 0.07 * std::sin(phase * 3.0);
        const double envelope = std::min(1.0, time / 0.009) * std::exp(-time * 2.5);
        addStereo(audio, start + i, std::tanh(tone * 1.1) * envelope * amp, 0.0);
    }
}

int scaleNote(int rootNote, const std::vector<int>& intervals, int degree, int octave) {
    const int width = static_cast<int>(intervals.size());
    const int normalized = ((degree % width) + width) % width;
    const int octaveOffset = static_cast<int>(std::floor(static_cast<double>(degree) / width));
    return 48 + rootNote + octave * 12 + intervals[static_cast<std::size_t>(normalized)]
         + octaveOffset * 12;
}

std::vector<CompositionBlock> buildArrangement(int bars) {
    std::vector<CompositionBlock> blocks;
    const auto add = [&blocks](CompositionBlockKind kind, int first, int count,
                                int energy, const char* label) {
        if (count > 0) blocks.push_back({kind, first, count, energy, label});
    };
    if (bars == 4) {
        add(CompositionBlockKind::Intro, 0, 1, 42, "Intro");
        add(CompositionBlockKind::Theme, 1, 1, 62, "Theme");
        add(CompositionBlockKind::Hook, 2, 1, 95, "Hook");
        add(CompositionBlockKind::Outro, 3, 1, 35, "Outro");
    } else if (bars == 8) {
        add(CompositionBlockKind::Intro, 0, 1, 40, "Intro");
        add(CompositionBlockKind::Theme, 1, 3, 66, "Theme");
        add(CompositionBlockKind::Build, 4, 1, 82, "Build");
        add(CompositionBlockKind::Hook, 5, 1, 100, "Hook");
        add(CompositionBlockKind::Break, 6, 1, 42, "Break");
        add(CompositionBlockKind::Outro, 7, 1, 32, "Outro");
    } else {
        add(CompositionBlockKind::Intro, 0, 2, 40, "Intro");
        add(CompositionBlockKind::Theme, 2, 4, 64, "Theme A");
        add(CompositionBlockKind::Build, 6, 2, 86, "Build");
        add(CompositionBlockKind::Hook, 8, 4, 100, "Main Hook");
        add(CompositionBlockKind::Break, 12, 2, 39, "Break");
        add(CompositionBlockKind::Return, 14, 1, 92, "Return");
        add(CompositionBlockKind::Outro, 15, 1, 28, "Outro");
    }
    return blocks;
}

SectionState stateAtBar(const std::vector<CompositionBlock>& blocks, int bar,
                        int energyPercent) {
    SectionState state;
    for (const auto& block : blocks) {
        if (bar >= block.firstBar && bar < block.firstBar + block.barCount) {
            state.kind = block.kind;
            state.energy = std::clamp(block.energyPercent * energyPercent / 100, 0, 120);
            break;
        }
    }
    const double scale = static_cast<double>(state.energy) / 78.0;
    state.chordGain = scale * (state.kind == CompositionBlockKind::Break ? 0.60 : 1.0);
    state.leadGain = scale * (state.kind == CompositionBlockKind::Intro ||
                              state.kind == CompositionBlockKind::Outro ? 0.42 : 1.0);
    state.bassGain = scale * (state.kind == CompositionBlockKind::Break ? 0.38 : 1.0);
    state.drumGain = scale * (state.kind == CompositionBlockKind::Intro ||
                              state.kind == CompositionBlockKind::Break ||
                              state.kind == CompositionBlockKind::Outro ? 0.58 : 1.0);
    state.textureGain = std::clamp(0.62 + scale * 0.36, 0.45, 1.25);
    return state;
}

int chordDegreeForBar(int bar, Style style) {
    static constexpr std::array<int, 4> minorProgression{0, 5, 2, 6};
    static constexpr std::array<int, 4> brighterProgression{0, 3, 4, 2};
    const auto index = static_cast<std::size_t>(bar % 4);
    if (style == Style::JazzRap || style == Style::Gfunk || style == Style::BoomBap) {
        return brighterProgression[index];
    }
    return minorProgression[index];
}

void renderChords(CompositionReworkStem& stem, const CompositionReworkOptions& options,
                  const std::vector<int>& intervals, const std::vector<CompositionBlock>& blocks,
                  double framesPerBeat, std::mt19937& rng) {
    const std::size_t totalFrames = stem.audio.frames();
    for (int bar = 0; bar < options.bars; ++bar) {
        const SectionState section = stateAtBar(blocks, bar, options.energyPercent);
        const int degree = chordDegreeForBar(bar, options.style);
        const std::array<int, 4> chordNotes{
            scaleNote(options.rootNote, intervals, degree, 1),
            scaleNote(options.rootNote, intervals, degree + 2, 1),
            scaleNote(options.rootNote, intervals, degree + 4, 1),
            scaleNote(options.rootNote, intervals, degree + 6, 1)
        };
        const std::size_t start = frameAt(static_cast<double>(bar * 4), framesPerBeat, totalFrames);
        const std::size_t end = frameAt(static_cast<double>((bar + 1) * 4), framesPerBeat, totalFrames);
        const std::size_t duration = end > start ? end - start : 0u;
        if (duration == 0u) continue;
        const double velocity = 0.052 * section.chordGain;
        for (std::size_t voice = 0u; voice < chordNotes.size(); ++voice) {
            const double pan = (static_cast<double>(voice) - 1.5) * 0.20;
            synthNote(stem.audio, start, duration, chordNotes[voice], velocity,
                      pan, 0, rng);
            addMidi(stem.audio, start, duration, chordNotes[voice], 69,
                    MidiPart::Melody, static_cast<std::uint8_t>(2u));
        }
        if (section.kind == CompositionBlockKind::Build ||
            section.kind == CompositionBlockKind::Hook ||
            section.kind == CompositionBlockKind::Return) {
            const std::size_t upperStart = frameAt(static_cast<double>(bar * 4 + 2),
                                                   framesPerBeat, totalFrames);
            const std::size_t upperDuration = end > upperStart ? end - upperStart : 0u;
            synthNote(stem.audio, upperStart, upperDuration, chordNotes[2] + 12,
                      velocity * 0.34, 0.28, 0, rng);
        }
    }
}

void renderLead(CompositionReworkStem& stem, const CompositionReworkOptions& options,
                const std::vector<int>& intervals, const std::vector<CompositionBlock>& blocks,
                double framesPerBeat, std::mt19937& rng) {
    static constexpr std::array<double, 8> motifBeats{0.0, 0.75, 1.50, 2.25, 2.75, 3.5, 3.75, 4.0};
    static constexpr std::array<int, 8> motifDegrees{0, 2, 4, 6, 4, 2, 1, 2};
    const std::size_t totalFrames = stem.audio.frames();
    for (int bar = 0; bar < options.bars; ++bar) {
        const SectionState section = stateAtBar(blocks, bar, options.energyPercent);
        if (section.kind == CompositionBlockKind::Break && (bar % 2 == 0)) continue;
        const int chordDegree = chordDegreeForBar(bar, options.style);
        const std::size_t phrase = static_cast<std::size_t>((bar / 2) % 4);
        for (std::size_t i = 0u; i < motifBeats.size(); ++i) {
            if (motifBeats[i] >= 4.0) continue;
            const bool skip = (i == 2u && (bar % 2 == 0)) ||
                              (section.kind == CompositionBlockKind::Intro && i > 2u);
            if (skip) continue;
            const double beat = static_cast<double>(bar * 4) + motifBeats[i];
            const std::size_t start = frameAt(beat, framesPerBeat, totalFrames);
            const double nextBeat = i + 1u < motifBeats.size()
                ? motifBeats[i + 1u] : 4.0;
            const double noteBeats = std::clamp((nextBeat - motifBeats[i]) * 0.82, 0.14, 0.68);
            const std::size_t duration = std::max<std::size_t>(
                1u, frameAt(noteBeats, framesPerBeat, totalFrames));
            int degree = motifDegrees[(i + phrase) % motifDegrees.size()];
            if ((bar / 4) % 2 != 0 && i >= 4u) degree -= 1;
            if (section.kind == CompositionBlockKind::Hook && i < 4u) degree += 2;
            degree += chordDegree;
            const int octave = (section.kind == CompositionBlockKind::Hook && i % 3u == 0u) ? 3 : 2;
            degree += randomInt(rng, -1, 1);
            const int note = std::clamp(
                scaleNote(options.rootNote, intervals, degree, octave), 48, 96);
            const double accent = (i == 0u || i == 4u) ? 1.25 : 0.85;
            const double amp = 0.075 * section.leadGain * accent;
            const double pan = (i % 2u == 0u) ? -0.11 : 0.11;
            synthNote(stem.audio, start, duration, note, amp, pan, 1, rng);
            addMidi(stem.audio, start, duration, note,
                    static_cast<int>(std::clamp(78.0 * accent, 1.0, 127.0)),
                    MidiPart::Melody, static_cast<std::uint8_t>(3u));
        }
    }
}

void renderBass(CompositionReworkStem& stem, const CompositionReworkOptions& options,
                const std::vector<int>& intervals, const std::vector<CompositionBlock>& blocks,
                double framesPerBeat) {
    const std::size_t totalFrames = stem.audio.frames();
    for (int bar = 0; bar < options.bars; ++bar) {
        const SectionState section = stateAtBar(blocks, bar, options.energyPercent);
        const int chordDegree = chordDegreeForBar(bar, options.style);
        const int root = scaleNote(options.rootNote, intervals, chordDegree, 0) - 12;
        const int fifth = scaleNote(options.rootNote, intervals, chordDegree + 4, 0) - 12;
        const int third = scaleNote(options.rootNote, intervals, chordDegree + 2, 0) - 12;
        const std::array<double, 4> beatPositions{0.0, 1.5, 2.75, 3.5};
        const std::array<int, 4> notes{root, fifth, third, root + 12};
        for (std::size_t i = 0u; i < beatPositions.size(); ++i) {
            if (i == 2u && (bar % 2 == 0)) continue;
            const std::size_t start = frameAt(static_cast<double>(bar * 4) + beatPositions[i],
                                              framesPerBeat, totalFrames);
            const std::size_t next = i + 1u < beatPositions.size()
                ? frameAt(static_cast<double>(bar * 4) + beatPositions[i + 1u],
                          framesPerBeat, totalFrames)
                : frameAt(static_cast<double>((bar + 1) * 4), framesPerBeat, totalFrames);
            const std::size_t duration = next > start ? next - start : 1u;
            const double amp = 0.17 * section.bassGain * ((i == 0u) ? 1.0 : 0.72);
            addBassNote(stem.audio, start, duration, std::clamp(notes[i], 28, 60), amp,
                        i == 3u ? -2.0 : 0.0);
            addMidi(stem.audio, start, duration, std::clamp(notes[i], 28, 60),
                    i == 0u ? 100 : 78, MidiPart::Bass, static_cast<std::uint8_t>(4u));
        }
    }
}

void renderDrums(CompositionReworkStem& stem, const CompositionReworkOptions& options,
                 const std::vector<CompositionBlock>& blocks, double framesPerBeat,
                 std::mt19937& rng) {
    const std::size_t totalFrames = stem.audio.frames();
    const bool halfTime = options.style == Style::ModernTrap ||
                          options.style == Style::AtlantaTrap ||
                          options.style == Style::UKDrill ||
                          options.style == Style::Memphis;
    const double swing = static_cast<double>(options.swingPercent - 50) / 100.0;
    const auto schedule = [&](double beat) {
        return frameAt(beat, framesPerBeat, totalFrames);
    };

    for (int bar = 0; bar < options.bars; ++bar) {
        const SectionState section = stateAtBar(blocks, bar, options.energyPercent);
        const double drumEnergy = section.drumGain;
        const double barBeat = static_cast<double>(bar * 4);
        const std::array<double, 5> kickBeats{0.0, 1.5, 2.0, 2.75, 3.5};
        const int kickCount = options.style == Style::JazzRap ? 3 : 4;
        for (int i = 0; i < kickCount; ++i) {
            if (i == 2 && (bar % 2 == 0)) continue;
            if (i == 3 && section.kind != CompositionBlockKind::Hook &&
                section.kind != CompositionBlockKind::Build) continue;
            const std::size_t frame = schedule(barBeat + kickBeats[static_cast<std::size_t>(i)]);
            const double amp = 0.49 * drumEnergy * (i == 0 ? 1.0 : 0.78);
            addKick(stem.audio, frame, amp, rng);
            addMidi(stem.audio, frame, static_cast<std::size_t>(options.sampleRate * 0.16),
                    36, i == 0 ? 112 : 92, MidiPart::Drums, static_cast<std::uint8_t>(10u));
        }

        if (section.kind != CompositionBlockKind::Intro &&
            section.kind != CompositionBlockKind::Outro &&
            section.kind != CompositionBlockKind::Break) {
            const std::array<double, 2> snareBeats = halfTime
                ? std::array<double, 2>{3.0, 3.0}
                : std::array<double, 2>{1.0, 3.0};
            const int snareCount = halfTime ? 1 : 2;
            for (int i = 0; i < snareCount; ++i) {
                const double beat = barBeat + snareBeats[static_cast<std::size_t>(i)];
                const std::size_t frame = schedule(beat);
                addSnare(stem.audio, frame, 0.36 * drumEnergy, rng);
                addMidi(stem.audio, frame, static_cast<std::size_t>(options.sampleRate * 0.12),
                        38, 102, MidiPart::Drums, static_cast<std::uint8_t>(10u));
            }
            if (bar % 2 == 1 && section.kind != CompositionBlockKind::Build) {
                const std::size_t ghost = schedule(barBeat + 2.75);
                addSnare(stem.audio, ghost, 0.12 * drumEnergy, rng, true);
                addMidi(stem.audio, ghost, static_cast<std::size_t>(options.sampleRate * 0.07),
                        38, 42, MidiPart::Drums, static_cast<std::uint8_t>(10u));
            }
        }

        const int subdivisions = (options.style == Style::ModernTrap ||
                                  options.style == Style::AtlantaTrap ||
                                  options.style == Style::UKDrill) ? 16 : 8;
        for (int step = 0; step < subdivisions; ++step) {
            const double division = 4.0 / static_cast<double>(subdivisions);
            double beat = barBeat + static_cast<double>(step) * division;
            if (step % 2 == 1 && subdivisions == 8) beat += swing * 0.50;
            if (step % 4 == 2 && subdivisions == 16) beat += swing * 0.24;
            const double probability = (step % 2 == 0) ? 0.96 :
                (section.kind == CompositionBlockKind::Hook ? 0.76 : 0.52);
            if (randomUnit(rng) > probability) continue;
            const std::size_t frame = schedule(beat);
            const bool open = step == subdivisions - 1 && (bar % 2 == 1);
            const double amp = (step % 2 == 0 ? 0.105 : 0.075) * drumEnergy;
            const double pan = (step % 2 == 0 ? -0.16 : 0.16);
            addHat(stem.audio, frame, amp, pan, rng, open);
            addMidi(stem.audio, frame, static_cast<std::size_t>(options.sampleRate * 0.04),
                    open ? 46 : 42, open ? 72 : 60, MidiPart::Drums,
                    static_cast<std::uint8_t>(10u));
        }

        if ((bar + 1) % 4 == 0 && (section.kind == CompositionBlockKind::Build ||
                                  section.kind == CompositionBlockKind::Hook)) {
            for (int fill = 0; fill < 4; ++fill) {
                const double beat = barBeat + 3.0 + static_cast<double>(fill) * 0.25;
                const std::size_t frame = schedule(beat);
                addSnare(stem.audio, frame, (0.13 + 0.025 * fill) * drumEnergy, rng, true);
                addMidi(stem.audio, frame, static_cast<std::size_t>(options.sampleRate * 0.055),
                        38, 48 + fill * 7, MidiPart::Drums, static_cast<std::uint8_t>(10u));
            }
        }
    }
}

void renderTexture(CompositionReworkStem& stem, const CompositionReworkOptions& options,
                   const std::vector<CompositionBlock>& blocks, std::mt19937& rng) {
    const std::size_t frames = stem.audio.frames();
    const double rate = static_cast<double>(stem.audio.sampleRate);
    double low = 0.0;
    double slow = 0.0;
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const int bar = static_cast<int>(std::min<double>(
            static_cast<double>(options.bars - 1),
            std::floor(static_cast<double>(frame) / rate * static_cast<double>(options.bpm) / 240.0)));
        const SectionState section = stateAtBar(blocks, bar, options.energyPercent);
        const double noise = randomUnit(rng) * 2.0 - 1.0;
        low += 0.025 * (noise - low);
        slow += 0.002 * (low - slow);
        const double movement = 0.72 + 0.28 * std::sin(kTwoPi * 0.07 *
            static_cast<double>(frame) / rate);
        const double sample = (low - slow) * 0.016 * section.textureGain * movement;
        const std::size_t index = frame * 2u;
        stem.audio.samples[index] += static_cast<float>(sample * 0.93);
        stem.audio.samples[index + 1u] += static_cast<float>(sample * 0.87);
    }
}

void renderSource(CompositionReworkStem& stem, const AudioBuffer& source,
                  const CompositionReworkOptions& options, double framesPerBeat,
                  std::mt19937& rng) {
    if (source.frames() < 32u || source.samples.empty()) return;
    const std::size_t sourceChannels = static_cast<std::size_t>(source.channels);
    const std::size_t sliceFrames = source.frames() / kCrateOrder.size();
    if (sliceFrames < 4u) return;
    const double pitchRatio = std::pow(2.0,
        static_cast<double>(options.sourcePitchSemitones) / 12.0);
    const double blend = static_cast<double>(options.sourceBlendPercent) / 100.0 * 0.78;
    const std::size_t barFrames = std::max<std::size_t>(
        1u, frameAt(4.0, framesPerBeat, stem.audio.frames()));
    const std::size_t fadeFrames = std::max<std::size_t>(
        1u, static_cast<std::size_t>(stem.audio.sampleRate) * 24u / 1000u);

    for (int bar = 0; bar < options.bars; ++bar) {
        const std::size_t phraseIndex = static_cast<std::size_t>(bar) % kCrateOrder.size();
        const int slice = kCrateOrder[phraseIndex];
        const std::size_t sourceStart = static_cast<std::size_t>(slice) * sliceFrames;
        const std::size_t outputStart = static_cast<std::size_t>(bar) * barFrames;
        for (std::size_t frame = 0u; frame < barFrames && outputStart + frame < stem.audio.frames(); ++frame) {
            const double rawPosition = static_cast<double>(frame) *
                static_cast<double>(sliceFrames) / static_cast<double>(barFrames) * pitchRatio;
            const double wrapped = std::fmod(rawPosition, static_cast<double>(sliceFrames));
            const std::size_t sourceIndex = static_cast<std::size_t>(wrapped);
            const std::size_t nextIndex = (sourceIndex + 1u) % sliceFrames;
            const double fraction = wrapped - static_cast<double>(sourceIndex);
            const std::size_t a = (sourceStart + sourceIndex) * sourceChannels;
            const std::size_t b = (sourceStart + nextIndex) * sourceChannels;
            const double leftA = source.samples[a];
            const double leftB = source.samples[b];
            const double rightA = source.channels == 2 ? source.samples[a + 1u] : leftA;
            const double rightB = source.channels == 2 ? source.samples[b + 1u] : leftB;
            const double left = leftA + (leftB - leftA) * fraction;
            const double right = rightA + (rightB - rightA) * fraction;
            const std::size_t edgeDistance = std::min(frame, barFrames - 1u - frame);
            const double fade = std::min(1.0, static_cast<double>(edgeDistance) /
                                               static_cast<double>(fadeFrames));
            const double variation = 0.94 + 0.06 * std::sin(
                kTwoPi * static_cast<double>(frame) / static_cast<double>(barFrames));
            const double gain = blend * fade * variation;
            const std::size_t destination = (outputStart + frame) * 2u;
            stem.audio.samples[destination] += static_cast<float>(left * gain);
            stem.audio.samples[destination + 1u] += static_cast<float>(right * gain);
        }
        (void)rng;
    }
}

void combineStems(CompositionReworkResult& result) {
    const std::size_t frames = result.stems.empty() ? 0u : result.stems.front().audio.frames();
    result.mix = makeBuffer(result.stems.front().audio.sampleRate, frames);
    for (const auto& stem : result.stems) {
        const std::size_t count = std::min(result.mix.samples.size(), stem.audio.samples.size());
        for (std::size_t i = 0u; i < count; ++i) {
            result.mix.samples[i] += static_cast<float>(
                static_cast<double>(stem.audio.samples[i]) * stem.mixGain);
        }
        result.mix.midiNotes.insert(result.mix.midiNotes.end(),
                                    stem.audio.midiNotes.begin(), stem.audio.midiNotes.end());
        result.mix.eventFrames.insert(result.mix.eventFrames.end(),
                                      stem.audio.eventFrames.begin(), stem.audio.eventFrames.end());
    }

    double peak = 0.0;
    for (float sample : result.mix.samples) {
        peak = std::max(peak, std::abs(static_cast<double>(sample)));
    }
    const double scale = peak > 0.955 ? 0.955 / peak : 1.0;
    for (float& sample : result.mix.samples) {
        const double value = static_cast<double>(sample) * scale;
        sample = static_cast<float>(std::tanh(value * 1.10) / std::tanh(1.10));
    }
    std::sort(result.mix.eventFrames.begin(), result.mix.eventFrames.end());
    std::stable_sort(result.mix.midiNotes.begin(), result.mix.midiNotes.end(),
        [](const MidiNoteEvent& left, const MidiNoteEvent& right) {
            if (left.frame != right.frame) return left.frame < right.frame;
            return static_cast<int>(left.part) < static_cast<int>(right.part);
        });
}

} // namespace

std::string validateCompositionRework(const CompositionReworkOptions& options,
                                      const AudioBuffer* source) {
    if (options.bpm < 60 || options.bpm > 190) return "BPM must be between 60 and 190";
    if (options.bars != 4 && options.bars != 8 && options.bars != 16)
        return "Composition length must be 4, 8 or 16 bars";
    if (options.sampleRate < 22050 || options.sampleRate > 48000)
        return "Sample rate must be between 22050 and 48000 Hz";
    if (options.rootNote < 0 || options.rootNote > 11)
        return "Root note must be a pitch class from 0 to 11";
    if (options.swingPercent < 50 || options.swingPercent > 68)
        return "Swing must be between 50 and 68 percent";
    if (options.energyPercent < 35 || options.energyPercent > 110)
        return "Energy must be between 35 and 110 percent";
    if (options.sourceBlendPercent < 0 || options.sourceBlendPercent > 100)
        return "Source blend must be between 0 and 100 percent";
    if (options.sourcePitchSemitones < -12 || options.sourcePitchSemitones > 12)
        return "Source pitch must be between -12 and +12 semitones";
    if (!options.includeDrums && !options.includeBass && !options.includeChords &&
        !options.includeLead && !options.includeTexture &&
        (source == nullptr || options.sourceBlendPercent == 0)) {
        return "Enable at least one composition layer";
    }
    const double seconds = static_cast<double>(options.bars * 4) * 60.0 /
                           static_cast<double>(options.bpm);
    const double requestedFrames = seconds * static_cast<double>(options.sampleRate);
    if (!std::isfinite(requestedFrames) || requestedFrames < 1.0 ||
        requestedFrames > static_cast<double>(kMaxFrames)) {
        return "Composition exceeds the bounded offline render size";
    }
    if (source != nullptr) {
        if (source->channels != 1 && source->channels != 2)
            return "Source audio must be mono or stereo";
        if (source->sampleRate < 8000 || source->sampleRate > 192000)
            return "Source sample rate is outside the supported range";
        if (source->frames() < 32u || source->frames() > 20u * 1000u * 1000u ||
            source->samples.size() != source->frames() * static_cast<std::size_t>(source->channels))
            return "Source audio is empty, malformed or exceeds the frame limit";
        for (float sample : source->samples) {
            if (!std::isfinite(static_cast<double>(sample)))
                return "Source audio contains a non-finite sample";
        }
    }
    return {};
}

CompositionReworkResult renderCompositionRework(const CompositionReworkOptions& options,
                                                 const AudioBuffer* source) {
    CompositionReworkResult result;
    result.error = validateCompositionRework(options, source);
    if (!result.error.empty()) return result;

    const double beatsPerMinute = static_cast<double>(options.bpm);
    const double framesPerBeat = 60.0 * static_cast<double>(options.sampleRate) / beatsPerMinute;
    const double totalBeats = static_cast<double>(options.bars * 4);
    const std::size_t totalFrames = static_cast<std::size_t>(std::llround(totalBeats * framesPerBeat));
    if (totalFrames == 0u || totalFrames > kMaxFrames) {
        result.error = "Composition frame count is outside the safe render bound";
        return result;
    }

    result.arrangement = buildArrangement(options.bars);
    const auto intervals = intervalsFor(options.scale);
    const std::uint32_t seed = options.seed;

    if (source != nullptr && options.sourceBlendPercent > 0) {
        CompositionReworkStem sampleStem;
        sampleStem.name = "Source Rework";
        sampleStem.mixGain = 0.78;
        sampleStem.audio = makeBuffer(options.sampleRate, totalFrames);
        std::mt19937 sourceRng(seedFor(seed, 1u));
        renderSource(sampleStem, *source, options, framesPerBeat, sourceRng);
        result.stems.push_back(std::move(sampleStem));
    }

    if (options.includeChords) {
        CompositionReworkStem chords;
        chords.name = "Harmony";
        chords.mixGain = 0.88;
        chords.audio = makeBuffer(options.sampleRate, totalFrames);
        std::mt19937 rng(seedFor(seed, 2u));
        renderChords(chords, options, intervals, result.arrangement, framesPerBeat, rng);
        result.stems.push_back(std::move(chords));
    }
    if (options.includeLead) {
        CompositionReworkStem lead;
        lead.name = "Main Motif";
        lead.mixGain = 0.92;
        lead.audio = makeBuffer(options.sampleRate, totalFrames);
        std::mt19937 rng(seedFor(seed, 3u));
        renderLead(lead, options, intervals, result.arrangement, framesPerBeat, rng);
        result.stems.push_back(std::move(lead));
    }
    if (options.includeBass) {
        CompositionReworkStem bass;
        bass.name = "Bassline";
        bass.mixGain = 0.95;
        bass.audio = makeBuffer(options.sampleRate, totalFrames);
        renderBass(bass, options, intervals, result.arrangement, framesPerBeat);
        result.stems.push_back(std::move(bass));
    }
    if (options.includeDrums) {
        CompositionReworkStem drums;
        drums.name = "Drum Break";
        drums.mixGain = 0.86;
        drums.audio = makeBuffer(options.sampleRate, totalFrames);
        std::mt19937 rng(seedFor(seed, 5u));
        renderDrums(drums, options, result.arrangement, framesPerBeat, rng);
        result.stems.push_back(std::move(drums));
    }
    if (options.includeTexture) {
        CompositionReworkStem texture;
        texture.name = "Vinyl Texture";
        texture.mixGain = 0.70;
        texture.audio = makeBuffer(options.sampleRate, totalFrames);
        std::mt19937 rng(seedFor(seed, 6u));
        renderTexture(texture, options, result.arrangement, rng);
        result.stems.push_back(std::move(texture));
    }

    if (result.stems.empty()) {
        result.error = "No composition layers were rendered";
        return result;
    }
    combineStems(result);
    if (result.mix.samples.empty()) result.error = "Composition renderer returned empty audio";
    return result;
}

} // namespace ventu
