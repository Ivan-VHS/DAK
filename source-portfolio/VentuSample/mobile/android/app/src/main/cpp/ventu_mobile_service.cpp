#include "ventu_mobile_service.hpp"
#include <cmath>
#include <filesystem>
#include <system_error>

namespace ventu::mobile {
bool renderOffline(const Parameters& request, const std::filesystem::path& output,
                   RenderReceipt& receipt, std::string& error) {
    error.clear();
    receipt = {};
    if (request.bpm < 60 || request.bpm > 190 || request.bars < 1 || request.bars > 8 ||
        request.seed < 0 || request.sampleRate != MobileSampleRate ||
        request.variations != 1 || output.empty()) {
        error = "MOBILE_RENDER_REQUEST_OUT_OF_BOUNDS";
        return false;
    }
    const auto validation = ventu::validate(request);
    if (!validation.empty()) { error = validation; return false; }
    try {
        const auto audio = ventu::render(request, 0);
        if (audio.samples.empty() || audio.frames() == 0u ||
            audio.sampleRate != MobileSampleRate || audio.channels != 2) {
            error = "NATIVE_ENGINE_RETURNED_INVALID_AUDIO";
            return false;
        }
        const auto stats = ventu::measure(audio);
        if (!std::isfinite(stats.peak) || !std::isfinite(stats.rms)) {
            error = "NATIVE_ENGINE_RETURNED_INVALID_METRICS";
            return false;
        }
        std::error_code fsError;
        if (!output.parent_path().empty()) std::filesystem::create_directories(output.parent_path(), fsError);
        if (fsError) { error = "MOBILE_OUTPUT_DIRECTORY_UNAVAILABLE"; return false; }
        if (!ventu::writeWave(output, audio, error)) {
            if (error.empty()) error = "MOBILE_WAV_EXPORT_FAILED";
            return false;
        }
        const auto size = std::filesystem::file_size(output, fsError);
        if (fsError || size <= 44u || size > MaxWavBytes) {
            std::filesystem::remove(output, fsError);
            error = "MOBILE_WAV_SIZE_POLICY_FAILED";
            return false;
        }
        receipt = {output, static_cast<std::uint64_t>(audio.frames()), audio.sampleRate,
                  request.seed, request.bpm, request.bars, stats.peak, stats.rms};
        return true;
    } catch (const std::exception& exception) {
        error = exception.what();
        return false;
    } catch (...) {
        error = "MOBILE_RENDER_UNEXPECTED_FAILURE";
        return false;
    }
}
} // namespace ventu::mobile
