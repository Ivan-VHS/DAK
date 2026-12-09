#include "dak/approval/money.hpp"

#include <utility>

namespace dak::approval {
namespace {

void require_ok(std::int32_t status, const char *operation)
{
    if (status == DAK_APPROVAL_OK) return;
    throw MoneyError(std::string(operation) + ": " + dak_approval_status_name(status));
}

} // namespace

Money::Money(std::int64_t minor_units, std::int32_t scale, std::string currency)
    : minor_units_(minor_units), scale_(scale), currency_(std::move(currency))
{
    require_ok(dak_approval_money_validate(minor_units_, scale_, currency_.c_str()), "invalid money value");
}

Money Money::rescale_to(std::int32_t target_scale) const
{
    std::int64_t result = 0;
    require_ok(dak_approval_money_rescale(minor_units_, scale_, target_scale, &result), "rescale money");
    return Money(result, target_scale, currency_);
}

Money Money::apply_ratio(std::int64_t numerator, std::int64_t denominator) const
{
    std::int64_t result = 0;
    require_ok(dak_approval_money_apply_ratio(minor_units_, numerator, denominator, &result), "apply money ratio");
    return Money(result, scale_, currency_);
}

int Money::compare(const Money &other) const
{
    std::int32_t ordering = 0;
    require_ok(dak_approval_money_compare(
        minor_units_, scale_, currency_.c_str(),
        other.minor_units_, other.scale_, other.currency_.c_str(),
        &ordering), "compare money");
    return static_cast<int>(ordering);
}

Money operator+(const Money &left, const Money &right)
{
    std::int64_t result = 0;
    std::int32_t result_scale = 0;
    require_ok(dak_approval_money_add(
        left.minor_units_, left.scale_, left.currency_.c_str(),
        right.minor_units_, right.scale_, right.currency_.c_str(),
        &result, &result_scale), "add money");
    return Money(result, result_scale, left.currency_);
}

} // namespace dak::approval
