#include "kaskad/k3.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static k3_value parse_word(const char *word) {
    k3_value value;
    k3_error error;
    k3_status status = k3_parse(word, &value, &error);
    if (status != K3_OK) {
        fprintf(stderr, "parse failed for %s: %s (%s)\n",
                word, k3_status_name(status), error.message);
    }
    assert(status == K3_OK);
    return value;
}

static void expect_word(const k3_value *value, const char *expected) {
    char output[K3_MAX_GROUPS * 4U + 3U];
    size_t required = 0U;
    k3_error error;
    k3_status status = k3_format(value, output, sizeof output, &required, &error);
    if (status != K3_OK) {
        fprintf(stderr, "format failed: %s (%s)\n",
                k3_status_name(status), error.message);
    }
    assert(status == K3_OK);
    assert(strcmp(output, expected) == 0);
    assert(required == strlen(expected) + 1U);
}

static void test_canonical_syntax(void) {
    static const struct {
        const char *word;
        const char *expected;
    } cases[] = {
        {"0", "0"},
        {"7", "7"},
        {"999", "999"},
        {"1k", "1k"},
        {"1k5", "1k5"},
        {"1k0k", "1k0k"},
        {"50k0k1", "50k0k1"},
        {"50k0k", "50k0k"},
        {"999k999", "999k999"},
        {"-1", "-1"},
        {"-1k", "-1k"},
        {"-50k0k1", "-50k0k1"},
        {"10k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k",
         "10k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k"}
    };
    for (size_t index = 0U; index < sizeof cases / sizeof cases[0]; ++index) {
        k3_value value = parse_word(cases[index].word);
        expect_word(&value, cases[index].expected);
        assert(k3_value_is_valid(&value));
    }

    static const char *invalid[] = {
        "", "-", "+1", "00", "000", "01k2", "1000", "k5",
        "1kk2", "1k0", "1k00k", "1 k2", "1K2", "1k-2", "0k",
        "-0", "-00", "1kk"
    };
    for (size_t index = 0U; index < sizeof invalid / sizeof invalid[0]; ++index) {
        k3_value value;
        k3_error error;
        assert(k3_parse(invalid[index], &value, &error) == K3_INVALID_SYNTAX);
    }
}

static void test_large_round_trip(void) {
    const char *large =
        "10k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k";
    k3_value value = parse_word(large);
    expect_word(&value, large);
    assert(value.length == 34U);
    for (size_t index = 0U; index < 33U; ++index) assert(value.groups[index] == 0U);
    assert(value.groups[33] == 10U);

    const char *negative =
        "-10k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k0k50k0k1";
    k3_value negative_value = parse_word(negative);
    expect_word(&negative_value, negative);
    assert(negative_value.sign == -1);
    assert(negative_value.length == 34U);
    assert(negative_value.groups[0] == 1U);
    assert(negative_value.groups[1] == 0U);
    assert(negative_value.groups[2] == 50U);
    for (size_t index = 3U; index < 33U; ++index) assert(negative_value.groups[index] == 0U);
    assert(negative_value.groups[33] == 10U);
}

static void test_arithmetic(void) {
    k3_value result;
    k3_error error;
    k3_value left = parse_word("999");
    k3_value right = parse_word("1");
    assert(k3_add(&left, &right, &result, &error) == K3_OK);
    expect_word(&result, "1k");

    left = parse_word("50k0k1");
    right = parse_word("999");
    assert(k3_add(&left, &right, &result, &error) == K3_OK);
    expect_word(&result, "50k1k");

    left = parse_word("1k");
    right = parse_word("1");
    assert(k3_subtract(&left, &right, &result, &error) == K3_OK);
    expect_word(&result, "999");

    left = parse_word("1");
    right = parse_word("2");
    assert(k3_subtract(&left, &right, &result, &error) == K3_OK);
    expect_word(&result, "-1");

    left = parse_word("1k");
    right = parse_word("1k");
    assert(k3_multiply(&left, &right, &result, &error) == K3_OK);
    expect_word(&result, "1k0k");

    left = parse_word("-2");
    right = parse_word("500");
    assert(k3_multiply(&left, &right, &result, &error) == K3_OK);
    expect_word(&result, "-1k");
}

static void test_dense_arithmetic_against_i64(void) {
    for (int64_t left_number = -30; left_number <= 30; ++left_number) {
        for (int64_t right_number = -30; right_number <= 30; ++right_number) {
            k3_value left, right, result, expected;
            k3_error error;
            assert(k3_from_i64(left_number, &left, &error) == K3_OK);
            assert(k3_from_i64(right_number, &right, &error) == K3_OK);

            assert(k3_add(&left, &right, &result, &error) == K3_OK);
            assert(k3_from_i64(left_number + right_number, &expected, &error) == K3_OK);
            int ordering = 9;
            assert(k3_compare(&result, &expected, &ordering, &error) == K3_OK);
            assert(ordering == 0);

            assert(k3_subtract(&left, &right, &result, &error) == K3_OK);
            assert(k3_from_i64(left_number - right_number, &expected, &error) == K3_OK);
            assert(k3_compare(&result, &expected, &ordering, &error) == K3_OK);
            assert(ordering == 0);

            assert(k3_multiply(&left, &right, &result, &error) == K3_OK);
            assert(k3_from_i64(left_number * right_number, &expected, &error) == K3_OK);
            assert(k3_compare(&result, &expected, &ordering, &error) == K3_OK);
            assert(ordering == 0);
        }
    }
}

static void test_normalization(void) {
    static const int64_t c1[] = {-1, 1};
    static const int64_t c2[] = {0, -1};
    static const int64_t c3[] = {1000, -1};
    static const int64_t c4[] = {0, 0, -1};
    static const int64_t c5[] = {1, 0, 50};
    k3_value value;
    k3_error error;

    assert(k3_normalize_i64(NULL, 0U, &value, &error) == K3_OK);
    expect_word(&value, "0");
    assert(k3_normalize_i64(c1, 2U, &value, &error) == K3_OK);
    expect_word(&value, "999");
    assert(k3_normalize_i64(c2, 2U, &value, &error) == K3_OK);
    expect_word(&value, "-1k");
    assert(k3_normalize_i64(c3, 2U, &value, &error) == K3_OK);
    expect_word(&value, "0");
    assert(k3_normalize_i64(c4, 3U, &value, &error) == K3_OK);
    expect_word(&value, "-1k0k");
    assert(k3_normalize_i64(c5, 3U, &value, &error) == K3_OK);
    expect_word(&value, "50k0k1");

    const int64_t minimum[] = {INT64_MIN};
    k3_value from_i64_minimum;
    assert(k3_normalize_i64(minimum, 1U, &value, &error) == K3_OK);
    assert(k3_from_i64(INT64_MIN, &from_i64_minimum, &error) == K3_OK);
    int ordering = 1;
    assert(k3_compare(&value, &from_i64_minimum, &ordering, &error) == K3_OK);
    assert(ordering == 0);
    assert(k3_value_is_valid(&value));
}

static void test_metrics_and_residues(void) {
    k3_value value = parse_word("1000000");
    k3_error error;
    size_t depth = 0U;
    bool infinite = false;
    assert(k3_depth(&value, &depth, &error) == K3_OK && depth == 3U);
    assert(k3_valuation_1000(&value, &depth, &infinite, &error) == K3_OK);
    assert(depth == 2U && !infinite);

    value = parse_word("0");
    assert(k3_valuation_1000(&value, &depth, &infinite, &error) == K3_OK);
    assert(infinite);

    value = parse_word("-1");
    k3_value residue;
    assert(k3_residue(&value, 1U, &residue, &error) == K3_OK);
    expect_word(&residue, "999");

    value = parse_word("50k0k1");
    assert(k3_residue(&value, 2U, &residue, &error) == K3_OK);
    expect_word(&residue, "1");

    assert(k3_residue(&value, 0U, &residue, &error) == K3_OK);
    expect_word(&residue, "0");

    k3_value one = parse_word("1");
    bool congruent = false;
    assert(k3_congruent_mod_radix_power(&value, &one, 2U, &congruent, &error) == K3_OK);
    assert(congruent);
    k3_value two = parse_word("2");
    assert(k3_congruent_mod_radix_power(&value, &two, 2U, &congruent, &error) == K3_OK);
    assert(!congruent);

    bool distance_zero = false;
    assert(k3_distance_1000_depth(&value, &one, &depth, &distance_zero, &error) == K3_OK);
    assert(depth == 2U && !distance_zero);
    assert(k3_distance_1000_depth(&one, &one, &depth, &distance_zero, &error) == K3_OK);
    assert(distance_zero);
}

static void test_radix_division_groups_and_units(void) {
    k3_error error;
    k3_value value = parse_word("-1");
    k3_value quotient;
    uint16_t remainder = 0U;
    assert(k3_divmod_radix(&value, &quotient, &remainder, &error) == K3_OK);
    expect_word(&quotient, "-1");
    assert(remainder == 999U);

    value = parse_word("-1k5");
    assert(k3_divmod_radix(&value, &quotient, &remainder, &error) == K3_OK);
    expect_word(&quotient, "-2");
    assert(remainder == 995U);

    value = parse_word("50k0k1");
    uint16_t groups[4] = {0U, 0U, 0U, 0U};
    assert(k3_low_groups(&value, 4U, groups, 4U, &error) == K3_OK);
    assert(groups[0] == 1U && groups[1] == 0U && groups[2] == 50U && groups[3] == 0U);

    bool is_unit = false;
    value = parse_word("999");
    assert(k3_is_unit_mod_radix(&value, &is_unit, &error) == K3_OK && is_unit);
    value = parse_word("125");
    assert(k3_is_unit_mod_radix(&value, &is_unit, &error) == K3_OK && !is_unit);
}

static void test_buffer_and_capacity_fail_closed(void) {
    k3_value value = parse_word("123");
    char output[4] = {'X', 'X', 'X', 'X'};
    size_t required = 0U;
    k3_error error;
    assert(k3_format(&value, output, 2U, &required, &error) == K3_BUFFER_TOO_SMALL);
    assert(required == 4U);
    assert(output[0] == 'X' && output[1] == 'X' && output[2] == 'X' && output[3] == 'X');
    assert(k3_format(&value, output, sizeof output, &required, &error) == K3_OK);
    assert(strcmp(output, "123") == 0 && required == 4U);

    /* The public arithmetic API supports in-place output aliasing. */
    k3_value alias = parse_word("999");
    k3_value one = parse_word("1");
    assert(k3_add(&alias, &one, &alias, &error) == K3_OK);
    expect_word(&alias, "1k");
    alias = parse_word("1k");
    one = parse_word("1");
    assert(k3_subtract(&alias, &one, &alias, &error) == K3_OK);
    expect_word(&alias, "999");
    alias = parse_word("1k");
    one = parse_word("1k");
    assert(k3_multiply(&alias, &one, &alias, &error) == K3_OK);
    expect_word(&alias, "1k0k");

    k3_value full;
    k3_value_zero(&full);
    full.sign = 1;
    full.length = K3_MAX_GROUPS;
    for (size_t index = 0U; index < K3_MAX_GROUPS; ++index) full.groups[index] = 999U;
    k3_value result;
    k3_value before;
    memset(&result, 0xA5, sizeof result);
    before = result;
    assert(k3_value_is_valid(&full));
    assert(k3_add(&full, &one, &result, &error) == K3_CAPACITY_EXCEEDED);
    assert(memcmp(&result, &before, sizeof result) == 0);

    k3_value thousand = parse_word("1k");
    assert(k3_multiply(&full, &thousand, &result, &error) == K3_CAPACITY_EXCEEDED);
}

int main(void) {
    test_canonical_syntax();
    test_large_round_trip();
    test_arithmetic();
    test_dense_arithmetic_against_i64();
    test_normalization();
    test_metrics_and_residues();
    test_radix_division_groups_and_units();
    test_buffer_and_capacity_fail_closed();
    puts("Kaskad native K3 v1 tests: PASS");
    return 0;
}
