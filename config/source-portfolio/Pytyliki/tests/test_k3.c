/*
 * Copyright 2026 Ivan-VHS
 * K3 semantics adapted from Ivan-VHS/Kaskad revision
 * 4bdd61024e8f719222d1cda4651294b9e16c23ec.
 * This bounded C11 rewrite replaces arbitrary-precision integers with
 * checked signed-int64 arithmetic and fixed-size caller-owned buffers.
 * Modified file redistributed under Apache-2.0; see licenses/Kaskad-APACHE-2.0.txt.
 * SPDX-License-Identifier: Apache-2.0
 */
#include "k3.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_canonical_parse_and_format(void)
{
    char word[PL_K3_WORD_CAPACITY];
    int64_t value = 0;

    assert(pl_k3_parse("50k0k", &value) == PL_K3_OK);
    assert(value == INT64_C(50000000));
    assert(pl_k3_format(value, word, sizeof(word)) == PL_K3_OK);
    assert(strcmp(word, "50k0k") == 0);

    assert(pl_k3_parse("5k", &value) == PL_K3_OK);
    assert(value == INT64_C(5000));
    assert(pl_k3_parse("1k0k", &value) == PL_K3_OK);
    assert(value == INT64_C(1000000));
    assert(pl_k3_parse("-9k223k372k36k854k775k808", &value) == PL_K3_OK);
    assert(value == INT64_MIN);
    assert(pl_k3_format(INT64_MIN, word, sizeof(word)) == PL_K3_OK);
    assert(strcmp(word, "-9k223k372k36k854k775k808") == 0);
}

static void test_strict_grammar(void)
{
    int64_t value = 0;
    assert(pl_k3_parse("0", &value) == PL_K3_OK && value == 0);
    assert(pl_k3_parse("00", &value) == PL_K3_SYNTAX);
    assert(pl_k3_parse("01", &value) == PL_K3_SYNTAX);
    assert(pl_k3_parse("5k00k", &value) == PL_K3_SYNTAX);
    assert(pl_k3_parse("5k0", &value) == PL_K3_SYNTAX);
    assert(pl_k3_parse("5kk1", &value) == PL_K3_SYNTAX);
    assert(pl_k3_parse("k5", &value) == PL_K3_SYNTAX);
    assert(pl_k3_parse("-0", &value) == PL_K3_SYNTAX);
    assert(pl_k3_parse("1000", &value) == PL_K3_SYNTAX);
    assert(pl_k3_parse("9k223k372k36k854k775k808", &value) == PL_K3_OVERFLOW);
    assert(pl_k3_parse("-9k223k372k36k854k775k809", &value) == PL_K3_OVERFLOW);
    assert(pl_k3_parse("", &value) == PL_K3_SYNTAX);
    assert(pl_k3_parse(NULL, &value) == PL_K3_INVALID_ARGUMENT);
    assert(pl_k3_parse("1", NULL) == PL_K3_INVALID_ARGUMENT);
    {
        char oversized[PL_K3_WORD_CAPACITY + 1u];
        memset(oversized, '1', sizeof(oversized) - 1u);
        oversized[sizeof(oversized) - 1u] = '\0';
        assert(pl_k3_parse(oversized, &value) == PL_K3_SYNTAX);
    }
}

static void test_checked_arithmetic(void)
{
    int64_t result = 0;
    assert(pl_k3_add(INT64_C(999999), 1, &result) == PL_K3_OK);
    assert(result == INT64_C(1000000));
    assert(pl_k3_subtract(5, 10, &result) == PL_K3_OK && result == -5);
    assert(pl_k3_multiply(INT64_C(50000000), 25, &result) == PL_K3_OK);
    assert(result == INT64_C(1250000000));
    assert(pl_k3_add(INT64_MAX, 1, &result) == PL_K3_OVERFLOW);
    assert(pl_k3_subtract(INT64_MIN, 1, &result) == PL_K3_OVERFLOW);
    assert(pl_k3_multiply(INT64_MIN, -1, &result) == PL_K3_OVERFLOW);
    assert(pl_k3_multiply(INT64_MAX, 2, &result) == PL_K3_OVERFLOW);
    assert(pl_k3_add(1, 1, NULL) == PL_K3_INVALID_ARGUMENT);
}

static void test_format_capacity_and_round_trip(void)
{
    char word[PL_K3_WORD_CAPACITY];
    char tiny[2];
    int64_t parsed = 0;
    const int64_t values[] = {
        INT64_MIN, -INT64_C(5000000), -1, 0, 1,
        INT64_C(999999), INT64_C(1000000), INT64_MAX
    };
    size_t index;

    assert(pl_k3_format(5000, tiny, sizeof(tiny)) == PL_K3_BUFFER_TOO_SMALL);
    for (index = 0u; index < sizeof(values) / sizeof(values[0]); ++index) {
        assert(pl_k3_format(values[index], word, sizeof(word)) == PL_K3_OK);
        assert(pl_k3_parse(word, &parsed) == PL_K3_OK);
        assert(parsed == values[index]);
    }
}

int main(void)
{
    test_canonical_parse_and_format();
    test_strict_grammar();
    test_checked_arithmetic();
    test_format_capacity_and_round_trip();
    puts("K3 bounded native tests: PASS");
    return 0;
}
