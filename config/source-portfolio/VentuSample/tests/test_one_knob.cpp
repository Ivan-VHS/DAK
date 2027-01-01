#include "one_knob.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {
void check(bool ok, const char* message) {
    if (!ok) { std::cerr << message << '\n'; std::exit(1); }
}
ventu::AudioBuffer tone(float level = 0.75F, int seconds = 1) {
    ventu::AudioBuffer audio;
    audio.sampleRate = 48000;
    audio.channels = 2;
    audio.samples.resize(static_cast<std::size_t>(48000 * seconds) * 2);
    for (std::size_t frame = 0; frame < static_cast<std::size_t>(48000 * seconds); ++frame) {
        const double phase = 2.0 * 3.141592653589793 * 997.0 *
                             static_cast<double>(frame) / 48000.0;
        const float value = static_cast<float>(level * std::sin(phase));
        audio.samples[frame * 2] = value;
        audio.samples[frame * 2 + 1] = value;
    }
    return audio;
}
void testProfiles() {
    check(std::string(ventu::oneKnobProfileName(ventu::OneKnobProfile::MixGlue)) == "Mix Glue",
          "profile names are stable");
    check(std::string(ventu::oneKnobProfileName(ventu::OneKnobProfile::MasterFinish)) == "Master Finish",
          "master profile name is stable");
}
void testBypassIsTransparent() {
    auto audio = tone();
    const auto before = audio.samples;
    ventu::OneKnobOptions options;
    options.amount = 0;
    const auto result = ventu::processOneKnob(audio, options);
    check(result.valid && !result.processed, "zero is a valid bypass");
    check(audio.samples == before, "bypass leaves the buffer untouched");
}
void testProcessingAndLimiter() {
    auto a = tone(1.2F);
    auto b = a;
    ventu::OneKnobOptions options;
    options.amount = 80;
    options.profile = ventu::OneKnobProfile::DrumPunch;
    options.loudnessMatch = false;
    const auto first = ventu::processOneKnob(a, options);
    const auto second = ventu::processOneKnob(b, options);
    check(first.valid && first.processed && second.valid, "valid input is processed");
    check(a.samples == b.samples, "rendering is deterministic");
    check(first.outputTruePeakDbtp <= options.truePeakCeilingDbtp + 0.03,
          "true-peak limiter respects the ceiling");
    for (std::size_t i = 0; i < a.samples.size(); i += 2)
        check(a.samples[i] == a.samples[i + 1], "dual-mono input stays linked");
}
void testValidationIsTransactional() {
    auto audio = tone();
    audio.samples[8] = std::numeric_limits<float>::infinity();
    const auto before = audio.samples;
    ventu::OneKnobOptions options;
    options.amount = 50;
    check(!ventu::processOneKnob(audio, options).valid, "non-finite samples are rejected");
    check(audio.samples == before, "failed render does not mutate the source");
    options.amount = 101;
    audio = tone();
    const auto pristine = audio.samples;
    check(!ventu::processOneKnob(audio, options).valid, "amount above range is rejected");
    check(audio.samples == pristine, "invalid controls do not mutate source");
}
void testProfilesDifferAndShortClipsWork() {
    auto glue = tone(0.4F);
    auto punch = glue;
    ventu::OneKnobOptions options;
    options.amount = 90;
    options.loudnessMatch = false;
    options.profile = ventu::OneKnobProfile::MixGlue;
    const auto a = ventu::processOneKnob(glue, options);
    options.profile = ventu::OneKnobProfile::DrumPunch;
    const auto b = ventu::processOneKnob(punch, options);
    check(a.valid && b.valid && glue.samples != punch.samples, "profiles have distinct tone and dynamics");
    auto shortClip = tone(0.1F, 1);
    shortClip.samples.resize(2400 * 2);
    options.amount = 35;
    const auto shortResult = ventu::processOneKnob(shortClip, options);
    check(shortResult.valid && shortResult.processed, "short samples can be post-processed");
    check(!shortResult.inputLufsAvailable, "integrated loudness remains unavailable below its gate");
}
void testStemMixer() {
    ventu::OneKnobStem left;
    left.name = "left";
    left.audio.sampleRate = 48000;
    left.audio.channels = 1;
    left.audio.samples = {0.5F, 0.25F};
    left.pan = -1.0;
    ventu::OneKnobStem right = left;
    right.name = "right";
    right.audio.samples = {0.75F, 0.5F};
    right.pan = 1.0;
    right.startFrame = 2;
    ventu::AudioBuffer mix;
    const auto report = ventu::mixOneKnobStems({left, right}, mix);
    check(report.valid && report.activeStemCount == 2, "stems form a valid mix");
    check(mix.channels == 2 && mix.sampleRate == 48000 && mix.frames() == 4,
          "mix is stereo and includes start offsets");
    check(std::abs(mix.samples[0] - 0.5F) < 1e-6F && std::abs(mix.samples[1]) < 1e-6F,
          "hard-left pan reaches only the left bus");
    check(std::abs(mix.samples[4]) < 1e-6F && std::abs(mix.samples[5] - 0.75F) < 1e-6F,
          "hard-right pan follows its offset");
}
void testSoloMuteAndFailure() {
    ventu::OneKnobStem solo;
    solo.audio.sampleRate = 48000;
    solo.audio.channels = 1;
    solo.audio.samples = {0.25F, 0.25F};
    solo.solo = true;
    auto other = solo;
    other.solo = false;
    other.audio.samples = {0.75F, 0.75F};
    ventu::AudioBuffer mix;
    const auto selected = ventu::mixOneKnobStems({solo, other}, mix);
    check(selected.valid && selected.activeStemCount == 1, "solo isolates a stem");
    check(std::abs(mix.samples[0] - 0.25F / std::sqrt(2.0F)) < 1e-5F,
          "center mono pan uses constant power");
    solo.mute = true;
    const auto fallback = ventu::mixOneKnobStems({solo, other}, mix);
    check(fallback.valid && fallback.activeStemCount == 1, "muted solo cannot silence the whole mix");
    auto bad = other;
    bad.audio.sampleRate = 44100;
    const auto original = mix.samples;
    check(!ventu::mixOneKnobStems({other, bad}, mix).valid, "mixed sample rates are rejected");
    check(mix.samples == original, "failed mix preserves its previous output");
}
}
int main() {
    testProfiles();
    testBypassIsTransparent();
    testProcessingAndLimiter();
    testValidationIsTransactional();
    testProfilesDifferAndShortClipsWork();
    testStemMixer();
    testSoloMuteAndFailure();
    std::cout << "VentuSample ONE tests passed.\n";
    return 0;
}