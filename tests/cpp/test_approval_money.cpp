#include "dak/approval/money.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>

int main()
{
    using dak::approval::Money;
    using dak::approval::MoneyError;

    const Money one{1234, 2, "USD"};
    const Money same{12340, 3, "USD"};
    assert(one.compare(same) == 0);
    assert((Money{1234, 2, "EUR"} + Money{5660, 3, "EUR"}).minor_units() == 18000);
    assert((Money{1234, 2, "EUR"} + Money{5660, 3, "EUR"}).scale() == 3);
    assert((Money{1255, 3, "GBP"}.rescale_to(2).minor_units() == 126));
    assert((Money{-1255, 3, "GBP"}.rescale_to(2).minor_units() == -126));
    assert((Money{3, 0, "USD"}.apply_ratio(1, 2).minor_units() == 2));
    assert((Money{INT64_C(9223372036854775806), 0, "USD"}
        .apply_ratio(INT64_C(9223372036854775806), INT64_C(9223372036854775807))
        .minor_units() == INT64_C(9223372036854775805)));

    bool mismatch_seen = false;
    try {
        (void)Money{100, 2, "USD"}.compare(Money{100, 2, "EUR"});
    } catch (const MoneyError &) {
        mismatch_seen = true;
    }
    assert(mismatch_seen);

    bool overflow_seen = false;
    try {
        (void)Money{std::numeric_limits<std::int64_t>::max(), 0, "USD"}.rescale_to(1);
    } catch (const MoneyError &) {
        overflow_seen = true;
    }
    assert(overflow_seen);

    std::cout << "DAK approval C++17 adapter contracts passed\n";
    return 0;
}
