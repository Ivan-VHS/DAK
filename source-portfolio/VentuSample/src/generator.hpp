#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace ventu {

struct MasteringOptions;

enum class Style {
    BoomBap, EastCoast, HarlemDipTrap, GUnit, ModernTrap, AtlantaTrap,
    UKDrill, UKGrime, Memphis, JazzRap, Gfunk, BoomTrap, CrippleTrill,
    BillionaireGoldenEra
};
enum class Target { FullLoop, Melody, Drums, Bass, OneShotKit };
enum class Scale { NaturalMinor, HarmonicMinor, Dorian, Phrygian, Major, MinorPentatonic };
enum class Sampler { Clean, MPC2500, MPC3000XL, MPC5000 };
enum class Timbre { Keys, Bell, Pluck, Organ, Brass, Strings, Procedural };

enum class SeedDomain : std::uint32_t {
    Pattern = 0xA341316Cu,
    Pitch = 0xC8013EA4u,
    Envelope = 0xAD90777Du,
    Noise = 0x7E95761Eu,
    Modulation = 0x9E3779B9u,
    Jitter = 0xD1B54A35u,
    AudioEnhancement = 0x6A09E667u,
    Instrument = 0x94D049BBu,
};

struct Parameters {
    Style style{Style::EastCoast};
    Target target{Target::FullLoop};
    Scale scale{Scale::NaturalMinor};
    Sampler sampler{Sampler::MPC3000XL};
    Timbre timbre{Timbre::Keys};
    int bpm{93};
    int rootNote{0};
    int bars{4};
    int variations{8};
    int seed{2500};
    int swingPercent{58};
    int densityPercent{64};
    int gritPercent{22};
    int saturationPercent{24};
    int stereoPercent{72};
    int highPassHz{32};
    int lowPassHz{18000};
    int snareOffsetMs{15};
    int sampleRate{44100};
    std::string sourceSamplePath;
    std::string proceduralInstrumentPath;
    int sourceMixPercent{65};
    int sourcePitchSemitones{0};
    int sourceChopSteps{4}; // chops per bar: 4, 8, 16 or 32
    double busCompressionRatio{4.0};
    bool tpdfDither{false};
    bool exportMidi{false};
    bool normalizePeak{false};
    double targetPeakDbfs{-1.0};
    bool tripletRolls{true};
    bool microHumanize{true};
    bool vinylDust{false};
    bool stochasticEnabled{false};
    int stochasticIntensityPercent{45};
    int stochasticTriggerMode{0}; // 0=file, 1=fixed blocks, 2=scheduled musical onsets
    int stochasticTopology{2}; // 0=serial, 1=parallel, 2=hybrid
    std::uint32_t stochasticPluginMask{0xFFu}; // bit per registered stochastic effect
    bool strictGenreContract{false};
    bool masteringEnabled{false};
    bool livingEnhancementEnabled{false};
    int livingWarmthPercent{35};
    int livingTransientPunchPercent{25};
    int livingStereoWidthPercent{45};
    int livingDeHarshPercent{30};
};

enum class WavSampleFormat : std::uint8_t { Pcm16, Pcm24, Float32 };

enum class MidiPart : std::uint8_t { Drums, Bass, Melody };

/*
 * Canonical offline MIDI event shared by the generator and MIDI exporter.
 * frame is the single time coordinate; part selects the export track while
 * channel preserves the generator-side channel contract.
 */
struct MidiNoteEvent {
    std::size_t frame{0};
    std::size_t durationFrames{1};
    int note{60};
    int velocity{80};
    std::uint8_t channel{1};
    MidiPart part{MidiPart::Melody};
};

struct AudioBuffer {
    int sampleRate{44100};
    int channels{2};
    std::vector<float> samples;
    /* Scheduled musical onsets; not inferred from imported audio or noise. */
    std::vector<std::size_t> eventFrames;
    std::vector<MidiNoteEvent> midiNotes;
    std::size_t frames() const noexcept { return samples.size() / static_cast<std::size_t>(channels); }
};

struct AudioStats {
    double peak{0.0};
    double interSamplePeakEstimate{0.0};
    double rms{0.0};
    double crestDb{0.0};
    double leftRms{0.0};
    double rightRms{0.0};
    double stereoCorrelation{0.0};
};

struct WavExportOptions {
    bool normalizePeak{false};
    double targetPeakDbfs{-1.0};
    bool tpdfDither{false};
    std::uint32_t ditherSeed{0u};
    WavSampleFormat sampleFormat{WavSampleFormat::Pcm16};
    bool normalizeTruePeak{false};
};

struct WavExportMetadata {
    bool normalized{false};
    bool normalizationSkipped{false};
    std::uint32_t ditherSeed{0u};
    bool mastered{false};
    double inputTruePeakDbtp{-240.0};
    double outputTruePeakDbtp{-240.0};
    double maxGainReductionDb{0.0};
    double inputDcOffset{0.0};
    double outputDcOffset{0.0};
};

struct CadenceStats {
    bool valid{false};
    bool analyzed{false};
    std::size_t eventCount{0};
    std::size_t onGridCount{0};
    std::size_t offGridCount{0};
    double meanDeviationMs{0.0};
    double maxDeviationMs{0.0};
    double gridAccuracyPercent{0.0};
    std::string error;
};

using ProgressCallback = std::function<void(std::size_t completed, std::size_t total)>;

struct BatchResult {
    std::vector<std::filesystem::path> files;
    std::vector<std::filesystem::path> midiFiles;
    std::vector<CadenceStats> cadence;
    std::size_t completedFiles{0};
    std::size_t totalFiles{0};
    bool cancelled{false};
    std::string error;
    explicit operator bool() const noexcept { return error.empty() && !cancelled && !files.empty(); }
};

std::string toString(Style value);
std::string toString(Target value);
std::string toString(Scale value);
std::string toString(Sampler value);
std::string toString(Timbre value);
std::uint32_t deriveSeed(std::uint32_t masterSeed, int variation, SeedDomain domain) noexcept;
std::string validate(const Parameters& parameters);
AudioBuffer loadWave(const std::filesystem::path& path, std::string& error);
AudioBuffer render(const Parameters& parameters, int variation, const std::string& oneShot = {},
                   const AudioBuffer* sourceSample = nullptr);
CadenceStats analyzeCadence(const AudioBuffer& audio, int bpm, int swingPercent,
                            double toleranceMs = 3.0);
AudioStats measure(const AudioBuffer& audio);
bool writeWave(const std::filesystem::path& path, const AudioBuffer& audio, std::string& error,
               const WavExportOptions& options = {}, WavExportMetadata* metadata = nullptr);
bool writeMidi(const std::filesystem::path& path, const AudioBuffer& audio,
               int bpm, std::string& error);
BatchResult generatePack(
    const Parameters& parameters,
    const std::filesystem::path& outputDirectory,
    const std::atomic_bool* cancelRequested = nullptr,
    ProgressCallback progress = {}
);
BatchResult generatePack(
    const Parameters& parameters,
    const std::filesystem::path& outputDirectory,
    const AudioBuffer* sourceSample,
    const MasteringOptions& masteringOptions,
    const std::atomic_bool* cancelRequested = nullptr,
    ProgressCallback progress = {}
);

} // namespace ventu
