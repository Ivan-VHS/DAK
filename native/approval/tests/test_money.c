#include "dak/approval/money.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    int64_t value = 0;
    int64_t sum = 0;
    int32_t scale = -1;
    int32_t ordering = 7;

    assert(dak_approval_abi_version() == DAK_APPROVAL_MONEY_ABI_VERSION);
    assert(dak_approval_money_validate(1234, 2, "USD") == DAK_APPROVAL_OK);
    assert(dak_approval_money_validate(1234, 13, "USD") == DAK_APPROVAL_INVALID_SCALE);
    assert(dak_approval_money_validate(1234, 2, "Usd") == DAK_APPROVAL_INVALID_CURRENCY);
    assert(dak_approval_money_validate(1234, 2, "US") == DAK_APPROVAL_INVALID_CURRENCY);

    assert(dak_approval_money_rescale(1245, 3, 2, &value) == DAK_APPROVAL_OK && value == 124);
    assert(dak_approval_money_rescale(1255, 3, 2, &value) == DAK_APPROVAL_OK && value == 126);
    assert(dak_approval_money_rescale(-1245, 3, 2, &value) == DAK_APPROVAL_OK && value == -124);
    assert(dak_approval_money_rescale(-1255, 3, 2, &value) == DAK_APPROVAL_OK && value == -126);
    assert(dak_approval_money_rescale(INT64_MAX, 0, 1, &value) == DAK_APPROVAL_OVERFLOW);
    assert(dak_approval_money_rescale(INT64_MIN, 0, 1, &value) == DAK_APPROVAL_OVERFLOW);
    assert(dak_approval_money_rescale(100, 2, 2, NULL) == DAK_APPROVAL_INVALID_ARGUMENT);

    assert(dak_approval_money_compare(1234, 2, "USD", 12340, 3, "USD", &ordering) == DAK_APPROVAL_OK);
    assert(ordering == 0);
    assert(dak_approval_money_compare(1234, 2, "USD", 12341, 3, "USD", &ordering) == DAK_APPROVAL_OK);
    assert(ordering < 0);
    assert(dak_approval_money_compare(1234, 2, "USD", 1234, 2, "EUR", &ordering) == DAK_APPROVAL_CURRENCY_MISMATCH);

    assert(dak_approval_money_add(1234, 2, "EUR", 5660, 3, "EUR", &sum, &scale) == DAK_APPROVAL_OK);
    assert(sum == 18000 && scale == 3);
    assert(dak_approval_money_add(INT64_MAX, 0, "EUR", 1, 0, "EUR", &sum, &scale) == DAK_APPROVAL_OVERFLOW);

    assert(dak_approval_money_apply_ratio(1000, 3, 2, &value) == DAK_APPROVAL_OK && value == 1500);
    assert(dak_approval_money_apply_ratio(1, 1, 2, &value) == DAK_APPROVAL_OK && value == 0);
    assert(dak_approval_money_apply_ratio(3, 1, 2, &value) == DAK_APPROVAL_OK && value == 2);
    assert(dak_approval_money_apply_ratio(-3, 1, 2, &value) == DAK_APPROVAL_OK && value == -2);
    assert(dak_approval_money_apply_ratio(
        INT64_C(9223372036854775806),
        INT64_C(9223372036854775806),
        INT64_C(9223372036854775807),
        &value) == DAK_APPROVAL_OK && value == INT64_C(9223372036854775805));
    assert(dak_approval_money_apply_ratio(100, 1, 0, &value) == DAK_APPROVAL_INVALID_ARGUMENT);
    assert(dak_approval_money_apply_ratio(INT64_MAX, INT64_MAX, 1, &value) == DAK_APPROVAL_OVERFLOW);

    assert(strcmp(dak_approval_status_name(DAK_APPROVAL_CURRENCY_MISMATCH), "currency-mismatch") == 0);
    puts("DAK approval money C11 contracts passed");
    return 0;
}
