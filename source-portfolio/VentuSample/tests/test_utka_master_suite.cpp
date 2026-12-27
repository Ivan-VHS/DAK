#include "utka_master_suite.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::shared_ptr<ventu::daw::AudioAsset> makeProgram() {
    auto audio = std::make_shared<ventu::daw::AudioAsset>();
    audio->id = "utka-test-source";
    audio->sampleRate = 48000u;
    audio->channels = 2u;
    constexpr std::size_t frames = 2048u;
    audio->samples.resize(frames * 2u);
    for (std::size_t i = 0u; i < frames; ++i) {
        const double t = static_cast<double>(i) / 48000.0;
        const float low = static_cast<float>(0.25 * std::sin(2.0 * 3.141592653589793 * 85.0 * t));
        const float mid = static_cast<float>(0.12 * std::sin(2.0 * 3.141592653589793 * 440.0 * t));
        const float high = static_cast<float>(0.04 * std::sin(2.0 * 3.141592653589793 * 7200.0 * t));
        const float transient = (i % 257u) < 3u ? 0.18f : 0.0f;
        audio->samples[i * 2u] = low + mid + high + transient;
        audio->samples[i * 2u + 1u] = low + mid * 0.94f + high * 0.86f + transient;
    }
    return audio;
}

void testCatalogAndRanges() {
    using namespace ventu::utka;
    require(effects().size() == 5u, "the native rack must expose exactly five UTKA processors");
    require(genres().size() == 24u, "the native rack must expose all 24 genre presets");
    for (const auto& descriptor : effects()) {
        const auto& specs = parameters(descriptor.effect);
        require(specs.size() == descriptor.parameterCount, "every effect parameter count must match its descriptor");
        auto processor = makeProcessor(descriptor.effect, 4u);
        require(processor->name() == descriptor.name, "processor factory must resolve the requested effect");
        for (std::size_t genre = 0u; genre < genres().size(); ++genre) {
            require(processor->setGenre(genre), "every genre index must be accepted");
            for (std::size_t parameter = 0u; parameter < specs.size(); ++parameter) {
                const double value = processor->parameter(parameter);
                require(std::isfinite(value) && value >= specs[parameter].minimum
                        && value <= specs[parameter].maximum,
                        "genre preset parameters must stay inside each model's legal range");
            }
        }
        require(!processor->setGenre(24u), "out-of-range genre index must be rejected");
        require(!processor->setParameter(specs.size(), 1.0), "out-of-range parameter index must be rejected");
    }
}

void testEachProcessorRunsInsideVentuGraph() {
    using namespace ventu;
    using namespace ventu::daw;
    using namespace ventu::utka;
    for (const auto& descriptor : effects()) {
        Project project;
        project.name = "UTKA processor integration";
        project.sampleRate = 48000u;
        Track track;
        track.id = 1u;
        track.name = "UTKA test track";
        Clip clip;
        clip.id = "utka-clip";
        const auto source = makeProgram();
        clip.lengthFrames = source->frameCount();
        clip.takes.push_back({"utka-take", "Test programme", source, 0u, clip.lengthFrames});
        track.clips.push_back(std::move(clip));
        auto processor = makeProcessor(descriptor.effect, 6u);
        track.inserts.push_back(processor);
        project.tracks.push_back(std::move(track));

        AudioEngine engine;
        std::string error;
        require(engine.prepare(project, 256u, &error), "Ventu graph must prepare with each UTKA insert");
        require(engine.start(), "Ventu graph must start with each UTKA insert");
        std::vector<float> output(512u, 0.0f);
        require(engine.renderBlock(output.data(), 256u), "Ventu graph must render each UTKA insert");
        engine.stop();
        float peak = 0.0f;
        for (const float sample : output) {
            require(std::isfinite(sample), "Ventu output must remain finite after UTKA processing");
            peak = std::max(peak, std::abs(sample));
        }
        require(peak > 0.001f, "UTKA processing must pass programme audio through the Ventu graph");
    }
}

void testMasterProSampleSafetyAndSpaceTail() {
    using namespace ventu::utka;
    auto master = makeProcessor(Effect::MasterPro, 0u);
    std::string error;
    require(master->prepare(48000u, 128u, error), "MasterPro must prepare at 48 kHz");
    std::vector<float> left(128u, 2.0f), right(128u, 1.8f);
    require(master->process(left.data(), right.data(), left.size()), "MasterPro must process an input block");
    const float peak = std::max(*std::max_element(left.begin(), left.end()),
                                *std::max_element(right.begin(), right.end()));
    const double ceiling = std::pow(10.0, -1.0 / 20.0);
    require(peak <= static_cast<float>(ceiling * 0.981 + 0.001),
            "MasterPro must respect its configured sample-peak safety target on this test signal");

    auto space = makeProcessor(Effect::SpaceX, 0u);
    require(space->setParameter(4u, 100.0), "SpaceX delay mix should accept its maximum value");
    require(space->setParameter(5u, 700.0), "SpaceX delay time should accept its maximum value");
    require(space->setParameter(6u, 88.0), "SpaceX feedback should accept its maximum value");
    require(space->prepare(48000u, 128u, error), "SpaceX must allocate its delay and room buffers during prepare");
    require(space->tailFrames() > 48000u * 30u,
            "SpaceX tail reporting must account for a long high-feedback echo");
    require(space->tailFrames() <= 48000u * 60u,
            "SpaceX must keep its reported tail within the 60-second safety bound");
}
} // namespace

int main() {
    testCatalogAndRanges();
    testEachProcessorRunsInsideVentuGraph();
    testMasterProSampleSafetyAndSpaceTail();
    std::cout << "Ventu UTKA Master Suite integration tests passed\n";
    return EXIT_SUCCESS;
}
