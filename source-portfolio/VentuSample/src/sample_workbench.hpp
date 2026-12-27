#pragma once

#include "audio_suite.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ventu::sample_workbench {

inline constexpr std::size_t MaxSlices = 64u;
inline constexpr std::size_t MaxSequenceSteps = 256u;
inline constexpr std::size_t MaxRenderFrames = 8'000'000u;

enum class ChopMode { Transient, Grid, Micro, Asymmetric };
enum class GrooveLane { Kick, Snare, Hats, Percussion, Sample };

struct GrooveProfile {
    int kickSwingPercent{51};
    int snareSwingPercent{52};
    int hatSwingPercent{58};
    int percussionSwingPercent{57};
    int sampleSwingPercent{56};
    int snareOffsetMs{5};
};

struct ChopOptions {
    ChopMode mode{ChopMode::Transient};
    int bpm{93};
    int bars{1};
    int divisionsPerBar{16};
    int maxSlices{64};
    int minSliceMs{35};
    int microSliceMs{70};
    int zeroCrossingSearchMs{3};
    double sensitivity{0.55};
};

struct Slice { std::size_t startFrame{}; std::size_t endFrame{}; };
struct ChopMap { std::vector<Slice> slices; bool usedTransientFallback{false}; };

struct AnalysisReport {
    std::size_t frames{};
    double durationSeconds{};
    double peakDbfs{-120.0};
    double rmsDbfs{-120.0};
    double crestDb{};
    double first150MsRmsDbfs{-120.0};
    double low20To110HzDbfs{-120.0};
    double mid200To450HzDbfs{-120.0};
    double stereoCorrelation{};
    bool stereoCorrelationValid{false};
    std::vector<std::string> advisories;
};

struct RenderOptions {
    int bpm{93};
    int pitchSemitones{0};
    int gainPercent{100};
    int headroomTargetDbfs{-6};
    bool headroomGuard{true};
    GrooveProfile groove{};
    int attackMs{1};
    int releaseMs{8};
    int highPassHz{0};
    int monoBelowHz{120};
    bool gateEnabled{false};
    int gateSubdivisionsPerBeat{4};
    int gateOpenPercent{70};
    int tapeStopTailPercent{0};
    int halfSpeedBlendPercent{0};
    int halfSpeedHighPassHz{300};
    bool cutOnNext{true};
};

bool analyzeSample(const AudioSuiteBuffer& source, AnalysisReport& report, std::string& error);
bool buildChopMap(const AudioSuiteBuffer& source, const ChopOptions& options, ChopMap& map, std::string& error);
bool renderChopSequence(const AudioSuiteBuffer& source, const ChopMap& map, const std::vector<std::size_t>& sequence, const RenderOptions& options, AudioSuiteBuffer& rendered, std::string& error);
bool applyGatePattern(AudioSuiteBuffer& audio, int bpm, int subdivisionsPerBeat, int openPercent, std::string& error);
bool applyTapeStop(AudioSuiteBuffer& audio, int tailPercent, std::string& error);
bool applyLowEndGuard(AudioSuiteBuffer& audio, int highPassHz, int monoBelowHz, std::string& error);
bool laneOffsetFrames(int sampleRate, int bpm, std::size_t sixteenthStep,
                      GrooveLane lane, const GrooveProfile& profile,
                      std::int64_t& offsetFrames, std::string& error);
const char* toString(ChopMode mode) noexcept;

} // namespace ventu::sample_workbench
