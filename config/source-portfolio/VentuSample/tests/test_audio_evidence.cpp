#include "audio_evidence.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::evidence::SignalEvidence validEvidence() {
    ventu::evidence::SignalEvidence evidence;
    evidence.sourceSha256 = std::string(64, 'a');
    evidence.sampleRate = 48000;
    evidence.channels = 2;
    evidence.sampleFormat = ventu::evidence::SampleFormat::Float32;
    evidence.channelLayout = "stereo";
    evidence.frameCount = 96000;
    evidence.windowStart = 0;
    evidence.windowFrames = 48000;
    evidence.transformId = "rms.peak.v1";
    evidence.normalization = "none";
    evidence.measurementState = ventu::evidence::MeasurementState::Measured;
    evidence.peak = 0.75;
    evidence.rms = 0.25;
    return evidence;
}
}

int main() {
    std::string error;
    auto evidence = validEvidence();
    require(ventu::evidence::validate(evidence, error), "valid stereo evidence must pass");
    const auto first = ventu::evidence::canonicalJson(evidence, error);
    require(!first.empty() && error.empty(), "valid evidence should serialize");
    require(first.find("\"universal_claim\":false") != std::string::npos,
            "measurement must not imply a universal claim");
    require(first == ventu::evidence::canonicalJson(evidence, error),
            "canonical serialization must be deterministic");

    auto bad = evidence;
    bad.sourceSha256 = "short";
    require(!ventu::evidence::validate(bad, error), "malformed source digest must be rejected");

    bad = evidence;
    bad.channels = 1;
    require(!ventu::evidence::validate(bad, error), "channel/layout mismatch must be rejected");

    bad = evidence;
    bad.windowStart = bad.frameCount;
    require(!ventu::evidence::validate(bad, error), "empty/out-of-range analysis window must be rejected");

    bad = evidence;
    bad.windowStart = bad.frameCount - 10;
    bad.windowFrames = 11;
    require(!ventu::evidence::validate(bad, error), "analysis window overflow must be rejected");

    bad = evidence;
    bad.rms = 0.8;
    require(!ventu::evidence::validate(bad, error), "RMS greater than peak must be rejected");

    bad = evidence;
    bad.peak = std::nan("");
    require(!ventu::evidence::validate(bad, error), "NaN measurement must be rejected");

    bad = evidence;
    bad.transformId = "../external";
    require(!ventu::evidence::validate(bad, error), "untrusted transform identifier must be rejected");

    bad = evidence;
    bad.sampleRate = 384000;
    require(!ventu::evidence::validate(bad, error), "unsupported sample rate must be rejected");

    std::cout << "VentuSample audio evidence tests passed.\n";
    return 0;
}
