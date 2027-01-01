#pragma once

#include <compare>
#include <cstdint>
#include <limits>

namespace potreby {

// Q24.8 fixed point. One world unit is 256 raw units; simulation code never
// converts world coordinates to floating point.
class Fixed final {
public:
    static constexpr std::int32_t kFractionBits = 8;
    static constexpr std::int32_t kScale = 1 << kFractionBits;

    constexpr Fixed() noexcept = default;
    constexpr Fixed(std::int32_t whole_units) noexcept
        : raw_{saturate(static_cast<std::int64_t>(whole_units) * kScale)} {}

    [[nodiscard]] static constexpr Fixed from_raw(std::int32_t raw) noexcept {
        Fixed value;
        value.raw_ = raw;
        return value;
    }

    [[nodiscard]] static constexpr Fixed from_ratio(std::int32_t numerator,
                                                    std::int32_t denominator) noexcept {
        if (denominator == 0) {
            return from_raw(numerator < 0 ? std::numeric_limits<std::int32_t>::min()
                                          : std::numeric_limits<std::int32_t>::max());
        }
        const auto scaled = static_cast<std::int64_t>(numerator) * kScale;
        return from_raw(saturate(scaled / denominator));
    }

    [[nodiscard]] constexpr std::int32_t raw() const noexcept { return raw_; }
    [[nodiscard]] constexpr std::int32_t whole_units() const noexcept { return raw_ / kScale; }

    friend constexpr Fixed operator+(Fixed lhs, Fixed rhs) noexcept {
        return from_raw(saturate(static_cast<std::int64_t>(lhs.raw_) + rhs.raw_));
    }
    friend constexpr Fixed operator-(Fixed lhs, Fixed rhs) noexcept {
        return from_raw(saturate(static_cast<std::int64_t>(lhs.raw_) - rhs.raw_));
    }
    friend constexpr Fixed operator-(Fixed value) noexcept {
        return from_raw(value.raw_ == std::numeric_limits<std::int32_t>::min()
                            ? std::numeric_limits<std::int32_t>::max()
                            : -value.raw_);
    }
    friend constexpr Fixed operator*(Fixed value, std::int32_t multiplier) noexcept {
        return from_raw(saturate(static_cast<std::int64_t>(value.raw_) * multiplier));
    }
    friend constexpr Fixed operator*(std::int32_t multiplier, Fixed value) noexcept {
        return value * multiplier;
    }
    friend constexpr Fixed operator/(Fixed value, std::int32_t divisor) noexcept {
        if (divisor == 0) {
            return from_raw(value.raw_ < 0 ? std::numeric_limits<std::int32_t>::min()
                                           : std::numeric_limits<std::int32_t>::max());
        }
        return from_raw(value.raw_ / divisor);
    }
    friend constexpr bool operator==(Fixed, Fixed) noexcept = default;
    friend constexpr auto operator<=>(Fixed, Fixed) noexcept = default;

    constexpr Fixed& operator+=(Fixed rhs) noexcept { *this = *this + rhs; return *this; }
    constexpr Fixed& operator-=(Fixed rhs) noexcept { *this = *this - rhs; return *this; }

private:
    std::int32_t raw_ = 0;

    [[nodiscard]] static constexpr std::int32_t saturate(std::int64_t value) noexcept {
        if (value > std::numeric_limits<std::int32_t>::max()) {
            return std::numeric_limits<std::int32_t>::max();
        }
        if (value < std::numeric_limits<std::int32_t>::min()) {
            return std::numeric_limits<std::int32_t>::min();
        }
        return static_cast<std::int32_t>(value);
    }
};

} // namespace potreby
