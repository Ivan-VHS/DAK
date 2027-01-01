#include "core.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const fixture_path = "pytyliki_source_review_fixture.c";

static void write_fixture(const char *source) {
    FILE *file = fopen(fixture_path, "wb");
    assert(file != NULL);
    assert(fwrite(source, 1u, strlen(source), file) == strlen(source));
    assert(fclose(file) == 0);
}

static void test_code_only_markers_are_reported(void) {
    const char *source =
        "/* __rdtsc __m512 volatile alignas */\n"
        "const char *description = \"__cpuid _mm_ __builtin_prefetch\";\n"
        "char marker = '_'; // asm volatile __rdtsc\n"
        "void kernel(void) {\n"
        "    __cpuid(regs, 1);\n"
        "    __m256 vector;\n"
        "    _mm_prefetch(pointer, 0);\n"
        "    atomic_thread_fence(memory_order_relaxed);\n"
        "}\n";
    pl_analysis totals = {0u, 0u, 0u};
    char details[2048];

    write_fixture(source);
    assert(pl_analyze_file(fixture_path, &totals, details, sizeof(details)) == 0);
    assert(totals.files_scanned == 1u);
    assert(totals.read_errors == 0u);
    /* __cpuid + __m256 + _mm_ + _mm_prefetch + atomic fence + relaxed ordering. */
    assert(totals.findings == 6u);
    assert(strstr(details, "line 5: CPUID feature discovery") != NULL);
    assert(strstr(details, "line 6: wide-vector type") != NULL);
    assert(strstr(details, "line 7: x86 SIMD intrinsic") != NULL);
    assert(strstr(details, "line 7: cache prefetch hint") != NULL);
    assert(strstr(details, "line 8: memory fence") != NULL);
    assert(strstr(details, "line 8: relaxed atomic ordering") != NULL);
    assert(strstr(details, "timestamp-counter use") == NULL);
    assert(strstr(details, "512-bit vector type") == NULL);
    assert(remove(fixture_path) == 0);
}

static void test_detail_buffer_truncation_does_not_change_counts(void) {
    pl_analysis totals = {0u, 0u, 0u};
    char details[1] = {'x'};
    write_fixture("void f(void) { __cpuid(x, 0); __rdtsc(); }\n");
    assert(pl_analyze_file(fixture_path, &totals, details, sizeof(details)) == 0);
    assert(details[0] == '\0');
    assert(totals.findings == 2u);
    assert(remove(fixture_path) == 0);
}

static void test_oversized_input_is_rejected_before_analysis(void) {
    FILE *file;
    char *oversized = (char *)malloc((size_t)PL_ANALYSIS_MAX_SOURCE_BYTES + 1u);
    pl_analysis totals = {0u, 0u, 0u};
    char details[32];

    assert(oversized != NULL);
    memset(oversized, 'x', (size_t)PL_ANALYSIS_MAX_SOURCE_BYTES + 1u);
    file = fopen(fixture_path, "wb");
    assert(file != NULL);
    assert(fwrite(oversized, 1u, (size_t)PL_ANALYSIS_MAX_SOURCE_BYTES + 1u, file) ==
           (size_t)PL_ANALYSIS_MAX_SOURCE_BYTES + 1u);
    assert(fclose(file) == 0);
    free(oversized);

    assert(pl_analyze_file(fixture_path, &totals, details, sizeof(details)) != 0);
    assert(totals.files_scanned == 0u);
    assert(totals.findings == 0u);
    assert(totals.read_errors == 1u);
    assert(details[0] == '\0');
    assert(remove(fixture_path) == 0);
}

static void test_missing_path_is_reported(void) {
    pl_analysis totals = {0u, 0u, 0u};
    char details[32];
    assert(pl_analyze_file("pytyliki_missing_source_review_fixture.c",
                           &totals, details, sizeof(details)) != 0);
    assert(totals.read_errors == 1u);
    assert(totals.files_scanned == 0u);
}

int main(void) {
    test_code_only_markers_are_reported();
    test_detail_buffer_truncation_does_not_change_counts();
    test_oversized_input_is_rejected_before_analysis();
    test_missing_path_is_reported();
    puts("Pytyliki bounded C source-review lexer tests passed");
    return 0;
}
