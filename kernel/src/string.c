#include <stddef.h>
#include <stdint.h>

void *memcpy(void *destination, const void *source, size_t count) {
    uint8_t *out = (uint8_t *)destination;
    const uint8_t *in = (const uint8_t *)source;
    for (size_t i = 0u; i < count; ++i) out[i] = in[i];
    return destination;
}

void *memmove(void *destination, const void *source, size_t count) {
    uint8_t *out = (uint8_t *)destination;
    const uint8_t *in = (const uint8_t *)source;
    if (out <= in) {
        for (size_t i = 0u; i < count; ++i) out[i] = in[i];
    } else {
        while (count != 0u) {
            --count;
            out[count] = in[count];
        }
    }
    return destination;
}

void *__memmove_chk(void *destination, const void *source, size_t count, size_t destination_size) {
    if (count > destination_size) __builtin_trap();
    return memmove(destination, source, count);
}

void *__memcpy_chk(void *destination, const void *source, size_t count, size_t destination_size) {
    if (count > destination_size) __builtin_trap();
    return memcpy(destination, source, count);
}

void *__memset_chk(void *destination, int value, size_t count, size_t destination_size) {
    if (count > destination_size) __builtin_trap();
    return memset(destination, value, count);
}


void *memset(void *destination, int value, size_t count) {
    uint8_t *out = (uint8_t *)destination;
    for (size_t i = 0u; i < count; ++i) out[i] = (uint8_t)value;
    return destination;
}

int memcmp(const void *left, const void *right, size_t count) {
    const uint8_t *a = (const uint8_t *)left;
    const uint8_t *b = (const uint8_t *)right;
    for (size_t i = 0u; i < count; ++i) {
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    }
    return 0;
}

size_t strlen(const char *text) {
    size_t length = 0u;
    if (text == NULL) return 0u;
    while (text[length] != '\0') ++length;
    return length;
}

int strcmp(const char *left, const char *right) {
    while (*left != '\0' && *left == *right) {
        ++left;
        ++right;
    }
    return (int)(uint8_t)*left - (int)(uint8_t)*right;
}

int strncmp(const char *left, const char *right, size_t count) {
    if (left == NULL || right == NULL) return left == right ? 0 : (left == NULL ? -1 : 1);
    for (size_t index = 0u; index < count; ++index) {
        const uint8_t a = (uint8_t)left[index];
        const uint8_t b = (uint8_t)right[index];
        if (a != b) return (int)a - (int)b;
        if (a == 0u) return 0;
    }
    return 0;
}
