#include "kremniy_frontend.h"

#include <stdio.h>
#include <string.h>

#define SOURCE_CAP ((size_t)KREMNIY_MAX_SOURCE_BYTES + 1u)

static int read_source(FILE *stream, char *buffer, size_t capacity,
                       size_t *out_length) {
    size_t count = fread(buffer, 1u, capacity, stream);
    if (ferror(stream)) return 0;
    if (count == capacity) return -1;
    *out_length = count;
    return 1;
}

int main(int argc, char **argv) {
    char source[SOURCE_CAP];
    size_t source_length = 0u;
    FILE *stream;
    kremniy_report_v1 report;
    kremniy_status status;
    int read_status;

    if (argc != 3 || strcmp(argv[1], "--check") != 0) {
        (void)fprintf(stderr, "usage: pytyliki-kremniy --check <file|->\n");
        return 2;
    }
    stream = strcmp(argv[2], "-") == 0 ? stdin : fopen(argv[2], "rb");
    if (stream == NULL) {
        (void)fprintf(stderr, "KREMNIY-0001: cannot open input\n");
        return 2;
    }
    read_status = read_source(stream, source, SOURCE_CAP, &source_length);
    if (stream != stdin) (void)fclose(stream);
    if (read_status <= 0) {
        (void)fprintf(stderr, "KREMNIY-0002: source read failed or exceeds 64 KiB\n");
        return 2;
    }
    status = kremniy_validate_source(source, source_length, &report);
    if (status != KREMNIY_OK) {
        if (report.layout_status != PL_LAYOUT_OK) {
            (void)fprintf(stderr, "%s at %u:%u: %s\n",
                          pl_layout_status_string((pl_layout_status)report.layout_status),
                          report.line, report.column, report.message);
        } else {
            (void)fprintf(stderr, "%s at %u:%u: %s\n",
                          kremniy_status_code(status), report.line,
                          report.column, report.message);
        }
        return 1;
    }
    (void)printf("KREMNIY_FRONTEND:PASS types=%u contracts=%u regions=%u irqs=%u barriers=%u\n",
                 report.type_count, report.contract_count, report.region_count,
                 report.irq_count, report.barrier_count);
    return 0;
}
