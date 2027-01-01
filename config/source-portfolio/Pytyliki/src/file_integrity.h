#ifndef PYTYLIKI_FILE_INTEGRITY_H
#define PYTYLIKI_FILE_INTEGRITY_H

#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    PL_FILE_COMPARE_OK = 0,
    PL_FILE_COMPARE_INVALID_ARGUMENT = -1,
    PL_FILE_COMPARE_IO_ERROR = -2,
    PL_FILE_COMPARE_OFFSET_OVERFLOW = -3
};

typedef struct {
    uint64_t differing_bytes;
    uint64_t reported_bytes;
    int truncated;
} pl_file_compare_result;

typedef enum {
    PL_FILE_KIND_UNKNOWN = 0,
    PL_FILE_KIND_ELF,
    PL_FILE_KIND_PE,
    PL_FILE_KIND_MZ,
    PL_FILE_KIND_ZIP,
    PL_FILE_KIND_PNG,
    PL_FILE_KIND_JPEG,
    PL_FILE_KIND_GZIP,
    PL_FILE_KIND_ZSTD,
    PL_FILE_KIND_PDF,
    PL_FILE_KIND_WAV,
    PL_FILE_KIND_SQLITE,
    PL_FILE_KIND_TAR
} pl_file_kind;

typedef enum {
    PL_FILE_BOM_NONE = 0,
    PL_FILE_BOM_UTF8,
    PL_FILE_BOM_UTF16_LE,
    PL_FILE_BOM_UTF16_BE
} pl_file_bom;

typedef struct {
    uint64_t bytes;
    uint64_t crlf_count;
    uint64_t lf_only_count;
    uint64_t cr_only_count;
    uint64_t nul_bytes;
    uint64_t control_bytes;
    pl_file_kind kind;
    pl_file_bom bom;
} pl_file_inspection_report;

const char *pl_file_kind_name(pl_file_kind kind);
const char *pl_file_bom_name(pl_file_bom bom);

/* Read-only format, BOM, control-byte and line-ending inspection. */
int pl_file_inspect_stream(FILE *input, pl_file_inspection_report *result);

/*
 * Compare two already-open binary streams without modifying either input.
 * At most max_rows differences are written to output; the scan itself is not
 * truncated. The result is replaced only after a complete successful scan.
 */
int pl_file_compare_stream(FILE *left, FILE *right, FILE *output,
                       uint64_t max_rows, pl_file_compare_result *result);

#ifdef __cplusplus
}
#endif

#endif
