#include "file_integrity.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void require(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAILED: %s\n", message);
        exit(EXIT_FAILURE);
    }
}

static FILE *make_stream(const unsigned char *bytes, size_t length)
{
    FILE *stream = tmpfile();
    if (stream == NULL) return NULL;
    if (length != 0u && fwrite(bytes, 1u, length, stream) != length) {
        (void)fclose(stream);
        return NULL;
    }
    rewind(stream);
    return stream;
}

static void test_identical_streams(void)
{
    const unsigned char bytes[] = {0x00u, 0x7fu, 0x80u, 0xffu};
    FILE *left = make_stream(bytes, sizeof bytes);
    FILE *right = make_stream(bytes, sizeof bytes);
    FILE *output = tmpfile();
    pl_file_compare_result result = {99u, 99u, 1};

    require(left != NULL && right != NULL && output != NULL,
            "temporary streams should open");
    require(pl_file_compare_stream(left, right, output, 8u, &result) == PL_FILE_COMPARE_OK,
            "identical inputs should compare");
    require(result.differing_bytes == 0u && result.reported_bytes == 0u &&
            result.truncated == 0, "identical inputs should have no differences");
    (void)fclose(left);
    (void)fclose(right);
    (void)fclose(output);
}

static void test_byte_and_length_differences(void)
{
    const unsigned char left_bytes[] = {0x10u, 0x20u, 0x30u};
    const unsigned char right_bytes[] = {0x10u, 0x21u, 0x30u, 0x40u};
    FILE *left = make_stream(left_bytes, sizeof left_bytes);
    FILE *right = make_stream(right_bytes, sizeof right_bytes);
    FILE *output = tmpfile();
    pl_file_compare_result result = {0u, 0u, 0};

    require(left != NULL && right != NULL && output != NULL,
            "temporary streams should open");
    require(pl_file_compare_stream(left, right, output, 8u, &result) == PL_FILE_COMPARE_OK,
            "different-size inputs should compare");
    require(result.differing_bytes == 2u && result.reported_bytes == 2u &&
            result.truncated == 0, "one byte and one EOF difference should be counted");
    rewind(output);
    {
        char text[256] = {0};
        const size_t count = fread(text, 1u, sizeof text - 1u, output);
        require(count > 0u && strstr(text, "0x0000000000000001") != NULL,
                "output should contain the differing byte offset");
        require(strstr(text, "EOF -> 40") != NULL,
                "output should describe the extra right-side byte");
    }
    (void)fclose(left);
    (void)fclose(right);
    (void)fclose(output);
}

static void test_output_limit_does_not_limit_scan(void)
{
    const unsigned char left_bytes[] = {1u, 2u, 3u, 4u};
    const unsigned char right_bytes[] = {5u, 6u, 7u, 8u};
    FILE *left = make_stream(left_bytes, sizeof left_bytes);
    FILE *right = make_stream(right_bytes, sizeof right_bytes);
    FILE *output = tmpfile();
    pl_file_compare_result result = {0u, 0u, 0};

    require(left != NULL && right != NULL && output != NULL,
            "temporary streams should open");
    require(pl_file_compare_stream(left, right, output, 1u, &result) == PL_FILE_COMPARE_OK,
            "limited output comparison should succeed");
    require(result.differing_bytes == 4u && result.reported_bytes == 1u &&
            result.truncated == 1, "output cap must not truncate the scan");
    (void)fclose(left);
    (void)fclose(right);
    (void)fclose(output);
}

static void test_empty_streams_and_invalid_arguments(void)
{
    FILE *left = make_stream(NULL, 0u);
    FILE *right = make_stream(NULL, 0u);
    FILE *output = tmpfile();
    pl_file_compare_result result = {7u, 7u, 1};

    require(left != NULL && right != NULL && output != NULL,
            "empty temporary streams should open");
    require(pl_file_compare_stream(left, right, output, 0u, &result) == PL_FILE_COMPARE_OK,
            "empty inputs should compare");
    require(result.differing_bytes == 0u && result.reported_bytes == 0u &&
            result.truncated == 0, "empty inputs should be equal");
    require(pl_file_compare_stream(NULL, right, output, 1u, &result) ==
            PL_FILE_COMPARE_INVALID_ARGUMENT, "null input should be rejected");
    (void)fclose(left);
    (void)fclose(right);
    (void)fclose(output);
}


static void test_file_inspection_reports_bom_line_endings_and_controls(void)
{
    const unsigned char bytes[] = {
        0xefu, 0xbbu, 0xbfu, 'a', '\r', '\n', 'b', '\n', 'c', '\r', 0u, 1u
    };
    FILE *stream = make_stream(bytes, sizeof bytes);
    pl_file_inspection_report report = {0};

    require(stream != NULL, "inspection fixture should open");
    require(pl_file_inspect_stream(stream, &report) == PL_FILE_COMPARE_OK,
            "file inspection should succeed");
    require(report.bytes == sizeof bytes, "inspection should count every byte");
    require(report.bom == PL_FILE_BOM_UTF8, "inspection should recognize UTF-8 BOM");
    require(report.crlf_count == 1u && report.lf_only_count == 1u &&
            report.cr_only_count == 1u, "inspection should distinguish line-ending forms");
    require(report.nul_bytes == 1u && report.control_bytes == 1u,
            "inspection should count NUL and other control bytes separately");
    require(report.kind == PL_FILE_KIND_UNKNOWN,
            "text fixture should not be misclassified as a known binary format");
    rewind(stream);
    {
        unsigned char original[sizeof bytes] = {0};
        require(fread(original, 1u, sizeof original, stream) == sizeof original,
                "inspection input should remain readable");
        require(memcmp(original, bytes, sizeof bytes) == 0,
                "inspection must not modify the source bytes");
    }
    (void)fclose(stream);
}

static void test_file_inspection_recognizes_elf_and_pe_headers(void)
{
    const unsigned char elf[] = {0x7fu, 'E', 'L', 'F', 2u, 1u, 1u, 0u};
    unsigned char pe[68] = {0};
    FILE *elf_stream = make_stream(elf, sizeof elf);
    FILE *pe_stream;
    pl_file_inspection_report report = {0};

    require(elf_stream != NULL, "ELF fixture should open");
    require(pl_file_inspect_stream(elf_stream, &report) == PL_FILE_COMPARE_OK,
            "ELF inspection should succeed");
    require(report.kind == PL_FILE_KIND_ELF, "ELF magic should be recognized");
    (void)fclose(elf_stream);

    pe[0] = 'M';
    pe[1] = 'Z';
    pe[0x3c] = 64u;
    pe[64] = 'P';
    pe[65] = 'E';
    pe[66] = 0u;
    pe[67] = 0u;
    pe_stream = make_stream(pe, sizeof pe);
    require(pe_stream != NULL, "PE fixture should open");
    report = (pl_file_inspection_report){0};
    require(pl_file_inspect_stream(pe_stream, &report) == PL_FILE_COMPARE_OK,
            "PE inspection should succeed");
    require(report.kind == PL_FILE_KIND_PE, "PE header signature should be recognized");
    (void)fclose(pe_stream);
}

static void test_file_inspection_handles_empty_stream(void)
{
    FILE *stream = make_stream(NULL, 0u);
    pl_file_inspection_report report = {0};

    require(stream != NULL, "empty file stream should open");
    require(pl_file_inspect_stream(stream, &report) == PL_FILE_COMPARE_OK,
            "empty file inspection should succeed");
    require(report.bytes == 0u && report.kind == PL_FILE_KIND_UNKNOWN &&
            report.bom == PL_FILE_BOM_NONE,
            "empty file should be explicitly measurable without a false format");
    (void)fclose(stream);
}

static void test_file_inspection_rejects_invalid_arguments(void)
{
    FILE *stream = make_stream(NULL, 0u);
    pl_file_inspection_report report = {123u, 0u, 0u, 0u, 0u, 0u,
                                         PL_FILE_KIND_PDF, PL_FILE_BOM_UTF8};

    require(stream != NULL, "empty inspection stream should open");
    require(pl_file_inspect_stream(NULL, &report) == PL_FILE_COMPARE_INVALID_ARGUMENT,
            "null inspection input should be rejected");
    require(pl_file_inspect_stream(stream, NULL) == PL_FILE_COMPARE_INVALID_ARGUMENT,
            "null inspection result should be rejected");
    require(report.bytes == 123u && report.kind == PL_FILE_KIND_PDF &&
            report.bom == PL_FILE_BOM_UTF8,
            "invalid calls must leave the report unchanged");
    (void)fclose(stream);
}

int main(void)
{
    test_identical_streams();
    test_byte_and_length_differences();
    test_output_limit_does_not_limit_scan();
    test_empty_streams_and_invalid_arguments();
    test_file_inspection_reports_bom_line_endings_and_controls();
    test_file_inspection_recognizes_elf_and_pe_headers();
    test_file_inspection_handles_empty_stream();
    test_file_inspection_rejects_invalid_arguments();
    puts("Pytyliki file-integrity tests passed.");
    return 0;
}
