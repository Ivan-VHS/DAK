#include "noi/studio_core.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <sstream>
#include <tuple>

namespace noi::native {
namespace {

constexpr std::int64_t kMaxFrame = 10'000'000;
constexpr std::size_t kMaxSamples = 2'000'000;

[[nodiscard]] std::int64_t round_positive(double value) {
    if (!std::isfinite(value) || value < 0.0 ||
        value > static_cast<double>(std::numeric_limits<std::int64_t>::max() / 2)) {
        throw std::invalid_argument("time value is outside the supported range");
    }
    return static_cast<std::int64_t>(std::floor(value + 0.5));
}

[[nodiscard]] double curve(double amount, Interpolation mode) {
    switch (mode) {
    case Interpolation::Hold:
        return 0.0;
    case Interpolation::Linear:
        return amount;
    case Interpolation::EaseIn:
        return amount * amount;
    case Interpolation::EaseOut:
        return 1.0 - (1.0 - amount) * (1.0 - amount);
    case Interpolation::EaseInOut:
        return amount * amount * (3.0 - 2.0 * amount);
    }
    return amount;
}

[[nodiscard]] std::size_t histogram_bin(std::uint8_t value, std::size_t bins) {
    return std::min(bins - 1, static_cast<std::size_t>(value) * bins / 256);
}

} // namespace

bool RationalRate::valid() const noexcept {
    return numerator > 0 && denominator > 0;
}

double RationalRate::value() const noexcept {
    return valid() ? static_cast<double>(numerator) / static_cast<double>(denominator) : 0.0;
}

std::string format_timecode(double seconds, RationalRate fps, bool drop_frame) {
    if (!fps.valid() || !std::isfinite(seconds) || seconds < 0.0) {
        throw std::invalid_argument("timecode requires a positive frame rate and non-negative time");
    }
    const double rate = fps.value();
    const auto nominal = static_cast<std::int64_t>(std::llround(rate));
    if (nominal <= 0 || nominal > 1000) {
        throw std::invalid_argument("unsupported frame rate");
    }

    std::int64_t frame_number = round_positive(seconds * rate);
    std::int64_t drop_count = 0;
    std::int64_t frames_per_ten_minutes = 0;
    char separator = ':';
    if (drop_frame && std::abs(rate - (30000.0 / 1001.0)) < 0.01) {
        drop_count = 2;
        frames_per_ten_minutes = 17'982;
        separator = ';';
    } else if (drop_frame && std::abs(rate - (60000.0 / 1001.0)) < 0.01) {
        drop_count = 4;
        frames_per_ten_minutes = 35'964;
        separator = ';';
    }

    if (drop_count > 0) {
        const std::int64_t blocks = frame_number / frames_per_ten_minutes;
        const std::int64_t remainder = frame_number % frames_per_ten_minutes;
        const std::int64_t minute_labels = remainder / (nominal * 60);
        frame_number += blocks * drop_count * 9 + drop_count * std::min<std::int64_t>(9, minute_labels);
    }

    const std::int64_t frames_per_hour = nominal * 60 * 60;
    const std::int64_t frames_per_minute = nominal * 60;
    const auto hours = frame_number / frames_per_hour;
    frame_number %= frames_per_hour;
    const auto minutes = frame_number / frames_per_minute;
    frame_number %= frames_per_minute;
    const auto whole_seconds = frame_number / nominal;
    const auto frames = frame_number % nominal;

    std::ostringstream stream;
    stream << std::setfill('0') << std::setw(2) << hours << ':'
           << std::setw(2) << minutes << ':' << std::setw(2) << whole_seconds
           << separator << std::setw(2) << frames;
    return stream.str();
}

double evaluate_keyframes(std::span<const Keyframe> keyframes, std::int64_t frame, Interpolation fallback) {
    if (frame < 0 || frame > kMaxFrame) {
        throw std::invalid_argument("frame is outside the supported range");
    }
    if (keyframes.empty()) {
        throw std::invalid_argument("at least one keyframe is required");
    }

    std::vector<Keyframe> ordered(keyframes.begin(), keyframes.end());
    for (const auto& key : ordered) {
        if (key.frame < 0 || key.frame > kMaxFrame || !std::isfinite(key.value)) {
            throw std::invalid_argument("keyframe is malformed or outside the supported range");
        }
    }
    std::stable_sort(ordered.begin(), ordered.end(), [](const Keyframe& left, const Keyframe& right) {
        return left.frame < right.frame;
    });
    // Keep the final key for duplicate frame numbers, so edits have deterministic precedence.
    std::vector<Keyframe> unique;
    unique.reserve(ordered.size());
    for (const auto& key : ordered) {
        if (!unique.empty() && unique.back().frame == key.frame) {
            unique.back() = key;
        } else {
            unique.push_back(key);
        }
    }
    if (frame <= unique.front().frame) {
        return unique.front().value;
    }
    if (frame >= unique.back().frame) {
        return unique.back().value;
    }

    const auto right = std::upper_bound(unique.begin(), unique.end(), frame,
                                        [](std::int64_t target, const Keyframe& key) {
                                            return target < key.frame;
                                        });
    const auto left = std::prev(right);
    const auto span = right->frame - left->frame;
    if (span <= 0) {
        return left->value;
    }
    const double amount = static_cast<double>(frame - left->frame) / static_cast<double>(span);
    const auto mode = left->interpolation.value_or(fallback);
    const double eased = curve(amount, mode);
    return left->value + (right->value - left->value) * eased;
}

ScopeSummary analyze_rgb_samples(std::span<const Rgb8> samples, std::size_t bins,
                                 std::size_t waveform_columns, std::size_t vectorscope_size) {
    if (samples.empty() || samples.size() > kMaxSamples || bins < 8 || bins > 256 ||
        waveform_columns < 8 || waveform_columns > 512 || vectorscope_size < 8 || vectorscope_size > 128) {
        throw std::invalid_argument("RGB samples or scope dimensions are outside the supported range");
    }

    ScopeSummary result;
    result.red_histogram.assign(bins, 0);
    result.green_histogram.assign(bins, 0);
    result.blue_histogram.assign(bins, 0);
    result.luma_histogram.assign(bins, 0);
    result.waveform_min.assign(waveform_columns, 1.0);
    result.waveform_max.assign(waveform_columns, 0.0);
    result.waveform_samples.assign(waveform_columns, 0);
    result.vectorscope_size = vectorscope_size;
    result.vectorscope_density.assign(vectorscope_size * vectorscope_size, 0);
    result.sample_count = static_cast<std::uint64_t>(samples.size());

    for (std::size_t index = 0; index < samples.size(); ++index) {
        const auto& pixel = samples[index];
        const double red = static_cast<double>(pixel.red) / 255.0;
        const double green = static_cast<double>(pixel.green) / 255.0;
        const double blue = static_cast<double>(pixel.blue) / 255.0;
        const double luma = 0.2126 * red + 0.7152 * green + 0.0722 * blue;
        const auto luma_byte = static_cast<std::uint8_t>(std::clamp(std::lround(luma * 255.0), 0L, 255L));
        ++result.red_histogram[histogram_bin(pixel.red, bins)];
        ++result.green_histogram[histogram_bin(pixel.green, bins)];
        ++result.blue_histogram[histogram_bin(pixel.blue, bins)];
        ++result.luma_histogram[histogram_bin(luma_byte, bins)];

        const auto column = std::min(waveform_columns - 1, index * waveform_columns / samples.size());
        result.waveform_min[column] = std::min(result.waveform_min[column], luma);
        result.waveform_max[column] = std::max(result.waveform_max[column], luma);
        ++result.waveform_samples[column];

        const double u = std::clamp(0.5 + (blue - luma) * 0.565, 0.0, 1.0);
        const double v = std::clamp(0.5 + (red - luma) * 0.713, 0.0, 1.0);
        const auto x = std::min(vectorscope_size - 1, static_cast<std::size_t>(u * vectorscope_size));
        const auto y = std::min(vectorscope_size - 1, static_cast<std::size_t>(v * vectorscope_size));
        ++result.vectorscope_density[y * vectorscope_size + x];
    }
    return result;
}

} // namespace noi::native
