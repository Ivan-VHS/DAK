#include "live_humanizer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace ventu {
namespace {

constexpr float kPi = std::numbers::pi_v<float>;
constexpr std::size_t kMaxHumanizerFrames = 20'000'000u;
constexpr std::array<LiveHumanizerDescriptor, 133> kCatalog{{
#include "live_humanizer_catalog.inc"
}};

float finiteClamp(float value, float low = -4.0f, float high = 4.0f) noexcept {
    if (!std::isfinite(value)) return 0.0f;
    return std::clamp(value, low, high);
}

std::uint32_t randomStep(std::uint32_t& state) noexcept {
    state ^= state << 13u;
    state ^= state >> 17u;
    state ^= state << 5u;
    return state;
}

float randomBipolar(std::uint32_t& state) noexcept {
    return static_cast<float>(randomStep(state) >> 8u)
        * (2.0f / 16777215.0f) - 1.0f;
}

float onePole(float input, float& state, float coefficient) noexcept {
    state += coefficient * (input - state);
    return state;
}

std::size_t readDelayIndex(std::size_t write, std::size_t delay,
                           std::size_t capacity) noexcept {
    return (write + capacity - std::min(delay, capacity - 1u)) % capacity;
}

bool validParameters(const LiveHumanizerParameters& p) noexcept {
    const std::array<float, 5> values{p.p1,p.p2,p.p3,p.p4,p.p5};
    for (float value : values) if (!std::isfinite(value)) return false;
    return p.p1 >= 0.0f && p.p1 <= 100.0f &&
           p.p2 >= 0.0f && p.p2 <= 100.0f &&
           p.p3 >= 0.0f && p.p3 <= 100.0f &&
           p.p4 >= 0.0f && p.p4 <= 100.0f &&
           p.p5 >= -1.0f && p.p5 <= 1.0f;
}

bool processOne(AudioSuiteBuffer& buffer, const LiveHumanizerDescriptor& descriptor,
                const LiveHumanizerParameters& p, std::string& error) {
    if (!buffer.valid() || buffer.frames() > kMaxHumanizerFrames) {
        error = "VSH-E0001: invalid or oversized stereo buffer";
        return false;
    }
    if (!validParameters(p)) {
        error = "VSH-E0002: P1-P4 must be 0..100 and P5 must be -1..1";
        return false;
    }

    const std::size_t frames = buffer.frames();
    const float sr = static_cast<float>(buffer.sampleRate);
    const float depth = p.p1 * 0.01f;
    const float motion = p.p2 * 0.01f;
    const float tone = p.p3 * 0.01f;
    const float spread = p.p4 * 0.01f;
    const float bias = p.p5;
    const auto moduleVariant = static_cast<unsigned>(descriptor.index - 1u);

    // Delay storage is bounded by sample rate, not by input duration.
    const std::size_t maxDelay = std::clamp<std::size_t>(
        static_cast<std::size_t>(sr * 0.045f), 128u, 18000u);
    const std::size_t delayCapacity = maxDelay + 1u;
    const std::size_t nominalDelay = std::clamp<std::size_t>(
        static_cast<std::size_t>(sr * (0.0025f + motion * 0.024f)), 1u, maxDelay - 1u);
    std::vector<float> delayL(delayCapacity, 0.0f);
    std::vector<float> delayR(delayCapacity, 0.0f);

    const float cutoffHz = std::clamp(140.0f + tone * 12500.0f
        + static_cast<float>(moduleVariant % 7u) * 115.0f, 40.0f, sr * 0.42f);
    const float lowCoefficient = 1.0f - std::exp(-2.0f * kPi * cutoffHz / sr);
    const float envAttack = 1.0f - std::exp(-1.0f / (0.004f * sr));
    const float envRelease = 1.0f - std::exp(-1.0f / (0.085f * sr));
    const float lfoHz = 0.13f + motion * 3.1f
        + static_cast<float>(moduleVariant % 11u) * 0.017f;
    const float phaseOffset = static_cast<float>((moduleVariant * 37u) % 360u)
        * (kPi / 180.0f);
    const float wet = std::clamp(0.16f + depth * 0.30f + spread * 0.28f,
                                 0.12f, 0.78f);

    float lowL = 0.0f, lowR = 0.0f;
    float envelope = 0.0f;
    float previousL = 0.0f, previousR = 0.0f;
    float dcInputL = 0.0f, dcInputR = 0.0f;
    float dcOutputL = 0.0f, dcOutputR = 0.0f;
    float heldNoise = 0.0f;
    std::size_t write = 0u;
    std::uint32_t rng = 0x9E3779B9u ^ (descriptor.index * 7919u);

    for (std::size_t frame = 0; frame < frames; ++frame) {
        const float inL = buffer.left[frame];
        const float inR = buffer.right[frame];
        const float monoLevel = 0.5f * (std::abs(inL) + std::abs(inR));
        const float envCoefficient = monoLevel > envelope ? envAttack : envRelease;
        envelope += envCoefficient * (monoLevel - envelope);
        const float phase = 2.0f * kPi * lfoHz * static_cast<float>(frame) / sr
            + phaseOffset;
        const float lfo = std::sin(phase);
        const float organic = 0.72f * lfo + 0.28f * std::sin(phase * 1.618f + 0.31f);
        const std::size_t movingDelay = std::clamp<std::size_t>(
            static_cast<std::size_t>(static_cast<float>(nominalDelay)
                * (0.58f + 0.84f * (0.5f + 0.5f * organic))),
            1u, maxDelay);
        const std::size_t shortDelay = std::max<std::size_t>(1u, nominalDelay / 3u);
        const std::size_t delayRead = descriptor.family == LiveHumanizerFamily::Pitch
            || descriptor.family == LiveHumanizerFamily::Modulation
            ? movingDelay : nominalDelay;
        const float tapL = delayL[readDelayIndex(write, delayRead, delayCapacity)];
        const float tapR = delayR[readDelayIndex(write, delayRead, delayCapacity)];
        const float shortL = delayL[readDelayIndex(write, shortDelay, delayCapacity)];
        const float shortR = delayR[readDelayIndex(write, shortDelay, delayCapacity)];
        const float lowInL = onePole(inL, lowL, lowCoefficient);
        const float lowInR = onePole(inR, lowR, lowCoefficient);
        const float highL = inL - lowInL;
        const float highR = inR - lowInR;
        const float random = randomBipolar(rng);
        if ((frame % std::max<std::size_t>(64u, nominalDelay)) == 0u)
            heldNoise = random * 0.12f;

        float outL = inL;
        float outR = inR;
        switch (descriptor.family) {
        case LiveHumanizerFamily::Timing: {
            // Audio-domain groove movement: modulated micro-delay and gentle
            // transient echo. It does not move MIDI notes or DAW grid events.
            const float pulse = 1.0f + organic * depth * 0.045f;
            outL = inL * pulse + tapL * (0.08f + spread * 0.28f);
            outR = inR * (1.0f - organic * depth * 0.035f)
                + shortR * (0.06f + spread * 0.23f);
            if (moduleVariant % 4u == 3u) {
                outL += (inL - previousL) * depth * 0.16f;
                outR += (inR - previousR) * depth * 0.16f;
            }
            break;
        }
        case LiveHumanizerFamily::Pitch: {
            // Variable short delay gives chorus/vibrato-like pitch motion;
            // it is not a phase-vocoder pitch shifter or formant processor.
            const float detune = organic * depth * 0.08f;
            outL = inL * (0.80f - wet * 0.10f) + tapL * (0.20f + wet * 0.35f)
                + detune * (inL - previousL);
            outR = inR * (0.80f - wet * 0.10f) + tapR * (0.20f + wet * 0.35f)
                - detune * (inR - previousR);
            if (moduleVariant % 4u == 2u) {
                outL += random * depth * 0.002f;
                outR -= random * depth * 0.002f;
            }
            break;
        }
        case LiveHumanizerFamily::Dynamics: {
            const float transientL = inL - previousL;
            const float transientR = inR - previousR;
            const float threshold = 0.025f + tone * 0.22f;
            switch (moduleVariant % 4u) {
            case 0u:
                outL = inL + transientL * depth * 0.72f;
                outR = inR + transientR * depth * 0.72f;
                break;
            case 1u:
                outL = inL / (1.0f + envelope * (0.8f + depth * 3.0f));
                outR = inR / (1.0f + envelope * (0.8f + depth * 3.0f));
                break;
            case 2u:
                outL = envelope < threshold ? inL * (0.55f + spread * 0.25f) : inL;
                outR = envelope < threshold ? inR * (0.55f + spread * 0.25f) : inR;
                break;
            default:
                outL = inL * (1.0f + std::min(0.45f, envelope * depth));
                outR = inR * (1.0f + std::min(0.45f, envelope * depth));
                break;
            }
            break;
        }
        case LiveHumanizerFamily::Saturation: {
            const float drive = 1.0f + depth * (1.6f + tone * 2.2f);
            const float offset = bias * 0.075f * depth;
            const auto shape = [&](float x) noexcept {
                switch (moduleVariant % 4u) {
                case 0u: return std::tanh(x * drive) / std::tanh(drive);
                case 1u: return (std::tanh((x + offset) * drive) - std::tanh(offset * drive))
                                   / std::max(0.1f, std::tanh(drive));
                case 2u: return std::sin(x * drive * 1.25f) * 0.82f;
                default: return x + depth * 0.24f * x * std::abs(x);
                }
            };
            outL = shape(inL);
            outR = shape(inR);
            break;
        }
        case LiveHumanizerFamily::Filter: {
            const float bandL = highL - (previousL - lowL) * 0.35f;
            const float bandR = highR - (previousR - lowR) * 0.35f;
            switch (moduleVariant % 4u) {
            case 0u: outL = lowInL; outR = lowInR; break;
            case 1u: outL = highL; outR = highR; break;
            case 2u: outL = bandL; outR = bandR; break;
            default:
                outL = inL - dcInputL + 0.995f * dcOutputL;
                outR = inR - dcInputR + 0.995f * dcOutputR;
                dcInputL = inL; dcInputR = inR;
                dcOutputL = outL; dcOutputR = outR;
                break;
            }
            if (moduleVariant % 5u == 3u) {
                outL += tapL * depth * 0.12f;
                outR += tapR * depth * 0.12f;
            }
            break;
        }
        case LiveHumanizerFamily::Space: {
            const float echo = 0.12f + depth * 0.30f;
            const float mid = 0.5f * (inL + inR);
            const float side = 0.5f * (inL - inR) * (0.75f + spread * 0.9f);
            outL = inL * (1.0f - wet * 0.22f) + tapL * echo + shortR * spread * 0.08f;
            outR = inR * (1.0f - wet * 0.22f) + tapR * echo + shortL * spread * 0.08f;
            if (moduleVariant % 4u == 2u) {
                outL = mid + side + tapL * echo;
                outR = mid - side + tapR * echo;
            }
            if (moduleVariant % 5u == 0u) {
                const float subL = onePole(inL, lowL, 1.0f - std::exp(-2.0f*kPi*110.0f/sr));
                const float subR = onePole(inR, lowR, 1.0f - std::exp(-2.0f*kPi*110.0f/sr));
                outL = subL + (outL - subL) * 0.82f;
                outR = subR + (outR - subR) * 0.82f;
                const float subMid = 0.5f * (subL + subR);
                outL = subMid + (outL - subL);
                outR = subMid + (outR - subR);
            }
            break;
        }
        case LiveHumanizerFamily::Modulation: {
            const float modDepth = depth * (0.05f + spread * 0.24f);
            switch (moduleVariant % 5u) {
            case 0u:
                outL = inL * (1.0f + organic * modDepth);
                outR = inR * (1.0f - organic * modDepth);
                break;
            case 1u: {
                const float ring = std::sin(phase * (1.15f + tone * 2.4f));
                outL = inL * (1.0f - modDepth) + inL * ring * modDepth;
                outR = inR * (1.0f - modDepth) + inR * ring * modDepth;
                break;
            }
            case 2u:
                outL = inL + random * depth * 0.003f * (0.15f + envelope);
                outR = inR - random * depth * 0.003f * (0.15f + envelope);
                break;
            case 3u:
                outL = inL + heldNoise * modDepth;
                outR = inR - heldNoise * modDepth;
                break;
            default:
                outL = inL * (1.0f - wet * 0.18f) + tapL * wet * 0.42f;
                outR = inR * (1.0f - wet * 0.18f) + tapR * wet * 0.42f;
                break;
            }
            break;
        }
        }

        // Bounded feedback is kept small to prevent runaway delay energy.
        delayL[write] = finiteClamp(inL + tapL * (0.12f + depth * 0.28f));
        delayR[write] = finiteClamp(inR + tapR * (0.12f + depth * 0.28f));
        write = (write + 1u) % delayCapacity;

        buffer.left[frame] = finiteClamp(inL + (outL - inL) * wet);
        buffer.right[frame] = finiteClamp(inR + (outR - inR) * wet);
        previousL = inL;
        previousR = inR;
    }
    error.clear();
    return true;
}

} // namespace

const std::array<LiveHumanizerDescriptor, 133>& liveHumanizerCatalog() noexcept {
    return kCatalog;
}

const LiveHumanizerDescriptor* findLiveHumanizer(std::string_view idOrName) noexcept {
    const auto found = std::find_if(kCatalog.begin(), kCatalog.end(), [&](const auto& item) {
        return item.id == idOrName || item.name == idOrName;
    });
    return found == kCatalog.end() ? nullptr : &*found;
}

std::string_view liveHumanizerFamilyName(LiveHumanizerFamily family) noexcept {
    switch (family) {
    case LiveHumanizerFamily::Timing: return "Timing & Rhythm";
    case LiveHumanizerFamily::Pitch: return "Pitch & Intonation";
    case LiveHumanizerFamily::Dynamics: return "Dynamics & Transients";
    case LiveHumanizerFamily::Saturation: return "Saturation & Tape";
    case LiveHumanizerFamily::Filter: return "Filters & Timbre";
    case LiveHumanizerFamily::Space: return "Space & Rooms";
    case LiveHumanizerFamily::Modulation: return "Modulation & Psychoacoustics";
    }
    return "Unknown";
}

bool processLiveHumanizer(AudioSuiteBuffer& buffer, std::string_view idOrName,
                          const LiveHumanizerParameters& parameters,
                          std::string& error) {
    const auto* descriptor = findLiveHumanizer(idOrName);
    if (!descriptor) {
        error = "VSH-E0003: unknown humanizer module: " + std::string(idOrName);
        return false;
    }
    AudioSuiteBuffer candidate = buffer;
    if (!processOne(candidate, *descriptor, parameters, error)) return false;
    buffer = std::move(candidate);
    return true;
}

bool processLiveHumanizerChain(AudioSuiteBuffer& buffer,
                               const std::vector<LiveHumanizerChainItem>& chain,
                               std::string& error) {
    if (!buffer.valid()) {
        error = "VSH-E0001: invalid or oversized stereo buffer";
        return false;
    }
    AudioSuiteBuffer candidate = buffer;
    for (const auto& step : chain) {
        const auto* descriptor = findLiveHumanizer(step.moduleId);
        if (!descriptor) {
            error = "VSH-E0003: unknown humanizer module: " + step.moduleId;
            return false;
        }
        if (!processOne(candidate, *descriptor, step.parameters, error)) return false;
    }
    buffer = std::move(candidate);
    error.clear();
    return true;
}

} // namespace ventu
