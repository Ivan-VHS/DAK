#pragma once

#include <algorithm>
#include <cmath>

namespace ventu {

enum class OscillatorWaveform { Sine, Saw, Square };

/* Stateful offline PolyBLEP oscillator; phase is measured in cycles. */
class PolyBlepOscillator {
public:
    explicit PolyBlepOscillator(double sampleRate) noexcept : sampleRate_(sampleRate) {}

    void reset(double phaseCycles = 0.0) noexcept {
        phase_ = std::isfinite(phaseCycles)
            ? phaseCycles - std::floor(phaseCycles) : 0.0;
    }

    double nextSample(double frequencyHz, OscillatorWaveform waveform,
                      double pulseWidth = 0.5) noexcept {
        if (!std::isfinite(sampleRate_) || sampleRate_ < 8000.0 ||
            sampleRate_ > 192000.0 || !std::isfinite(frequencyHz) ||
            frequencyHz <= 0.0 || frequencyHz >= sampleRate_ * 0.48) return 0.0;

        const double increment = frequencyHz / sampleRate_;
        double value = 0.0;
        switch (waveform) {
        case OscillatorWaveform::Sine:
            value = std::sin(2.0 * kPi * phase_);
            break;
        case OscillatorWaveform::Saw:
            value = 2.0 * phase_ - 1.0 - polyBlep(phase_, increment);
            break;
        case OscillatorWaveform::Square: {
            const double width = std::clamp(pulseWidth, 0.05, 0.95);
            value = phase_ < width ? 1.0 : -1.0;
            value += polyBlep(phase_, increment);
            double shifted = phase_ - width;
            if (shifted < 0.0) shifted += 1.0;
            value -= polyBlep(shifted, increment);
            break;
        }
        }
        phase_ += increment;
        if (phase_ >= 1.0) phase_ -= std::floor(phase_);
        return value;
    }

private:
    static constexpr double kPi = 3.14159265358979323846;
    static double polyBlep(double phase, double increment) noexcept {
        if (phase < increment) {
            const double t = phase / increment;
            return t + t - t * t - 1.0;
        }
        if (phase > 1.0 - increment) {
            const double t = (phase - 1.0) / increment;
            return t * t + t + t + 1.0;
        }
        return 0.0;
    }

    double sampleRate_{0.0};
    double phase_{0.0};
};

} // namespace ventu
