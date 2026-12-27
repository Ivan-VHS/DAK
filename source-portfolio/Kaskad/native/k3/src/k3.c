#include "kaskad/k3.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define K3_MAX_WORD_BYTES (K3_MAX_GROUPS * 4U + 2U)

static k3_status set_error(k3_error *error, k3_status code, const char *message) {
    if (error != NULL) {
        error->code = code;
        (void)snprintf(error->message, sizeof error->message, "%s",
                       message != NULL ? message : "");
    }
    return code;
}

static void clear_error(k3_error *error) {
    if (error != NULL) {
        error->code = K3_OK;
        error->message[0] = '\0';
    }
}

const char *k3_status_name(k3_status status) {
    switch (status) {
        case K3_OK: return "ok";
        case K3_INVALID_ARGUMENT: return "invalid_argument";
        case K3_INVALID_SYNTAX: return "invalid_syntax";
        case K3_NONCANONICAL_VALUE: return "noncanonical_value";
        case K3_CAPACITY_EXCEEDED: return "capacity_exceeded";
        case K3_BUFFER_TOO_SMALL: return "buffer_too_small";
        default: return "unknown_status";
    }
}

void k3_value_zero(k3_value *value) {
    if (value == NULL) return;
    (void)memset(value, 0, sizeof *value);
    value->sign = 0;
    value->length = 1U;
}

static void copy_value(k3_value *destination, const k3_value *source) {
    k3_value_zero(destination);
    destination->sign = source->sign;
    destination->length = source->length;
    (void)memcpy(destination->groups, source->groups,
                 source->length * sizeof source->groups[0]);
}

static void normalize_length(k3_value *value) {
    while (value->length > 1U && value->groups[value->length - 1U] == 0U) {
        --value->length;
    }
    if (value->length == 1U && value->groups[0] == 0U) {
        value->sign = 0;
    }
}

bool k3_value_is_valid(const k3_value *value) {
    if (value == NULL || value->length == 0U ||
        value->length > K3_MAX_GROUPS) {
        return false;
    }
    if (value->sign < -1 || value->sign > 1) return false;
    for (size_t index = 0U; index < value->length; ++index) {
        if (value->groups[index] >= K3_RADIX) return false;
    }
    if (value->sign == 0) {
        return value->length == 1U && value->groups[0] == 0U;
    }
    return value->groups[value->length - 1U] != 0U;
}

static int compare_magnitude(const k3_value *left, const k3_value *right) {
    if (left->length < right->length) return -1;
    if (left->length > right->length) return 1;
    for (size_t index = left->length; index > 0U; --index) {
        uint16_t a = left->groups[index - 1U];
        uint16_t b = right->groups[index - 1U];
        if (a < b) return -1;
        if (a > b) return 1;
    }
    return 0;
}

static bool add_magnitude(const k3_value *left, const k3_value *right,
                          int sign, k3_value *out) {
    size_t length = left->length > right->length ? left->length : right->length;
    uint32_t carry = 0U;
    k3_value_zero(out);
    out->sign = sign;
    out->length = length;
    for (size_t index = 0U; index < length; ++index) {
        uint32_t a = index < left->length ? left->groups[index] : 0U;
        uint32_t b = index < right->length ? right->groups[index] : 0U;
        uint32_t sum = a + b + carry;
        out->groups[index] = (uint16_t)(sum % K3_RADIX);
        carry = sum / K3_RADIX;
    }
    if (carry != 0U) {
        if (out->length >= K3_MAX_GROUPS) return false;
        out->groups[out->length++] = (uint16_t)carry;
    }
    normalize_length(out);
    return true;
}

static void subtract_magnitude(const k3_value *larger, const k3_value *smaller,
                               int sign, k3_value *out) {
    int32_t borrow = 0;
    k3_value_zero(out);
    out->sign = sign;
    out->length = larger->length;
    for (size_t index = 0U; index < larger->length; ++index) {
        int32_t a = (int32_t)larger->groups[index];
        int32_t b = index < smaller->length ?
                    (int32_t)smaller->groups[index] : 0;
        int32_t difference = a - b - borrow;
        if (difference < 0) {
            difference += (int32_t)K3_RADIX;
            borrow = 1;
        } else {
            borrow = 0;
        }
        out->groups[index] = (uint16_t)difference;
    }
    normalize_length(out);
}

static k3_status check_pair(const k3_value *left, const k3_value *right,
                            k3_value *out, k3_error *error) {
    if (left == NULL || right == NULL || out == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "left, right and output are required");
    }
    if (!k3_value_is_valid(left) || !k3_value_is_valid(right)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "operand is not a canonical K3 value");
    }
    return K3_OK;
}

k3_status k3_parse(const char *word, k3_value *out, k3_error *error) {
    uint16_t high_to_low[K3_MAX_GROUPS];
    size_t word_length = 0U;
    size_t explicit_end;
    size_t count = 0U;
    bool negative = false;
    bool implicit_zero;

    clear_error(error);
    if (word == NULL || out == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "word and output are required");
    }

    while (word_length <= K3_MAX_WORD_BYTES && word[word_length] != '\0') {
        ++word_length;
    }
    if (word_length == 0U) {
        return set_error(error, K3_INVALID_SYNTAX, "empty string is not a K3 word");
    }
    if (word_length > K3_MAX_WORD_BYTES) {
        return set_error(error, K3_CAPACITY_EXCEEDED, "K3 word exceeds the configured input bound");
    }

    size_t body_start = 0U;
    if (word[0] == '-') {
        negative = true;
        body_start = 1U;
    } else if (word[0] == '+') {
        return set_error(error, K3_INVALID_SYNTAX, "leading plus sign is not canonical");
    }
    if (body_start == word_length) {
        return set_error(error, K3_INVALID_SYNTAX, "sign must be followed by a K3 word");
    }
    if (word_length - body_start == 1U && word[body_start] == '0') {
        if (negative) {
            return set_error(error, K3_INVALID_SYNTAX, "negative zero is not canonical");
        }
        k3_value_zero(out);
        return K3_OK;
    }

    implicit_zero = word[word_length - 1U] == 'k';
    explicit_end = implicit_zero ? word_length - 1U : word_length;
    if (explicit_end == body_start) {
        return set_error(error, K3_INVALID_SYNTAX, "K3 word contains no explicit group");
    }

    size_t cursor = body_start;
    while (cursor < explicit_end) {
        size_t start = cursor;
        uint32_t group = 0U;
        while (cursor < explicit_end && word[cursor] != 'k') {
            unsigned char ch = (unsigned char)word[cursor];
            if (ch < (unsigned char)'0' || ch > (unsigned char)'9') {
                return set_error(error, K3_INVALID_SYNTAX, "group contains a non-decimal character");
            }
            ++cursor;
        }
        size_t digits = cursor - start;
        if (digits == 0U || digits > 3U) {
            return set_error(error, K3_INVALID_SYNTAX, "each K3 group must contain one to three digits");
        }
        if (digits > 1U && word[start] == '0') {
            return set_error(error, K3_INVALID_SYNTAX, "leading zeroes inside a group are forbidden");
        }
        for (size_t index = start; index < cursor; ++index) {
            group = group * 10U + (uint32_t)(word[index] - '0');
        }
        if (count == 0U && group == 0U) {
            return set_error(error, K3_INVALID_SYNTAX, "most-significant group must be nonzero");
        }
        if (cursor == explicit_end && !implicit_zero && group == 0U) {
            return set_error(error, K3_INVALID_SYNTAX, "zero low group requires a terminal k");
        }
        if (count >= K3_MAX_GROUPS) {
            return set_error(error, K3_CAPACITY_EXCEEDED, "K3 word has too many groups");
        }
        high_to_low[count++] = (uint16_t)group;
        if (cursor < explicit_end) {
            ++cursor;
            if (cursor == explicit_end) {
                return set_error(error, K3_INVALID_SYNTAX, "empty K3 group is forbidden");
            }
        }
    }

    if (count == 0U || count + (implicit_zero ? 1U : 0U) > K3_MAX_GROUPS) {
        return set_error(error, K3_CAPACITY_EXCEEDED, "K3 word exceeds the group bound");
    }

    k3_value_zero(out);
    out->sign = negative ? -1 : 1;
    out->length = count + (implicit_zero ? 1U : 0U);
    size_t offset = implicit_zero ? 1U : 0U;
    if (implicit_zero) out->groups[0] = 0U;
    for (size_t index = 0U; index < count; ++index) {
        out->groups[offset + index] = high_to_low[count - index - 1U];
    }
    if (!k3_value_is_valid(out)) {
        k3_value_zero(out);
        return set_error(error, K3_INVALID_SYNTAX, "K3 word is not canonical");
    }
    return K3_OK;
}

static size_t decimal_digits(uint16_t value) {
    if (value >= 100U) return 3U;
    if (value >= 10U) return 2U;
    return 1U;
}

static size_t append_group(char *out, size_t offset, uint16_t value) {
    char digits[3];
    size_t count = 0U;
    do {
        digits[count++] = (char)('0' + (value % 10U));
        value = (uint16_t)(value / 10U);
    } while (value != 0U);
    while (count > 0U) out[offset++] = digits[--count];
    return offset;
}

k3_status k3_format(const k3_value *value, char *out, size_t capacity,
                    size_t *required, k3_error *error) {
    clear_error(error);
    if (value == NULL || required == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "value and required length are required");
    }
    if (!k3_value_is_valid(value)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "value is not canonical");
    }

    if (value->sign == 0) {
        *required = 2U;
        if (out == NULL || capacity < *required) {
            return set_error(error, K3_BUFFER_TOO_SMALL, "output buffer is too small");
        }
        out[0] = '0'; out[1] = '\0';
        return K3_OK;
    }

    bool implicit_zero = value->length > 1U && value->groups[0] == 0U;
    size_t printed_groups = implicit_zero ? value->length - 1U : value->length;
    size_t needed = (value->sign < 0) ? 1U : 0U;
    for (size_t index = 0U; index < printed_groups; ++index) {
        needed += decimal_digits(value->groups[index + (implicit_zero ? 1U : 0U)]);
    }
    if (printed_groups > 1U) needed += printed_groups - 1U;
    if (implicit_zero) ++needed;
    ++needed; /* NUL */

    *required = needed;
    if (out == NULL || capacity < needed) {
        return set_error(error, K3_BUFFER_TOO_SMALL, "output buffer is too small");
    }

    size_t offset = 0U;
    if (value->sign < 0) out[offset++] = '-';
    for (size_t index = printed_groups; index > 0U; --index) {
        if (index != printed_groups) out[offset++] = 'k';
        size_t source_index = (index - 1U) + (implicit_zero ? 1U : 0U);
        offset = append_group(out, offset, value->groups[source_index]);
    }
    if (implicit_zero) out[offset++] = 'k';
    out[offset] = '\0';
    return K3_OK;
}

k3_status k3_from_i64(int64_t number, k3_value *out, k3_error *error) {
    clear_error(error);
    if (out == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "output is required");
    }
    k3_value_zero(out);
    if (number == 0) return K3_OK;

    uint64_t magnitude = number < 0 ?
        (uint64_t)(-(number + 1)) + UINT64_C(1) : (uint64_t)number;
    out->sign = number < 0 ? -1 : 1;
    out->length = 0U;
    while (magnitude != 0U) {
        out->groups[out->length++] = (uint16_t)(magnitude % K3_RADIX);
        magnitude /= K3_RADIX;
    }
    return K3_OK;
}

k3_status k3_add(const k3_value *left, const k3_value *right,
                 k3_value *out, k3_error *error) {
    clear_error(error);
    k3_status status = check_pair(left, right, out, error);
    if (status != K3_OK) return status;

    k3_value result;
    if (left->sign == 0) {
        copy_value(&result, right);
    } else if (right->sign == 0) {
        copy_value(&result, left);
    } else if (left->sign == right->sign) {
        if (!add_magnitude(left, right, left->sign, &result)) {
            return set_error(error, K3_CAPACITY_EXCEEDED, "sum exceeds the maximum K3 group count");
        }
    } else {
        int ordering = compare_magnitude(left, right);
        if (ordering == 0) {
            k3_value_zero(&result);
        } else if (ordering > 0) {
            subtract_magnitude(left, right, left->sign, &result);
        } else {
            subtract_magnitude(right, left, right->sign, &result);
        }
    }
    *out = result;
    return K3_OK;
}

k3_status k3_subtract(const k3_value *left, const k3_value *right,
                      k3_value *out, k3_error *error) {
    clear_error(error);
    if (left == NULL || right == NULL || out == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "left, right and output are required");
    }
    if (!k3_value_is_valid(left) || !k3_value_is_valid(right)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "operand is not a canonical K3 value");
    }
    k3_value negated;
    copy_value(&negated, right);
    negated.sign = -negated.sign;
    return k3_add(left, &negated, out, error);
}

k3_status k3_multiply(const k3_value *left, const k3_value *right,
                      k3_value *out, k3_error *error) {
    clear_error(error);
    k3_status status = check_pair(left, right, out, error);
    if (status != K3_OK) return status;
    if (left->sign == 0 || right->sign == 0) {
        k3_value_zero(out);
        return K3_OK;
    }

    uint64_t accum[K3_MAX_GROUPS * 2U] = {0U};
    for (size_t i = 0U; i < left->length; ++i) {
        for (size_t j = 0U; j < right->length; ++j) {
            accum[i + j] += (uint64_t)left->groups[i] * (uint64_t)right->groups[j];
        }
    }
    for (size_t index = 0U; index < K3_MAX_GROUPS * 2U - 1U; ++index) {
        uint64_t carry = accum[index] / K3_RADIX;
        accum[index] %= K3_RADIX;
        accum[index + 1U] += carry;
    }
    size_t length = K3_MAX_GROUPS * 2U;
    while (length > 1U && accum[length - 1U] == 0U) --length;
    if (length > K3_MAX_GROUPS || accum[length - 1U] >= K3_RADIX) {
        return set_error(error, K3_CAPACITY_EXCEEDED, "product exceeds the maximum K3 group count");
    }

    k3_value result;
    k3_value_zero(&result);
    result.sign = left->sign * right->sign;
    result.length = length;
    for (size_t index = 0U; index < length; ++index) {
        result.groups[index] = (uint16_t)accum[index];
    }
    *out = result;
    return K3_OK;
}

k3_status k3_compare(const k3_value *left, const k3_value *right,
                     int *ordering, k3_error *error) {
    clear_error(error);
    if (left == NULL || right == NULL || ordering == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "left, right and ordering are required");
    }
    if (!k3_value_is_valid(left) || !k3_value_is_valid(right)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "operand is not a canonical K3 value");
    }
    if (left->sign < right->sign) *ordering = -1;
    else if (left->sign > right->sign) *ordering = 1;
    else if (left->sign == 0) *ordering = 0;
    else {
        int magnitude = compare_magnitude(left, right);
        *ordering = left->sign < 0 ? -magnitude : magnitude;
    }
    return K3_OK;
}

k3_status k3_equal(const k3_value *left, const k3_value *right,
                   bool *equal, k3_error *error) {
    int ordering = 0;
    if (equal == NULL) {
        clear_error(error);
        return set_error(error, K3_INVALID_ARGUMENT, "equal output is required");
    }
    k3_status status = k3_compare(left, right, &ordering, error);
    if (status == K3_OK) *equal = ordering == 0;
    return status;
}

k3_status k3_depth(const k3_value *value, size_t *depth, k3_error *error) {
    clear_error(error);
    if (value == NULL || depth == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "value and depth are required");
    }
    if (!k3_value_is_valid(value)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "value is not canonical");
    }
    *depth = value->length;
    return K3_OK;
}

k3_status k3_valuation_1000(const k3_value *value, size_t *depth,
                            bool *is_infinite, k3_error *error) {
    clear_error(error);
    if (value == NULL || depth == NULL || is_infinite == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "value, depth and infinity flag are required");
    }
    if (!k3_value_is_valid(value)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "value is not canonical");
    }
    if (value->sign == 0) {
        *depth = 0U;
        *is_infinite = true;
        return K3_OK;
    }
    size_t count = 0U;
    while (count < value->length && value->groups[count] == 0U) ++count;
    *depth = count;
    *is_infinite = false;
    return K3_OK;
}

k3_status k3_distance_1000_depth(const k3_value *left,
                                 const k3_value *right,
                                 size_t *depth, bool *is_zero,
                                 k3_error *error) {
    clear_error(error);
    if (depth == NULL || is_zero == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "depth and zero flag are required");
    }
    k3_value difference;
    k3_status status = k3_subtract(left, right, &difference, error);
    if (status != K3_OK) return status;
    if (difference.sign == 0) {
        *depth = 0U;
        *is_zero = true;
        return K3_OK;
    }
    bool infinite = false;
    status = k3_valuation_1000(&difference, depth, &infinite, error);
    if (status == K3_OK) *is_zero = false;
    return status;
}

k3_status k3_residue(const k3_value *value, size_t depth,
                     k3_value *out, k3_error *error) {
    clear_error(error);
    if (value == NULL || out == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "value and output are required");
    }
    if (!k3_value_is_valid(value)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "value is not canonical");
    }
    if (depth == 0U) {
        k3_value_zero(out);
        return K3_OK;
    }
    if (depth >= K3_MAX_GROUPS) {
        return set_error(error, K3_CAPACITY_EXCEEDED, "residue depth exceeds the maximum group bound");
    }

    k3_value low;
    k3_value_zero(&low);
    low.length = value->length < depth ? value->length : depth;
    for (size_t index = 0U; index < low.length; ++index) {
        low.groups[index] = value->groups[index];
    }
    low.sign = low.length == 1U && low.groups[0] == 0U ? 0 : 1;
    normalize_length(&low);

    if (value->sign >= 0 || low.sign == 0) {
        *out = low;
        return K3_OK;
    }

    k3_value modulus;
    k3_value_zero(&modulus);
    modulus.sign = 1;
    modulus.length = depth + 1U;
    modulus.groups[depth] = 1U;
    subtract_magnitude(&modulus, &low, 1, out);
    return K3_OK;
}

k3_status k3_congruent_mod_radix_power(const k3_value *left,
                                      const k3_value *right,
                                      size_t depth, bool *congruent,
                                      k3_error *error) {
    clear_error(error);
    if (congruent == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "congruence output is required");
    }
    k3_value difference;
    k3_status status = k3_subtract(left, right, &difference, error);
    if (status != K3_OK) return status;
    if (depth == 0U || difference.sign == 0) {
        *congruent = true;
        return K3_OK;
    }
    if (depth >= difference.length) {
        *congruent = false;
        return K3_OK;
    }
    for (size_t index = 0U; index < depth; ++index) {
        if (difference.groups[index] != 0U) {
            *congruent = false;
            return K3_OK;
        }
    }
    *congruent = true;
    return K3_OK;
}

k3_status k3_divmod_radix(const k3_value *value,
                          k3_value *quotient, uint16_t *remainder,
                          k3_error *error) {
    clear_error(error);
    if (value == NULL || quotient == NULL || remainder == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "value, quotient and remainder are required");
    }
    if (!k3_value_is_valid(value)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "value is not canonical");
    }
    if (value->sign == 0) {
        k3_value_zero(quotient);
        *remainder = 0U;
        return K3_OK;
    }

    uint16_t low = value->groups[0];
    *remainder = value->sign < 0 && low != 0U ?
                 (uint16_t)(K3_RADIX - low) : low;

    k3_value result;
    k3_value_zero(&result);
    if (value->length > 1U) {
        result.sign = value->sign;
        result.length = value->length - 1U;
        for (size_t index = 0U; index < result.length; ++index) {
            result.groups[index] = value->groups[index + 1U];
        }
        normalize_length(&result);
    }

    if (value->sign < 0 && low != 0U) {
        size_t index = 0U;
        uint32_t carry = 1U;
        if (result.sign == 0) {
            result.sign = -1;
            result.length = 1U;
            result.groups[0] = 0U;
        }
        while (carry != 0U && index < result.length) {
            uint32_t sum = (uint32_t)result.groups[index] + carry;
            result.groups[index] = (uint16_t)(sum % K3_RADIX);
            carry = sum / K3_RADIX;
            ++index;
        }
        if (carry != 0U) {
            if (result.length >= K3_MAX_GROUPS) {
                return set_error(error, K3_CAPACITY_EXCEEDED, "quotient exceeds the maximum group count");
            }
            result.groups[result.length++] = (uint16_t)carry;
        }
        result.sign = -1;
        normalize_length(&result);
    }
    *quotient = result;
    return K3_OK;
}

k3_status k3_low_groups(const k3_value *value, size_t count,
                        uint16_t *out, size_t capacity, k3_error *error) {
    clear_error(error);
    if (value == NULL || (count > 0U && out == NULL)) {
        return set_error(error, K3_INVALID_ARGUMENT, "value and group output are required");
    }
    if (!k3_value_is_valid(value)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "value is not canonical");
    }
    if (count > K3_MAX_GROUPS) {
        return set_error(error, K3_CAPACITY_EXCEEDED, "requested group count exceeds the maximum");
    }
    if (capacity < count) {
        return set_error(error, K3_BUFFER_TOO_SMALL, "group output buffer is too small");
    }
    for (size_t index = 0U; index < count; ++index) {
        out[index] = index < value->length ? value->groups[index] : 0U;
    }
    return K3_OK;
}

static uint32_t gcd_u32(uint32_t left, uint32_t right) {
    while (right != 0U) {
        uint32_t remainder = left % right;
        left = right;
        right = remainder;
    }
    return left;
}

k3_status k3_is_unit_mod_radix(const k3_value *value, bool *is_unit,
                               k3_error *error) {
    clear_error(error);
    if (value == NULL || is_unit == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "value and unit output are required");
    }
    if (!k3_value_is_valid(value)) {
        return set_error(error, K3_NONCANONICAL_VALUE, "value is not canonical");
    }
    uint32_t low = value->sign == 0 ? 0U : value->groups[0];
    *is_unit = gcd_u32(low, K3_RADIX) == 1U;
    return K3_OK;
}

static k3_status shift_value(const k3_value *value, size_t positions,
                             k3_value *out, k3_error *error) {
    if (value->sign == 0) {
        k3_value_zero(out);
        return K3_OK;
    }
    if (positions > K3_MAX_GROUPS - value->length) {
        return set_error(error, K3_CAPACITY_EXCEEDED, "shift exceeds the maximum group count");
    }
    k3_value_zero(out);
    out->sign = value->sign;
    out->length = value->length + positions;
    for (size_t index = 0U; index < value->length; ++index) {
        out->groups[index + positions] = value->groups[index];
    }
    return K3_OK;
}

k3_status k3_normalize_i64(const int64_t *coefficients, size_t count,
                           k3_value *out, k3_error *error) {
    clear_error(error);
    if ((count > 0U && coefficients == NULL) || out == NULL) {
        return set_error(error, K3_INVALID_ARGUMENT, "coefficient array and output are required");
    }
    if (count > K3_MAX_GROUPS) {
        return set_error(error, K3_CAPACITY_EXCEEDED, "coefficient vector exceeds the maximum group count");
    }
    k3_value total;
    k3_value_zero(&total);
    for (size_t index = 0U; index < count; ++index) {
        k3_value term;
        k3_value shifted;
        k3_value next;
        k3_status status = k3_from_i64(coefficients[index], &term, error);
        if (status != K3_OK) return status;
        if (term.sign == 0) continue;
        status = shift_value(&term, index, &shifted, error);
        if (status != K3_OK) return status;
        status = k3_add(&total, &shifted, &next, error);
        if (status != K3_OK) return status;
        total = next;
    }
    *out = total;
    return K3_OK;
}
