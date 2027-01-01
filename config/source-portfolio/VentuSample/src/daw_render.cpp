#include "daw_render.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <vector>

namespace ventu::daw {

OfflineRenderResult renderOffline(const Project& project, const OfflineRenderOptions& options) {
    OfflineRenderResult result;
    const auto validation = validateProject(project);
    if (!validation.valid()) {
        result.error = validation.errors.front();
        return result;
    }
    if (options.blockFrames == 0u || options.blockFrames > kMaxBlockFrames) {
        result.error = "offline render block must be between 1 and 8192 frames";
        return result;
    }

    std::uint64_t endFrame = 0u;
    for (const auto& track : project.tracks) {
        for (const auto& clip : track.clips) {
            const auto clipEnd = clip.positionFrames + static_cast<std::uint64_t>(clip.lengthFrames);
            endFrame = std::max(endFrame, clipEnd);
        }
    }
    if (endFrame == 0u) {
        result.error = "project contains no audio clips to render";
        return result;
    }
    if (endFrame > kMaxAudioFrames) {
        result.error = "offline render exceeds the 20-million-frame project limit";
        return result;
    }

    AudioEngine engine;
    if (!engine.prepare(project, options.blockFrames, &result.error)) return result;

    std::size_t totalTailFrames = engine.masterInsertTailFrames();
    if (totalTailFrames == std::numeric_limits<std::size_t>::max()) {
        result.error = "offline bounce cannot automatically bound an infinite master-insert tail";
        return result;
    }
    for (const auto& track : project.tracks) {
        const auto tail = engine.trackInsertTailFrames(track.id);
        if (tail == std::numeric_limits<std::size_t>::max() ||
            tail > std::numeric_limits<std::size_t>::max() - totalTailFrames) {
            result.error = "offline bounce cannot automatically bound an infinite or overflowing track-insert tail";
            return result;
        }
        totalTailFrames += tail;
    }
    if (totalTailFrames > static_cast<std::size_t>(kMaxAudioFrames) ||
        endFrame > static_cast<std::uint64_t>(kMaxAudioFrames - totalTailFrames)) {
        result.error = "offline render including insert tails exceeds the 20-million-frame limit";
        return result;
    }
    endFrame += static_cast<std::uint64_t>(totalTailFrames);

    result.audio.sampleRate = static_cast<int>(project.sampleRate);
    result.audio.channels = 2;
    const auto frameCount = static_cast<std::size_t>(endFrame);
    result.audio.samples.assign(frameCount * 2u, 0.0f);

    if (!engine.start()) {
        result.error = "audio engine could not start offline rendering";
        return result;
    }

    std::vector<float> block(options.blockFrames * 2u, 0.0f);
    std::size_t renderedFrames = 0u;
    while (renderedFrames < frameCount) {
        const auto count = std::min(options.blockFrames, frameCount - renderedFrames);
        if (!engine.renderBlock(block.data(), count)) {
            engine.stop();
            result.error = "audio engine failed while rendering a block";
            result.audio.samples.clear();
            return result;
        }
        std::copy_n(block.data(), count * 2u,
                    result.audio.samples.data() + static_cast<std::ptrdiff_t>(renderedFrames * 2u));
        renderedFrames += count;
    }
    engine.stop();

    result.mastering = masterAudio(result.audio, options.mastering);
    if (!result.mastering.valid) {
        result.error = "mastering failed: " + result.mastering.message;
        result.audio.samples.clear();
        return result;
    }
    result.valid = true;
    return result;
}

bool renderOfflineToWave(const Project& project, const std::filesystem::path& path,
                         const OfflineRenderOptions& options, std::string& error,
                         const WavExportOptions& wavOptions,
                         WavExportMetadata* wavMetadata,
                         MasteringReport* masteringReport) {
    auto rendered = renderOffline(project, options);
    if (!rendered.valid) {
        error = rendered.error;
        return false;
    }
    if (!writeWave(path, rendered.audio, error, wavOptions, wavMetadata)) return false;

    if (wavMetadata != nullptr && rendered.mastering.processed) {
        wavMetadata->mastered = true;
        wavMetadata->inputTruePeakDbtp = rendered.mastering.inputTruePeakDbtp;
        wavMetadata->outputTruePeakDbtp = rendered.mastering.outputTruePeakDbtp;
        wavMetadata->maxGainReductionDb = rendered.mastering.maxGainReductionDb;
        wavMetadata->inputDcOffset = rendered.mastering.inputDcOffset;
        wavMetadata->outputDcOffset = rendered.mastering.outputDcOffset;
    }
    if (masteringReport != nullptr) *masteringReport = rendered.mastering;
    return true;
}

} // namespace ventu::daw
