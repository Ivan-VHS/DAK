#include "dak/approval/money.h"

#include <limits.h>
#include <stddef.h>
#include <string.h>

static const int64_t powers_of_ten[DAK_APPROVAL_MONEY_MAX_SCALE + 1] = {
    INT64_C(1), INT64_C(10), INT64_C(100), INT64_C(1000),
    INT64_C(10000), INT64_C(100000), INT64_C(1000000),
    INT64_C(10000000), INT64_C(100000000), INT64_C(1000000000),
    INT64_C(10000000000), INT64_C(100000000000), INT64_C(1000000000000)
};

static int valid_scale(int32_t scale)
{
    return scale >= 0 && scale <= DAK_APPROVAL_MONEY_MAX_SCALE;
}

static int valid_currency(const char *currency)
{
    size_t index;

    if (currency == NULL) return 0;
    for (index = 0u; index < 3u; ++index) {
        const unsigned char value = (unsigned char)currency[index];
        if (value < (unsigned char)'A' || value > (unsigned char)'Z') return 0;
    }
    return currency[3] == '\0';
}

static int currencies_equal(const char *left, const char *right)
{
    return memcmp(left, right, 4u) == 0;
}

static uint64_t magnitude_i64(int64_t value)
{
    if (value >= 0) return (uint64_t)value;
    return (uint64_t)(-(value + 1)) + UINT64_C(1);
}

static uint64_t greatest_common_divisor(uint64_t left, uint64_t right)
{
    while (right != 0u) {
        const uint64_t remainder = left % right;
        left = right;
        right = remainder;
    }
    return left;
}

uint32_t dak_approval_abi_version(void)
{
    return DAK_APPROVAL_MONEY_ABI_VERSION;
}

const char *dak_approval_status_name(int32_t status)
{
    switch (status) {
    case DAK_APPROVAL_OK: return "ok";
    case DAK_APPROVAL_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_APPROVAL_INVALID_CURRENCY: return "invalid-currency";
    case DAK_APPROVAL_INVALID_SCALE: return "invalid-scale";
    case DAK_APPROVAL_CURRENCY_MISMATCH: return "currency-mismatch";
    case DAK_APPROVAL_OVERFLOW: return "overflow";
    default: return "unknown-status";
    }
}

int32_t dak_approval_money_validate(int64_t amount_minor, int32_t scale, const char *currency)
{
    (void)amount_minor;
    if (!valid_scale(scale)) return DAK_APPROVAL_INVALID_SCALE;
    if (!valid_currency(currency)) return DAK_APPROVAL_INVALID_CURRENCY;
    return DAK_APPROVAL_OK;
}

int32_t dak_approval_money_rescale(
    int64_t amount_minor, int32_t from_scale, int32_t to_scale, int64_t *out_minor)
{
    if (out_minor == NULL) return DAK_APPROVAL_INVALID_ARGUMENT;
    if (!valid_scale(from_scale) || !valid_scale(to_scale)) return DAK_APPROVAL_INVALID_SCALE;
    if (from_scale == to_scale) {
        *out_minor = amount_minor;
        return DAK_APPROVAL_OK;
    }
    if (to_scale > from_scale) {
        const int64_t factor = powers_of_ten[to_scale - from_scale];
        if (amount_minor > 0 && amount_minor > INT64_MAX / factor) return DAK_APPROVAL_OVERFLOW;
        if (amount_minor < 0 && amount_minor < INT64_MIN / factor) return DAK_APPROVAL_OVERFLOW;
        *out_minor = amount_minor * factor;
        return DAK_APPROVAL_OK;
    }

    {
        const int64_t divisor = powers_of_ten[from_scale - to_scale];
        int64_t quotient = amount_minor / divisor;
        const uint64_t remainder = magnitude_i64(amount_minor % divisor);
        const uint64_t half = (uint64_t)divisor / UINT64_C(2);
        const int round_up = remainder > half ||
            (remainder == half && (magnitude_i64(quotient) & UINT64_C(1)) != 0u);
        if (round_up) quotient += amount_minor < 0 ? -1 : 1;
        *out_minor = quotient;
    }
    return DAK_APPROVAL_OK;
}

int32_t dak_approval_money_compare(
    int64_t left_minor, int32_t left_scale, const char *left_currency,
    int64_t right_minor, int32_t right_scale, const char *right_currency,
    int32_t *out_ordering)
{
    int32_t status;
    int32_t common_scale;
    int64_t normalized_left;
    int64_t normalized_right;

    if (out_ordering == NULL) return DAK_APPROVAL_INVALID_ARGUMENT;
    status = dak_approval_money_validate(left_minor, left_scale, left_currency);
    if (status != DAK_APPROVAL_OK) return status;
    status = dak_approval_money_validate(right_minor, right_scale, right_currency);
    if (status != DAK_APPROVAL_OK) return status;
    if (!currencies_equal(left_currency, right_currency)) return DAK_APPROVAL_CURRENCY_MISMATCH;

    common_scale = left_scale > right_scale ? left_scale : right_scale;
    status = dak_approval_money_rescale(left_minor, left_scale, common_scale, &normalized_left);
    if (status != DAK_APPROVAL_OK) return status;
    status = dak_approval_money_rescale(right_minor, right_scale, common_scale, &normalized_right);
    if (status != DAK_APPROVAL_OK) return status;

    *out_ordering = normalized_left < normalized_right ? -1 :
        (normalized_left > normalized_right ? 1 : 0);
    return DAK_APPROVAL_OK;
}

int32_t dak_approval_money_add(
    int64_t left_minor, int32_t left_scale, const char *left_currency,
    int64_t right_minor, int32_t right_scale, const char *right_currency,
    int64_t *out_minor, int32_t *out_scale)
{
    int32_t status;
    int32_t common_scale;
    int64_t normalized_left;
    int64_t normalized_right;

    if (out_minor == NULL || out_scale == NULL) return DAK_APPROVAL_INVALID_ARGUMENT;
    status = dak_approval_money_validate(left_minor, left_scale, left_currency);
    if (status != DAK_APPROVAL_OK) return status;
    status = dak_approval_money_validate(right_minor, right_scale, right_currency);
    if (status != DAK_APPROVAL_OK) return status;
    if (!currencies_equal(left_currency, right_currency)) return DAK_APPROVAL_CURRENCY_MISMATCH;

    common_scale = left_scale > right_scale ? left_scale : right_scale;
    status = dak_approval_money_rescale(left_minor, left_scale, common_scale, &normalized_left);
    if (status != DAK_APPROVAL_OK) return status;
    status = dak_approval_money_rescale(right_minor, right_scale, common_scale, &normalized_right);
    if (status != DAK_APPROVAL_OK) return status;
    if (normalized_right > 0 && normalized_left > INT64_MAX - normalized_right) return DAK_APPROVAL_OVERFLOW;
    if (normalized_right < 0 && normalized_left < INT64_MIN - normalized_right) return DAK_APPROVAL_OVERFLOW;

    *out_minor = normalized_left + normalized_right;
    *out_scale = common_scale;
    return DAK_APPROVAL_OK;
}

int32_t dak_approval_money_apply_ratio(
    int64_t amount_minor, int64_t numerator, int64_t denominator, int64_t *out_minor)
{
    uint64_t magnitude;
    uint64_t factor;
    uint64_t divisor;
    uint64_t common;
    uint64_t product;
    uint64_t quotient;
    uint64_t remainder;
    const int negative = amount_minor < 0;

    if (out_minor == NULL) return DAK_APPROVAL_INVALID_ARGUMENT;
    if (numerator < 0 || denominator <= 0) return DAK_APPROVAL_INVALID_ARGUMENT;

    magnitude = magnitude_i64(amount_minor);
    factor = (uint64_t)numerator;
    divisor = (uint64_t)denominator;
    if (magnitude == 0u || factor == 0u) {
        *out_minor = 0;
        return DAK_APPROVAL_OK;
    }

    common = greatest_common_divisor(magnitude, divisor);
    magnitude /= common;
    divisor /= common;
    common = greatest_common_divisor(factor, divisor);
    factor /= common;
    divisor /= common;

    if (factor != 0u && magnitude > UINT64_MAX / factor) return DAK_APPROVAL_OVERFLOW;
    product = magnitude * factor;
    quotient = product / divisor;
    remainder = product % divisor;
    if (remainder > divisor - remainder ||
        (remainder == divisor - remainder && (quotient & UINT64_C(1)) != 0u)) {
        if (quotient == UINT64_MAX) return DAK_APPROVAL_OVERFLOW;
        ++quotient;
    }

    if (negative) {
        const uint64_t negative_limit = (uint64_t)INT64_MAX + UINT64_C(1);
        if (quotient > negative_limit) return DAK_APPROVAL_OVERFLOW;
        *out_minor = quotient == negative_limit ? INT64_MIN : -(int64_t)quotient;
    } else {
        if (quotient > (uint64_t)INT64_MAX) return DAK_APPROVAL_OVERFLOW;
        *out_minor = (int64_t)quotient;
    }
    return DAK_APPROVAL_OK;
}
