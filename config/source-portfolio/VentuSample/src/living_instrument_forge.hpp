#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace ventu {
enum class LivingInstrumentModel : std::uint8_t { PluckedString, BowedString, Reed, Breath, Brass, ModalMetal };
struct LivingInstrumentPatch {
    LivingInstrumentModel model{LivingInstrumentModel::PluckedString};
    std::uint32_t seed{0x6D2B79F5u};
    double brightness{0.58}, damping{0.42}, body{0.62}, breath{0.18};
    double vibratoDepthCents{7.0}, vibratoRateHz{5.1}, driftDepthCents{1.2};
    double stereoSpreadCents{3.0}, releaseSeconds{0.24}, outputGain{0.72};
};
struct LivingInstrumentNote {
    std::size_t startFrame{0u}, durationFrames{1u};
    int midiNote{60}, velocity{96};
    double pan{0.0};
    std::uint32_t seed{0u};
};
struct LivingInstrumentBuffer {
    int sampleRate{44100}, channels{2};
    std::vector<float> samples;
    std::size_t frames() const noexcept {
        return channels > 0 ? samples.size() / static_cast<std::size_t>(channels) : 0u;
    }
};
struct LivingInstrumentReport {
    bool valid{false};
    std::size_t notesRendered{0u}, peakLimitedSamples{0u};
    std::string error;
    explicit operator bool() const noexcept { return valid; }
};
LivingInstrumentPatch forgeLivingInstrument(LivingInstrumentModel model, std::uint32_t seed) noexcept;
std::string validateLivingInstrumentPatch(const LivingInstrumentPatch& patch);
LivingInstrumentReport renderLivingInstrument(const LivingInstrumentPatch& patch,
    const std::vector<LivingInstrumentNote>& notes, int sampleRate, int channels,
    std::size_t frames, LivingInstrumentBuffer& output);
} // namespace ventu
