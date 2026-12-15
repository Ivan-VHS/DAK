#include "ivhs_cloud.h"
#include <ctype.h>
#include <string.h>

void ivhs_secure_zero(void *memory, size_t length) {
    volatile unsigned char *p = (volatile unsigned char *)memory;
    while (length-- > 0u) *p++ = 0u;
}

int ivhs_constant_time_equal(const char *left, const char *right) {
    size_t a, b, n, i;
    unsigned int diff = 0u;
    if (left == NULL || right == NULL) return 0;
    a = strlen(left); b = strlen(right); n = a > b ? a : b;
    diff |= (unsigned int)(a ^ b);
    for (i = 0u; i < n; ++i) {
        unsigned char x = i < a ? (unsigned char)left[i] : 0u;
        unsigned char y = i < b ? (unsigned char)right[i] : 0u;
        diff |= (unsigned int)(x ^ y);
    }
    return diff == 0u;
}

uint64_t ivhs_hash64(const uint8_t *data, size_t length) {
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t i;
    for (i = 0u; i < length; ++i) {
        hash ^= data[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

int ivhs_valid_name(const char *value, size_t max_length) {
    size_t i, length;
    if (value == NULL) return 0;
    length = strlen(value);
    if (length == 0u || length > max_length) return 0;
    for (i = 0u; i < length; ++i) {
        unsigned char c = (unsigned char)value[i];
        if (!(isalnum(c) || c == '_' || c == '-' || c == '.')) return 0;
    }
    return 1;
}