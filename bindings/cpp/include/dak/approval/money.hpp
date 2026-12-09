#ifndef DAK_APPROVAL_CPP_MONEY_HPP
#define DAK_APPROVAL_CPP_MONEY_HPP

#include "dak/approval/money.h"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

namespace dak::approval {

class MoneyError : public std::runtime_error {
public:
    explicit MoneyError(const std::string &message) : std::runtime_error(message) {}
};

class Money final {
public:
    Money(std::int64_t minor_units, std::int32_t scale, std::string currency);

    std::int64_t minor_units() const noexcept { return minor_units_; }
    std::int32_t scale() const noexcept { return scale_; }
    const std::string &currency() const noexcept { return currency_; }

    Money rescale_to(std::int32_t target_scale) const;
    Money apply_ratio(std::int64_t numerator, std::int64_t denominator) const;
    int compare(const Money &other) const;

    friend Money operator+(const Money &left, const Money &right);

private:
    std::int64_t minor_units_;
    std::int32_t scale_;
    std::string currency_;
};

} // namespace dak::approval

#endif
