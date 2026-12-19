#include "money_core.h"

#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        abort(); \
    } \
} while (0)

static void test_parse_money(void) {
    int64_t value = -1;
    CHECK(duck_everyday_parse_money("0", &value) == 0 && value == 0);
    CHECK(duck_everyday_parse_money("12", &value) == 0 && value == 1200);
    CHECK(duck_everyday_parse_money("12.3", &value) == 0 && value == 1230);
    CHECK(duck_everyday_parse_money("12.34", &value) == 0 && value == 1234);
    CHECK(duck_everyday_parse_money("01.20", &value) == -1);
    CHECK(duck_everyday_parse_money("1.234", &value) == -1);
    CHECK(duck_everyday_parse_money("-1", &value) == -1);
    CHECK(duck_everyday_parse_money("1.", &value) == -1);
    CHECK(duck_everyday_parse_money("1x", &value) == -1);
    CHECK(duck_everyday_parse_money(NULL, &value) == -1);
    CHECK(duck_everyday_parse_money("1", NULL) == -1);
}

static void test_split_minor_units(void) {
    int64_t shares[4] = {0, 0, 0, 0};
    CHECK(duck_everyday_split_minor_units(100, 3, shares, 4) == 0);
    CHECK(shares[0] == 34 && shares[1] == 33 && shares[2] == 33);
    CHECK(shares[0] + shares[1] + shares[2] == 100);
    CHECK(duck_everyday_split_minor_units(2, 4, shares, 4) == 0);
    CHECK(shares[0] == 1 && shares[1] == 1 && shares[2] == 0 && shares[3] == 0);
    CHECK(duck_everyday_split_minor_units(1, 2, shares, 1) == -2);
    CHECK(duck_everyday_split_minor_units(-1, 2, shares, 4) == -1);
    CHECK(duck_everyday_split_minor_units(1, 0, shares, 4) == -1);
    CHECK(duck_everyday_split_minor_units(1, 1, NULL, 0) == -1);
}

int main(void) {
    test_parse_money();
    test_split_minor_units();
    puts("Duck Everyday native money tests passed.");
    return 0;
}