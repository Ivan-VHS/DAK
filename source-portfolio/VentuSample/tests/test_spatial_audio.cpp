#include "spatial_audio.hpp"

#include <array>
#include <cassert>
#include <cmath>
#include <limits>
#include <vector>

namespace {
bool near(double first, double second, double tolerance = 1.0e-5) {
    return std::abs(first - second) <= tolerance;
}

void test_center_pan_is_equal_power() {
    const std::array<float, 2> source{0.5f, -0.25f};
    const ventu::SpatialAudioVoice voice{
        source, {0.0, 0.0, 1.0}, 1.0, 1.0, 10.0, 1.0, true
    };
    std::array<float, 4> output{};
    ventu::SpatialAudioMixReport report;
    const auto status = ventu::mixSpatialAudio(
        std::span<const ventu::SpatialAudioVoice>(&voice, 1u),
        {}, 2u, output, report
    );
    assert(status == ventu::SpatialAudioStatus::Ok);
    assert(near(output[0], output[1]));
    assert(near(output[2], output[3]));
    assert(near(output[0], 0.5 / std::sqrt(2.0)));
    assert(report.frames_processed == 2u && report.voices_mixed == 1u);
    assert(report.peak > 0.0 && report.rms > 0.0);
}

void test_left_and_right_positions_pan_to_the_expected_channel() {
    const std::array<float, 1> source{0.5f};
    std::array<float, 2> output{};
    ventu::SpatialAudioMixReport report;
    ventu::SpatialAudioVoice voice{
        source, {-1.0, 0.0, 0.0}, 1.0, 1.0, 10.0, 1.0, true
    };
    assert(ventu::mixSpatialAudio(
        std::span<const ventu::SpatialAudioVoice>(&voice, 1u),
        {}, 1u, output, report
    ) == ventu::SpatialAudioStatus::Ok);
    assert(near(output[0], 0.5));
    assert(near(output[1], 0.0));

    voice.position.x = 1.0;
    assert(ventu::mixSpatialAudio(
        std::span<const ventu::SpatialAudioVoice>(&voice, 1u),
        {}, 1u, output, report
    ) == ventu::SpatialAudioStatus::Ok);
    assert(near(output[0], 0.0));
    assert(near(output[1], 0.5));
}

void test_distance_attenuation_and_zero_padding() {
    const std::array<float, 1> source{0.5f};
    const ventu::SpatialAudioVoice voice{
        source, {0.0, 0.0, 10.0}, 1.0, 1.0, 10.0, 1.0, true
    };
    std::array<float, 4> output{9.0f, 9.0f, 9.0f, 9.0f};
    ventu::SpatialAudioMixReport report;
    assert(ventu::mixSpatialAudio(
        std::span<const ventu::SpatialAudioVoice>(&voice, 1u),
        {}, 2u, output, report
    ) == ventu::SpatialAudioStatus::Ok);
    assert(near(output[0], 0.5 / 10.0 / std::sqrt(2.0)));
    assert(near(output[1], output[0]));
    assert(near(output[2], 0.0) && near(output[3], 0.0));
}

void test_invalid_voice_does_not_mutate_output() {
    std::array<float, 2> bad_source{
        0.25f, std::numeric_limits<float>::quiet_NaN()
    };
    const ventu::SpatialAudioVoice voice{
        bad_source, {0.0, 0.0, 1.0}, 1.0, 1.0, 10.0, 1.0, true
    };
    std::array<float, 2> output{0.125f, -0.25f};
    const auto before = output;
    ventu::SpatialAudioMixReport report;
    assert(ventu::mixSpatialAudio(
        std::span<const ventu::SpatialAudioVoice>(&voice, 1u),
        {}, 1u, output, report
    ) == ventu::SpatialAudioStatus::InvalidArgument);
    assert(output == before);
    assert(report.frames_processed == 0u);
}

void test_capacity_and_clipping() {
    const std::array<float, 1> source{1.0f};
    const ventu::SpatialAudioVoice voice{
        source, {0.0, 0.0, 1.0}, 8.0, 1.0, 10.0, 1.0, true
    };
    std::array<float, 2> output{};
    ventu::SpatialAudioMixReport report;
    const std::array<ventu::SpatialAudioVoice, 2> voices{voice, voice};
    assert(ventu::mixSpatialAudio(voices, {}, 1u, output, report) ==
           ventu::SpatialAudioStatus::Ok);
    assert(output[0] == 1.0f && output[1] == 1.0f);
    assert(report.peak == 1.0);

    std::vector<ventu::SpatialAudioVoice> too_many(
        ventu::kSpatialAudioMaxVoices + 1u, voice
    );
    assert(ventu::mixSpatialAudio(too_many, {}, 1u, output, report) ==
           ventu::SpatialAudioStatus::CapacityExceeded);
}

} // namespace

int main() {
    test_center_pan_is_equal_power();
    test_left_and_right_positions_pan_to_the_expected_channel();
    test_distance_attenuation_and_zero_padding();
    test_invalid_voice_does_not_mutate_output();
    test_capacity_and_clipping();
    return 0;
}
