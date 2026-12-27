#ifndef KASKAD_K3_H
#define KASKAD_K3_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define K3_RADIX 1000U
#define K3_MAX_GROUPS 4096U

typedef enum {
    K3_OK = 0,
    K3_INVALID_ARGUMENT,
    K3_INVALID_SYNTAX,
    K3_NONCANONICAL_VALUE,
    K3_CAPACITY_EXCEEDED,
    K3_BUFFER_TOO_SMALL
} k3_status;

typedef struct {
    k3_status code;
    char message[128];
} k3_error;

/*
 * Canonical signed arbitrary-precision K3 integer.
 * Groups are little-endian, each in [0, 999].
 * Zero is sign=0, length=1, groups[0]=0.
 * Nonzero values use sign=-1 or +1 and a nonzero highest group.
 */
typedef struct {
    int sign;
    size_t length;
    uint16_t groups[K3_MAX_GROUPS];
} k3_value;

void k3_value_zero(k3_value *value);
bool k3_value_is_valid(const k3_value *value);

k3_status k3_parse(const char *word, k3_value *out, k3_error *error);
/* required receives the buffer size including the terminating NUL. */
k3_status k3_format(const k3_value *value, char *out, size_t capacity,
                    size_t *required, k3_error *error);
k3_status k3_from_i64(int64_t value, k3_value *out, k3_error *error);

k3_status k3_add(const k3_value *left, const k3_value *right,
                 k3_value *out, k3_error *error);
k3_status k3_subtract(const k3_value *left, const k3_value *right,
                      k3_value *out, k3_error *error);
k3_status k3_multiply(const k3_value *left, const k3_value *right,
                      k3_value *out, k3_error *error);
k3_status k3_compare(const k3_value *left, const k3_value *right,
                     int *ordering, k3_error *error);
k3_status k3_equal(const k3_value *left, const k3_value *right,
                   bool *equal, k3_error *error);

k3_status k3_depth(const k3_value *value, size_t *depth, k3_error *error);
k3_status k3_valuation_1000(const k3_value *value, size_t *depth,
                            bool *is_infinite, k3_error *error);
/* Exact distance is 0 if equal, otherwise 1 / 1000^depth. */
k3_status k3_distance_1000_depth(const k3_value *left,
                                 const k3_value *right,
                                 size_t *depth, bool *is_zero,
                                 k3_error *error);
k3_status k3_residue(const k3_value *value, size_t depth,
                     k3_value *out, k3_error *error);
k3_status k3_congruent_mod_radix_power(const k3_value *left,
                                      const k3_value *right,
                                      size_t depth, bool *congruent,
                                      k3_error *error);

k3_status k3_divmod_radix(const k3_value *value,
                          k3_value *quotient, uint16_t *remainder,
                          k3_error *error);
k3_status k3_low_groups(const k3_value *value, size_t count,
                        uint16_t *out, size_t capacity, k3_error *error);
k3_status k3_is_unit_mod_radix(const k3_value *value, bool *is_unit,
                               k3_error *error);

/*
 * First native normalization surface: signed int64 coefficients, ordered
 * least-significant position first. The resulting K3 value is arbitrary
 * precision. The Python reference accepts unbounded integer coefficients;
 * full-width coefficient parity is a separately tracked follow-up.
 */
k3_status k3_normalize_i64(const int64_t *coefficients, size_t count,
                           k3_value *out, k3_error *error);

const char *k3_status_name(k3_status status);

#ifdef __cplusplus
}
#endif

#endif
