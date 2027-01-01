#include "pytyliki_source.h"

#include <stdio.h>
#include <string.h>

#define SOURCE_BUFFER_SIZE ((size_t)PYTYLIKI_SOURCE_MAX_BYTES + 1u)

static int read_source(const char *path, char *buffer, size_t capacity,
                       size_t *length) {
    FILE *file;
    size_t read_count;
    int extra;
    if (path == NULL || buffer == NULL || length == NULL || capacity < 2u)
        return 0;
    file = fopen(path, "rb");
    if (file == NULL) return 0;
    read_count = fread(buffer, 1u, capacity, file);
    if (ferror(file)) {
        (void)fclose(file);
        return 0;
    }
    extra = fgetc(file);
    if (fclose(file) != 0) return 0;
    if (extra != EOF || read_count > PYTYLIKI_SOURCE_MAX_BYTES) return -1;
    *length = read_count;
    return 1;
}

int main(int argc, char **argv) {
    static char source[SOURCE_BUFFER_SIZE];
    static pytyliki_source_module_v1 module;
    pytyliki_source_report_v1 report;
    pytyliki_source_status_v1 status;
    size_t source_length = 0u;
    int read_status;
    uint32_t index;

    if (argc != 2) {
        (void)fprintf(stderr, "usage: pytyliki-source-check <file.ptl>\n");
        return 2;
    }
    read_status = read_source(argv[1], source, sizeof(source), &source_length);
    if (read_status == 0) {
        (void)fprintf(stderr, "pytyliki-source-check: cannot read '%s'\n", argv[1]);
        return 2;
    }
    if (read_status < 0) {
        (void)fprintf(stderr, "pytyliki-source-check: source exceeds 64 KiB\n");
        return 2;
    }

    status = pytyliki_source_parse_v1(source, source_length, &module, &report);
    if (status != PYTYLIKI_SOURCE_OK) {
        (void)fprintf(stderr, "%s:%u:%u: %s: %s\n", argv[1],
                      report.line, report.column,
                      pytyliki_source_status_code_v1(status), report.message);
        return 1;
    }

    (void)printf("Pytyliki Core v1: %s (target %s)\n",
                 module.module_name, module.target);
    (void)printf("verified functions=%u operations=%u\n",
                 module.function_count, module.operation_count);
    for (index = 0u; index < module.function_count; ++index) {
        const pytyliki_source_function_v1 *function =
            &module.functions[index];
        (void)printf("  %s: parameters=%u return=%s effects=0x%08x%s\n",
                     function->name, function->parameter_count,
                     pytyliki_source_type_name_v1(
                         (pytyliki_source_type_v1)function->return_type),
                     function->effects,
                     function->is_comptime != 0u ? " comptime" : "");
    }
    (void)puts("note: verification only; no code generation or execution occurred");
    return 0;
}
