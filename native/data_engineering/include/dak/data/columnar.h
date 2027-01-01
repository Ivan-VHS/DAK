#ifndef DAK_DATA_COLUMNAR_H
#define DAK_DATA_COLUMNAR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DATA_COLUMNAR_ABI_VERSION 1u
#define DAK_DATA_COLUMNAR_MAX_COLUMNS 64u
#define DAK_DATA_COLUMNAR_MAX_ROWS UINT64_C(1048576)
#define DAK_DATA_COLUMNAR_NAME_BYTES 64u

typedef enum dak_data_type {
    DAK_DATA_TYPE_I64 = 1,
    DAK_DATA_TYPE_U64 = 2,
    DAK_DATA_TYPE_F64 = 3,
    DAK_DATA_TYPE_BOOL = 4
} dak_data_type;

typedef enum dak_data_status {
    DAK_DATA_OK = 0,
    DAK_DATA_INVALID_ARGUMENT = 1,
    DAK_DATA_ABI_MISMATCH = 2,
    DAK_DATA_INVALID_SCHEMA = 3,
    DAK_DATA_DUPLICATE_COLUMN = 4,
    DAK_DATA_UNSUPPORTED_TYPE = 5,
    DAK_DATA_INVALID_BUFFER = 6,
    DAK_DATA_CAPACITY = 7,
    DAK_DATA_TYPE_MISMATCH = 8,
    DAK_DATA_ARITHMETIC_OVERFLOW = 9,
    DAK_DATA_NOT_FOUND = 10
} dak_data_status;

typedef struct dak_data_column {
    const char *name;
    dak_data_type type;
    const void *values;
    uint64_t value_bytes;
    /* Optional validity bitmap: least-significant bit first; 1 means valid. */
    const uint8_t *validity_bitmap;
    uint64_t validity_bytes;
} dak_data_column;

typedef struct dak_data_table {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t row_count;
    uint32_t column_count;
    uint32_t reserved;
    const dak_data_column *columns;
} dak_data_table;

/* Validates bounded columnar storage without taking ownership of any buffer. */
dak_data_status dak_data_table_validate(const dak_data_table *table);
const dak_data_column *dak_data_table_find_column(
    const dak_data_table *table, const char *name);

/* Outputs one byte per row (0 or 1); null values are never selected. */
dak_data_status dak_data_filter_i64_range(
    const dak_data_table *table, const char *column_name,
    int64_t minimum_inclusive, int64_t maximum_inclusive,
    uint8_t *selection, size_t selection_capacity, uint64_t *selected_rows);

/* Null values are skipped; outputs are committed only when the sum succeeds. */
dak_data_status dak_data_sum_i64(
    const dak_data_table *table, const char *column_name,
    int64_t *sum_out, uint64_t *valid_rows_out);

const char *dak_data_status_name(dak_data_status status);

#ifdef __cplusplus
}
#endif

#endif
