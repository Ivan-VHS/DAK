#ifndef DAK_APPROVAL_MONEY_H
#define DAK_APPROVAL_MONEY_H

#include <stdint.h>

#if defined(_WIN32)
#  if defined(DAK_APPROVAL_MONEY_BUILD)
#    define DAK_APPROVAL_API __declspec(dllexport)
#  else
#    define DAK_APPROVAL_API __declspec(dllimport)
#  endif
#else
#  define DAK_APPROVAL_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

enum {
    DAK_APPROVAL_MONEY_ABI_VERSION = 1,
    DAK_APPROVAL_MONEY_MAX_SCALE = 12
};

typedef enum dak_approval_status {
    DAK_APPROVAL_OK = 0,
    DAK_APPROVAL_INVALID_ARGUMENT = 1,
    DAK_APPROVAL_INVALID_CURRENCY = 2,
    DAK_APPROVAL_INVALID_SCALE = 3,
    DAK_APPROVAL_CURRENCY_MISMATCH = 4,
    DAK_APPROVAL_OVERFLOW = 5
} dak_approval_status;

DAK_APPROVAL_API uint32_t dak_approval_abi_version(void);
DAK_APPROVAL_API const char *dak_approval_status_name(int32_t status);

DAK_APPROVAL_API int32_t dak_approval_money_validate(
    int64_t amount_minor, int32_t scale, const char *currency);

DAK_APPROVAL_API int32_t dak_approval_money_rescale(
    int64_t amount_minor, int32_t from_scale, int32_t to_scale, int64_t *out_minor);

DAK_APPROVAL_API int32_t dak_approval_money_compare(
    int64_t left_minor, int32_t left_scale, const char *left_currency,
    int64_t right_minor, int32_t right_scale, const char *right_currency,
    int32_t *out_ordering);

DAK_APPROVAL_API int32_t dak_approval_money_add(
    int64_t left_minor, int32_t left_scale, const char *left_currency,
    int64_t right_minor, int32_t right_scale, const char *right_currency,
    int64_t *out_minor, int32_t *out_scale);

/* Applies a non-negative rational factor and rounds once, half to even. */
DAK_APPROVAL_API int32_t dak_approval_money_apply_ratio(
    int64_t amount_minor, int64_t numerator, int64_t denominator, int64_t *out_minor);

#ifdef __cplusplus
}
#endif

#endif
