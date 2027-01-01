#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <optional>
#include <string>
#include <vector>

namespace noi::native {

struct RationalRate {
    std::int64_t numerator{0};
    std::int64_t denominator{1};

    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] double value() const noexcept;
};

enum class Interpolation {
    Hold,
    Linear,
    EaseIn,
    EaseOut,
    EaseInOut,
};

struct Keyframe {
    std::int64_t frame{0};
    double value{0.0};
    std::optional<Interpolation> interpolation{};
};

struct Rgb8 {
    std::uint8_t red{0};
    std::uint8_t green{0};
    std::uint8_t blue{0};
};

struct ScopeSummary {
    std::vector<std::uint64_t> red_histogram;
    std::vector<std::uint64_t> green_histogram;
    std::vector<std::uint64_t> blue_histogram;
    std::vector<std::uint64_t> luma_histogram;
    std::vector<double> waveform_min;
    std::vector<double> waveform_max;
    std::vector<std::uint64_t> waveform_samples;
    std::vector<std::uint64_t> vectorscope_density;
    std::size_t vectorscope_size{0};
    std::uint64_t sample_count{0};
};

[[nodiscard]] std::string format_timecode(double seconds, RationalRate fps, bool drop_frame = false);
[[nodiscard]] double evaluate_keyframes(std::span<const Keyframe> keyframes, std::int64_t frame,
                                        Interpolation fallback = Interpolation::Linear);
[[nodiscard]] ScopeSummary analyze_rgb_samples(std::span<const Rgb8> samples,
                                               std::size_t bins = 64,
                                               std::size_t waveform_columns = 64,
                                               std::size_t vectorscope_size = 32);

} // namespace noi::native
