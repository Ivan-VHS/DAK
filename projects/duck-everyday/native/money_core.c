#include "money_core.h"

#include <limits.h>

static int is_digit(char value) {
    return value >= '0' && value <= '9';
}

int duck_everyday_parse_money(const char *text, int64_t *minor_units) {
    const char *cursor = text;
    int64_t whole = 0;
    int fraction = 0;
    int fraction_digits = 0;

    if (text == NULL || minor_units == NULL || *cursor == '\0') {
        return -1;
    }

    if (*cursor == '0') {
        ++cursor;
        if (is_digit(*cursor)) {
            return -1;
        }
    } else {
        if (*cursor < '1' || *cursor > '9') {
            return -1;
        }
        while (is_digit(*cursor)) {
            const int digit = *cursor - '0';
            if (whole > (INT64_MAX / 100 - digit) / 10) {
                return -2;
            }
            whole = whole * 10 + digit;
            ++cursor;
        }
    }

    if (*cursor == '.') {
        ++cursor;
        while (is_digit(*cursor) && fraction_digits < 2) {
            fraction = fraction * 10 + (*cursor - '0');
            ++fraction_digits;
            ++cursor;
        }
        if (fraction_digits == 0 || is_digit(*cursor)) {
            return -1;
        }
    }

    if (*cursor != '\0') {
        return -1;
    }
    if (fraction_digits == 1) {
        fraction *= 10;
    }
    if (whole > (INT64_MAX - fraction) / 100) {
        return -2;
    }

    *minor_units = whole * 100 + fraction;
    return 0;
}

int duck_everyday_split_minor_units(int64_t total, size_t count,
                                    int64_t *shares, size_t capacity) {
    size_t index;
    int64_t base;
    int64_t remainder;

    if (total < 0 || count == 0 || count > (size_t)INT64_MAX || shares == NULL) {
        return -1;
    }
    if (capacity < count) {
        return -2;
    }

    base = total / (int64_t)count;
    remainder = total % (int64_t)count;
    for (index = 0; index < count; ++index) {
        shares[index] = base + ((int64_t)index < remainder ? 1 : 0);
    }
    return 0;
}