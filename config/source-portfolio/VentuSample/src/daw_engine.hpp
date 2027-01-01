#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>
namespace ventu::daw {
inline constexpr std::size_t kMaxTracks=64u, kMaxClipsPerTrack=4096u, kMaxTakesPerClip=64u, kMaxCompRegions=4096u, kMaxAutomationPoints=100000u, kMaxInsertsPerTrack=32u, kMaxAudioFrames=20'000'000u, kMaxBlockFrames=8192u;
using TrackId=std::uint64_t;
struct AudioAsset final { std::string id; unsigned sampleRate{48000u}; unsigned channels{2u}; std::vector<float> samples; [[nodiscard]] std::size_t frameCount() const noexcept; };
enum class TrackKind : std::uint8_t { Audio, Bus, Midi };
enum class AutomationTarget : std::uint8_t { GainDb, Pan };
struct AutomationPoint final { std::uint64_t frame{0u}; float value{0.0f}; };
struct AutomationLane final { AutomationTarget target{AutomationTarget::GainDb}; std::vector<AutomationPoint> points; };
struct Take final { std::string id; std::string name; std::shared_ptr<const AudioAsset> source; std::size_t sourceOffsetFrames{0u}; std::size_t lengthFrames{0u}; };
// Clip-relative comp range: startFrame is inclusive, endFrame is exclusive.
struct CompRegion final { std::size_t startFrame{0u}; std::size_t endFrame{0u}; std::size_t takeIndex{0u}; };
struct Clip final { std::string id; std::uint64_t positionFrames{0u}; std::size_t lengthFrames{0u}; std::vector<Take> takes; std::size_t activeTake{0u}; std::vector<CompRegion> compRegions; };
struct MixerSend final { TrackId targetBusId{0u}; float gainDb{0.0f}; bool preFader{false}; };
class AudioProcessor {
public:
 virtual ~AudioProcessor() = default;
 // Called on the edit thread before graph activation. Allocate all scratch memory here.
 [[nodiscard]] virtual bool prepare(unsigned sampleRate, std::size_t maxBlockFrames, std::string& error) = 0;
 // Called on the render thread. Must be bounded, allocation-free and non-blocking.
 [[nodiscard]] virtual bool process(float* left, float* right, std::size_t frames) noexcept = 0;
 virtual void reset() noexcept = 0;
 [[nodiscard]] virtual std::size_t latencyFrames() const noexcept = 0;
 [[nodiscard]] virtual std::size_t tailFrames() const noexcept = 0;
};
struct Track final { TrackId id{0u}; std::string name; TrackKind kind{TrackKind::Audio}; float gainDb{0.0f}; float pan{0.0f}; bool muted{false}; bool solo{false}; bool armed{false}; TrackId outputBusId{0u}; std::vector<MixerSend> sends; std::vector<Clip> clips; std::vector<AutomationLane> automation; std::vector<std::shared_ptr<AudioProcessor>> inserts; };
struct Project final { std::string name{"Untitled"}; unsigned sampleRate{48000u}; double tempo{120.0}; unsigned numerator{4u}; unsigned denominator{4u}; std::vector<Track> tracks; std::vector<std::shared_ptr<AudioProcessor>> masterInserts; };
struct ValidationReport final { std::vector<std::string> errors; [[nodiscard]] bool valid() const noexcept { return errors.empty(); } };
[[nodiscard]] ValidationReport validateProject(const Project& project);
[[nodiscard]] bool addTrack(Project& project, Track track, std::string* error=nullptr);
[[nodiscard]] bool addTake(Project& project, TrackId trackId, const std::string& clipId, Take take, bool makeActive=true, std::string* error=nullptr);
[[nodiscard]] bool selectTake(Project& project, TrackId trackId, const std::string& clipId, std::size_t takeIndex, std::string* error=nullptr);
// Edit-thread operation; replaces overlapping ranges transactionally and keeps regions sorted.
[[nodiscard]] bool setCompRegion(Project& project, TrackId trackId, const std::string& clipId,
                                 std::size_t startFrame, std::size_t endFrame,
                                 std::size_t takeIndex, std::string* error=nullptr);
[[nodiscard]] bool clearCompRegions(Project& project, TrackId trackId, const std::string& clipId,
                                    std::string* error=nullptr);
struct Meter final { float peak{0.0f}; float rms{0.0f}; };
struct RecordingResult final { TrackId trackId{0u}; Take take; };
class AudioEngine final {
public:
 AudioEngine()=default; ~AudioEngine()=default; AudioEngine(const AudioEngine&)=delete; AudioEngine& operator=(const AudioEngine&)=delete;
 // Prepare only with the device callback stopped; graph scratch memory is allocated here.
 [[nodiscard]] bool prepare(const Project&,std::size_t maxBlockFrames,std::string* error=nullptr);
 void release() noexcept; [[nodiscard]] bool start() noexcept; void stop() noexcept; [[nodiscard]] bool seek(std::uint64_t frame) noexcept;
 [[nodiscard]] bool isPrepared() const noexcept; [[nodiscard]] bool isPlaying() const noexcept; [[nodiscard]] std::uint64_t positionFrames() const noexcept;
 [[nodiscard]] unsigned sampleRate() const noexcept; [[nodiscard]] std::size_t maxBlockFrames() const noexcept; [[nodiscard]] bool setMasterGainDb(float gainDb) noexcept;
 // Interleaved stereo float output; no heap allocation, locks, filesystem or UI calls.
 [[nodiscard]] bool renderBlock(float* output,std::size_t frames) noexcept;
 // Allocate before capture. Stop and join the input callback before finishRecording().
 [[nodiscard]] bool beginRecording(TrackId armedTrackId,std::size_t capacityFrames,std::string* error=nullptr);
 [[nodiscard]] std::size_t captureInput(const float* interleaved,std::size_t frames,unsigned channels) noexcept;
 [[nodiscard]] std::optional<RecordingResult> finishRecording(std::string takeId,std::string takeName,std::string* error=nullptr);
 void cancelRecording() noexcept; [[nodiscard]] std::size_t recordedFrames() const noexcept; [[nodiscard]] bool recordingOverflowed() const noexcept;
 [[nodiscard]] Meter masterMeter() const noexcept; [[nodiscard]] Meter trackMeter(TrackId trackId) const noexcept;
 [[nodiscard]] std::size_t trackInsertLatencyFrames(TrackId trackId) const noexcept; [[nodiscard]] std::size_t trackInsertTailFrames(TrackId trackId) const noexcept;
 [[nodiscard]] std::size_t masterInsertLatencyFrames() const noexcept; [[nodiscard]] std::size_t masterInsertTailFrames() const noexcept;
private:
 struct RuntimeTake { std::shared_ptr<const AudioAsset> source; std::size_t sourceOffsetFrames{0u}; std::size_t lengthFrames{0u}; };
 struct RuntimeClip {
  std::uint64_t positionFrames{0u}; std::size_t lengthFrames{0u};
  std::vector<RuntimeTake> takes; std::size_t activeTake{0u};
  std::vector<CompRegion> compRegions;
 };
 struct RuntimeSend { std::size_t targetIndex{0u}; float gain{1.0f}; bool preFader{false}; };
 struct RuntimeAutomation { AutomationTarget target{AutomationTarget::GainDb}; std::vector<AutomationPoint> points; std::size_t cursor{0u}; };
 struct RuntimeTrack {
  TrackId id{0u}; TrackKind kind{TrackKind::Audio}; float gain{1.0f}; float gainDb{0.0f}; float pan{0.0f}; bool muted{false}; bool solo{false}; bool armed{false}; bool audibleInSolo{true};
  std::size_t outputBusIndex{static_cast<std::size_t>(-1)}; std::vector<RuntimeSend> sends; std::vector<RuntimeClip> clips; std::vector<RuntimeAutomation> automation; std::vector<std::shared_ptr<AudioProcessor>> inserts; std::size_t insertLatencyFrames{0u},insertTailFrames{0u}; std::vector<float> left,right;
 };
 [[nodiscard]] static float automationValue(RuntimeAutomation&,std::uint64_t,float) noexcept;
 void clearMeters() noexcept;
 std::vector<RuntimeTrack> tracks_; std::vector<std::size_t> renderOrder_; std::vector<std::shared_ptr<AudioProcessor>> masterInserts_; std::vector<float> masterLeft_,masterRight_; std::size_t masterInsertLatencyFrames_{0u},masterInsertTailFrames_{0u}; std::size_t maxBlockFrames_{0u}; unsigned sampleRate_{0u};
 std::atomic<bool> prepared_{false},playing_{false}; std::atomic<std::uint64_t> positionFrames_{0u}; bool hasSolo_{false}; std::atomic<float> masterGain_{1.0f};
 std::array<std::atomic<float>,kMaxTracks> trackPeak_{},trackRms_{}; std::atomic<float> masterPeak_{0.0f},masterRms_{0.0f};
 std::vector<float> recordingBuffer_; std::atomic<bool> recording_{false},recordingOverflow_{false}; std::atomic<std::size_t> recordingFrames_{0u}; std::size_t recordingCapacityFrames_{0u}; TrackId recordingTrackId_{0u};
};
} // namespace ventu::daw
