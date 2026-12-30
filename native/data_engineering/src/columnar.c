#include "dak/data/columnar.h"

#include <limits.h>
#include <string.h>

static int valid_name(const char *name)
{
    size_t index = 0u;

    if (name == NULL || name[0] == '\0') return 0;
    if (!((name[0] >= 'A' && name[0] <= 'Z') ||
          (name[0] >= 'a' && name[0] <= 'z') || name[0] == '_')) return 0;

    for (index = 1u; index < DAK_DATA_COLUMNAR_NAME_BYTES; ++index) {
        const unsigned char value = (unsigned char)name[index];
        if (value == 0u) return 1;
        if (!((value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
              (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
              (value >= (unsigned char)'0' && value <= (unsigned char)'9') ||
              value == (unsigned char)'_' || value == (unsigned char)'-')) return 0;
    }
    return 0;
}

static size_t element_size(dak_data_type type)
{
    switch (type) {
    case DAK_DATA_TYPE_I64: return sizeof(int64_t);
    case DAK_DATA_TYPE_U64: return sizeof(uint64_t);
    case DAK_DATA_TYPE_F64: return sizeof(double);
    case DAK_DATA_TYPE_BOOL: return sizeof(uint8_t);
    default: return 0u;
    }
}

static int row_is_valid(const dak_data_column *column, uint64_t row)
{
    if (column->validity_bitmap == NULL) return 1;
    return (column->validity_bitmap[row / 8u] &
            (uint8_t)(1u << (unsigned)(row % 8u))) != 0u;
}

static const dak_data_column *find_column_unchecked(
    const dak_data_table *table, const char *name)
{
    uint32_t index;
    if (table == NULL || name == NULL) return NULL;
    for (index = 0u; index < table->column_count; ++index) {
        if (strcmp(table->columns[index].name, name) == 0) {
            return &table->columns[index];
        }
    }
    return NULL;
}

dak_data_status dak_data_table_validate(const dak_data_table *table)
{
    uint32_t index;

    if (table == NULL) return DAK_DATA_INVALID_ARGUMENT;
    if (table->abi_version != DAK_DATA_COLUMNAR_ABI_VERSION ||
        table->struct_size != (uint32_t)sizeof(*table)) return DAK_DATA_ABI_MISMATCH;
    if (table->reserved != 0u || table->columns == NULL ||
        table->column_count == 0u ||
        table->column_count > DAK_DATA_COLUMNAR_MAX_COLUMNS ||
        table->row_count > DAK_DATA_COLUMNAR_MAX_ROWS) return DAK_DATA_INVALID_SCHEMA;

    for (index = 0u; index < table->column_count; ++index) {
        const dak_data_column *column = &table->columns[index];
        const size_t width = element_size(column->type);
        const uint64_t required_bytes = table->row_count * (uint64_t)width;
        const uint64_t required_bitmap = (table->row_count + 7u) / 8u;
        uint32_t previous;

        if (!valid_name(column->name)) return DAK_DATA_INVALID_SCHEMA;
        if (width == 0u) return DAK_DATA_UNSUPPORTED_TYPE;
        if (required_bytes > (uint64_t)SIZE_MAX ||
            column->value_bytes < required_bytes ||
            (table->row_count != 0u && column->values == NULL)) {
            return DAK_DATA_INVALID_BUFFER;
        }
        if (column->validity_bitmap == NULL) {
            if (column->validity_bytes != 0u) return DAK_DATA_INVALID_BUFFER;
        } else if (column->validity_bytes < required_bitmap) {
            return DAK_DATA_INVALID_BUFFER;
        }

        for (previous = 0u; previous < index; ++previous) {
            if (strcmp(table->columns[previous].name, column->name) == 0) {
                return DAK_DATA_DUPLICATE_COLUMN;
            }
        }

        if (column->type == DAK_DATA_TYPE_BOOL) {
            const uint8_t *values = (const uint8_t *)column->values;
            uint64_t row;
            for (row = 0u; row < table->row_count; ++row) {
                if (row_is_valid(column, row) && values[row] > 1u) {
                    return DAK_DATA_INVALID_BUFFER;
                }
            }
        }
    }
    return DAK_DATA_OK;
}

const dak_data_column *dak_data_table_find_column(
    const dak_data_table *table, const char *name)
{
    if (name == NULL || dak_data_table_validate(table) != DAK_DATA_OK) return NULL;
    return find_column_unchecked(table, name);
}

dak_data_status dak_data_filter_i64_range(
    const dak_data_table *table, const char *column_name,
    int64_t minimum_inclusive, int64_t maximum_inclusive,
    uint8_t *selection, size_t selection_capacity, uint64_t *selected_rows)
{
    const dak_data_column *column;
    uint64_t selected = 0u;
    uint64_t row;
    dak_data_status status = dak_data_table_validate(table);

    if (status != DAK_DATA_OK) return status;
    if (column_name == NULL || selection == NULL || selected_rows == NULL ||
        minimum_inclusive > maximum_inclusive) return DAK_DATA_INVALID_ARGUMENT;
    if (table->row_count > (uint64_t)selection_capacity) return DAK_DATA_CAPACITY;
    column = find_column_unchecked(table, column_name);
    if (column == NULL) return DAK_DATA_NOT_FOUND;
    if (column->type != DAK_DATA_TYPE_I64) return DAK_DATA_TYPE_MISMATCH;

    for (row = 0u; row < table->row_count; ++row) {
        int64_t value = 0;
        const int valid = row_is_valid(column, row);
        if (valid) {
            const uint8_t *source = (const uint8_t *)column->values +
                (size_t)(row * (uint64_t)sizeof(value));
            memcpy(&value, source, sizeof(value));
        }
        selection[row] = (uint8_t)(valid && value >= minimum_inclusive &&
                                   value <= maximum_inclusive);
        if (selection[row] != 0u) ++selected;
    }
    *selected_rows = selected;
    return DAK_DATA_OK;
}

dak_data_status dak_data_sum_i64(
    const dak_data_table *table, const char *column_name,
    int64_t *sum_out, uint64_t *valid_rows_out)
{
    const dak_data_column *column;
    int64_t sum = 0;
    uint64_t valid_rows = 0u;
    uint64_t row;
    dak_data_status status = dak_data_table_validate(table);

    if (status != DAK_DATA_OK) return status;
    if (column_name == NULL || sum_out == NULL || valid_rows_out == NULL)
        return DAK_DATA_INVALID_ARGUMENT;
    column = find_column_unchecked(table, column_name);
    if (column == NULL) return DAK_DATA_NOT_FOUND;
    if (column->type != DAK_DATA_TYPE_I64) return DAK_DATA_TYPE_MISMATCH;

    for (row = 0u; row < table->row_count; ++row) {
        int64_t value = 0;
        if (!row_is_valid(column, row)) continue;
        memcpy(&value,
               (const uint8_t *)column->values +
                   (size_t)(row * (uint64_t)sizeof(value)),
               sizeof(value));
        if ((value > 0 && sum > INT64_MAX - value) ||
            (value < 0 && sum < INT64_MIN - value)) {
            return DAK_DATA_ARITHMETIC_OVERFLOW;
        }
        sum += value;
        ++valid_rows;
    }

    *sum_out = sum;
    *valid_rows_out = valid_rows;
    return DAK_DATA_OK;
}

const char *dak_data_status_name(dak_data_status status)
{
    switch (status) {
    case DAK_DATA_OK: return "ok";
    case DAK_DATA_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_DATA_ABI_MISMATCH: return "abi-mismatch";
    case DAK_DATA_INVALID_SCHEMA: return "invalid-schema";
    case DAK_DATA_DUPLICATE_COLUMN: return "duplicate-column";
    case DAK_DATA_UNSUPPORTED_TYPE: return "unsupported-type";
    case DAK_DATA_INVALID_BUFFER: return "invalid-buffer";
    case DAK_DATA_CAPACITY: return "capacity";
    case DAK_DATA_TYPE_MISMATCH: return "type-mismatch";
    case DAK_DATA_ARITHMETIC_OVERFLOW: return "arithmetic-overflow";
    case DAK_DATA_NOT_FOUND: return "not-found";
    default: return "unknown-status";
    }
}
