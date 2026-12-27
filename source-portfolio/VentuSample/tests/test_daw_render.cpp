#include "daw_render.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

namespace {
void require(bool value, const char* message) {
    if (!value) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

class FiniteTailInsert final : public ventu::daw::AudioProcessor {
public:
    bool prepare(unsigned rate, std::size_t block, std::string& error) override {
        ready = rate == 48000u && block == 256u;
        if (!ready) error = "unexpected offline tail insert format";
        remaining = 0u;
        return ready;
    }
    bool process(float* left, float* right, std::size_t frames) noexcept override {
        if (!ready) return false;
        for (std::size_t i = 0u; i < frames; ++i) {
            if (std::fabs(left[i]) > 0.000001f || std::fabs(right[i]) > 0.000001f) {
                remaining = 64u;
                tailLevel = 0.2f;
            } else if (remaining > 0u) {
                left[i] = tailLevel;
                right[i] = tailLevel;
                tailLevel *= 0.97f;
                --remaining;
            }
        }
        return true;
    }
    void reset() noexcept override { remaining = 0u; tailLevel = 0.0f; }
    std::size_t latencyFrames() const noexcept override { return 0u; }
    std::size_t tailFrames() const noexcept override { return 64u; }
private:
    bool ready{false};
    std::size_t remaining{0u};
    float tailLevel{0.0f};
};

void testOfflineMasteredBounce() {
    using namespace ventu::daw;
    Project project;
    project.name = "Offline DAW bounce";
    Track track;
    track.id = 1u;
    track.name = "Print source";
    auto source = std::make_shared<AudioAsset>();
    source->id = "loud-sine";
    source->sampleRate = 48000u;
    source->channels = 2u;
    constexpr std::size_t frames = 4800u;
    source->samples.resize(frames * 2u);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const float sample = 1.5f * std::sin(static_cast<float>(2.0 * 3.14159265358979323846 * 440.0 *
                                                               static_cast<double>(frame) / 48000.0));
        source->samples[frame * 2u] = sample;
        source->samples[frame * 2u + 1u] = sample;
    }
    Clip clip;
    clip.id = "print-clip";
    clip.lengthFrames = frames;
    clip.takes.push_back({"print-take", "Loud take", source, 0u, frames});
    track.clips.push_back(std::move(clip));
    track.inserts.push_back(std::make_shared<FiniteTailInsert>());
    project.tracks.push_back(std::move(track));

    OfflineRenderOptions options;
    options.blockFrames = 256u;
    options.mastering.enabled = true;
    options.mastering.removeDc = false;
    options.mastering.highPassHz = 0;
    options.mastering.ceilingDbtp = -1.0;
    options.mastering.lookaheadMs = 3.0;
    options.mastering.releaseMs = 80.0;
    options.mastering.oversampling = 4u;

    const auto result = renderOffline(project, options);
    require(result.valid, "offline DAW bounce and mastering should succeed");
    require(result.audio.sampleRate == 48000 && result.audio.channels == 2,
            "bounce should retain project audio format");
    require(result.audio.samples.size() == (frames + 64u) * 2u, "bounce should include the finite insert tail");
    require(std::fabs(result.audio.samples.back()) > 0.0001f, "finite insert tail should be rendered after the clip ends");
    require(result.mastering.processed, "mastering pass should be recorded in the render result");
    require(result.mastering.maxGainReductionDb > 0.1,
            "true-peak limiter should reduce the deliberately hot source");
    require(result.mastering.outputTruePeakDbtp <= -0.9,
            "mastered bounce should respect its true-peak ceiling");
}
void testOfflineRenderUsesCompRegions() {
    using namespace ventu::daw;
    Project project;
    project.name = "Offline comp render";
    Track track;
    track.id = 1u;
    track.name = "Comp source";

    auto base = std::make_shared<AudioAsset>();
    base->id = "base";
    base->sampleRate = 48000u;
    base->channels = 2u;
    base->samples.assign(256u * 2u, 0.25f);

    auto alternate = std::make_shared<AudioAsset>();
    alternate->id = "alternate";
    alternate->sampleRate = 48000u;
    alternate->channels = 2u;
    alternate->samples.assign(256u * 2u, 0.75f);

    Clip clip;
    clip.id = "comp-clip";
    clip.lengthFrames = 256u;
    clip.takes.push_back({"base-take", "Base", base, 0u, 256u});
    clip.takes.push_back({"alternate-take", "Alternate", alternate, 0u, 256u});
    track.clips.push_back(std::move(clip));
    project.tracks.push_back(std::move(track));
    std::string error;
    require(setCompRegion(project, 1u, "comp-clip", 64u, 128u, 1u, &error),
        "offline comp region should be accepted");

    OfflineRenderOptions options;
    options.blockFrames = 128u;
    const auto result = renderOffline(project, options);
    require(result.valid, "offline render should accept a comped project");
    require(result.audio.samples.size() == 256u * 2u,
        "offline comp render should preserve the clip's frame length");
    require(std::fabs(result.audio.samples[0] - 0.25f) < 0.0001f,
        "offline render should use the base take before the comp region");
    require(std::fabs(result.audio.samples[64u * 2u] - 0.75f) < 0.0001f,
        "offline render should use the alternate take inside the comp region");
    require(std::fabs(result.audio.samples[128u * 2u] - 0.25f) < 0.0001f,
        "offline render should return to the base take after the comp region");
}
void testEmptyProjectRejected() {
    const auto result = ventu::daw::renderOffline(ventu::daw::Project{});
    require(!result.valid && !result.error.empty(), "empty project should not render a silent deliverable");
}
}
int main() {
    testOfflineMasteredBounce();
    testOfflineRenderUsesCompRegions();
    testEmptyProjectRejected();
    std::cout << "Ventu DAW offline render tests passed\n";
    return EXIT_SUCCESS;
}
