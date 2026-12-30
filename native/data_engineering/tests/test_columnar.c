#ifdef NDEBUG
#undef NDEBUG
#endif

#include "dak/data/columnar.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

static void test_validates_and_filters_nullable_columns(void)
{
    const int64_t values[] = {10, 20, -5, 7, 15};
    const uint8_t validity[] = {0x17u};
    const uint8_t flags[] = {1u, 0u, 1u, 1u, 0u};
    const dak_data_column columns[] = {
        {"amount_minor", DAK_DATA_TYPE_I64, values, sizeof(values), validity, sizeof(validity)},
        {"enabled", DAK_DATA_TYPE_BOOL, flags, sizeof(flags), NULL, 0u}
    };
    const dak_data_table table = {
        DAK_DATA_COLUMNAR_ABI_VERSION, sizeof(dak_data_table),
        5u, 2u, 0u, columns
    };
    uint8_t selection[5] = {0u};
    uint64_t selected = 0u;
    uint64_t valid_rows = 0u;
    int64_t sum = -1;

    assert(dak_data_table_validate(&table) == DAK_DATA_OK);
    assert(dak_data_table_find_column(&table, "amount_minor") == &columns[0]);
    assert(dak_data_table_find_column(&table, "missing") == NULL);
    assert(dak_data_sum_i64(&table, "amount_minor", &sum, &valid_rows) == DAK_DATA_OK);
    assert(sum == 40 && valid_rows == 4u);
    assert(dak_data_filter_i64_range(&table, "amount_minor", 10, 20,
                                     selection, sizeof(selection), &selected) == DAK_DATA_OK);
    assert(selected == 3u);
    assert(selection[0] == 1u && selection[1] == 1u && selection[2] == 0u &&
           selection[3] == 0u && selection[4] == 1u);
}

static void test_rejects_bad_schema_and_buffers(void)
{
    const int64_t values[] = {1, 2};
    dak_data_column columns[] = {
        {"value", DAK_DATA_TYPE_I64, values, sizeof(values), NULL, 0u}
    };
    dak_data_table table = {
        DAK_DATA_COLUMNAR_ABI_VERSION, sizeof(dak_data_table), 2u, 1u, 0u, columns
    };

    assert(dak_data_table_validate(&table) == DAK_DATA_OK);
    table.abi_version = 2u;
    assert(dak_data_table_validate(&table) == DAK_DATA_ABI_MISMATCH);
    table.abi_version = DAK_DATA_COLUMNAR_ABI_VERSION;
    columns[0].value_bytes = 1u;
    assert(dak_data_table_validate(&table) == DAK_DATA_INVALID_BUFFER);
    columns[0].value_bytes = sizeof(values);
    columns[0].validity_bitmap = (const uint8_t *)"";
    columns[0].validity_bytes = 0u;
    assert(dak_data_table_validate(&table) == DAK_DATA_INVALID_BUFFER);
    columns[0].validity_bitmap = NULL;
    columns[0].validity_bytes = 0u;
    columns[0].type = (dak_data_type)99;
    assert(dak_data_table_validate(&table) == DAK_DATA_UNSUPPORTED_TYPE);
    columns[0].type = DAK_DATA_TYPE_I64;
    table.reserved = 1u;
    assert(dak_data_table_validate(&table) == DAK_DATA_INVALID_SCHEMA);
    table.reserved = 0u;
    columns[0].name = "bad.name";
    assert(dak_data_table_validate(&table) == DAK_DATA_INVALID_SCHEMA);
}

static void test_duplicate_names_type_errors_and_capacity(void)
{
    const int64_t values[] = {1, 2};
    const uint64_t other[] = {3, 4};
    const dak_data_column columns[] = {
        {"value", DAK_DATA_TYPE_I64, values, sizeof(values), NULL, 0u},
        {"value", DAK_DATA_TYPE_U64, other, sizeof(other), NULL, 0u}
    };
    const dak_data_table table = {
        DAK_DATA_COLUMNAR_ABI_VERSION, sizeof(dak_data_table),
        2u, 2u, 0u, columns
    };
    uint8_t selection[2] = {0u};
    uint64_t selected = 0u;
    int64_t sum = 0;
    uint64_t valid_rows = 0u;

    assert(dak_data_table_validate(&table) == DAK_DATA_DUPLICATE_COLUMN);
    assert(dak_data_filter_i64_range(&table, "missing", 0, 3,
                                     selection, sizeof(selection), &selected) ==
           DAK_DATA_DUPLICATE_COLUMN);

    {
        const dak_data_table single = {
            DAK_DATA_COLUMNAR_ABI_VERSION, sizeof(dak_data_table),
            2u, 1u, 0u, &columns[0]
        };
        assert(dak_data_filter_i64_range(&single, "value", 0, 3,
                                         selection, 1u, &selected) == DAK_DATA_CAPACITY);
        assert(dak_data_sum_i64(&single, "missing", &sum, &valid_rows) == DAK_DATA_NOT_FOUND);
        assert(dak_data_filter_i64_range(&single, "value", 3, 1,
                                         selection, sizeof(selection), &selected) ==
               DAK_DATA_INVALID_ARGUMENT);
    }
}

static void test_sum_overflow_does_not_publish_partial_results(void)
{
    const int64_t values[] = {INT64_MAX, 1};
    const dak_data_column column = {
        "amount", DAK_DATA_TYPE_I64, values, sizeof(values), NULL, 0u
    };
    const dak_data_table table = {
        DAK_DATA_COLUMNAR_ABI_VERSION, sizeof(dak_data_table),
        2u, 1u, 0u, &column
    };
    int64_t sum = 123;
    uint64_t valid_rows = 456u;

    assert(dak_data_sum_i64(&table, "amount", &sum, &valid_rows) ==
           DAK_DATA_ARITHMETIC_OVERFLOW);
    assert(sum == 123 && valid_rows == 456u);
}

int main(void)
{
    test_validates_and_filters_nullable_columns();
    test_rejects_bad_schema_and_buffers();
    test_duplicate_names_type_errors_and_capacity();
    test_sum_overflow_does_not_publish_partial_results();
    puts("DAK Data Engineering columnar contracts passed");
    return 0;
}
