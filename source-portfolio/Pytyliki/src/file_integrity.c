#include "file_integrity.h"

#include <inttypes.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>

#define PL_FILE_COMPARE_CHUNK_SIZE 4096u

static int write_difference(FILE *output, uint64_t offset,
                            int left_has_byte, unsigned char left_byte,
                            int right_has_byte, unsigned char right_byte)
{
    int written;

    if (left_has_byte && right_has_byte) {
        written = fprintf(output, "0x%016" PRIx64 "  %02X -> %02X\n",
                          offset, (unsigned)left_byte, (unsigned)right_byte);
    } else if (left_has_byte) {
        written = fprintf(output, "0x%016" PRIx64 "  %02X -> EOF\n",
                          offset, (unsigned)left_byte);
    } else {
        written = fprintf(output, "0x%016" PRIx64 "  EOF -> %02X\n",
                          offset, (unsigned)right_byte);
    }

    return written < 0 || ferror(output) ? PL_FILE_COMPARE_IO_ERROR : PL_FILE_COMPARE_OK;
}

static int read_chunk(FILE *input, unsigned char *buffer,
                      size_t capacity, size_t *read_count)
{
    size_t total = 0u;

    if (input == NULL || buffer == NULL || read_count == NULL) {
        return PL_FILE_COMPARE_INVALID_ARGUMENT;
    }

    while (total < capacity) {
        const size_t amount = fread(buffer + total, 1u, capacity - total, input);
        total += amount;

        if (ferror(input)) return PL_FILE_COMPARE_IO_ERROR;
        if (feof(input)) break;
        if (amount == 0u) return PL_FILE_COMPARE_IO_ERROR;
    }

    *read_count = total;
    return PL_FILE_COMPARE_OK;
}

int pl_file_compare_stream(FILE *left, FILE *right, FILE *output,
                       uint64_t max_rows, pl_file_compare_result *result)
{
    unsigned char left_buffer[PL_FILE_COMPARE_CHUNK_SIZE];
    unsigned char right_buffer[PL_FILE_COMPARE_CHUNK_SIZE];
    pl_file_compare_result next = {0u, 0u, 0};
    uint64_t offset = 0u;

    if (left == NULL || right == NULL || output == NULL || result == NULL) {
        return PL_FILE_COMPARE_INVALID_ARGUMENT;
    }

    for (;;) {
        size_t left_count = 0u;
        size_t right_count = 0u;
        size_t span;
        size_t index;

        if (read_chunk(left, left_buffer, sizeof left_buffer, &left_count) != PL_FILE_COMPARE_OK ||
            read_chunk(right, right_buffer, sizeof right_buffer, &right_count) != PL_FILE_COMPARE_OK) {
            return PL_FILE_COMPARE_IO_ERROR;
        }
        span = left_count > right_count ? left_count : right_count;
        if (span == 0u) break;

        for (index = 0u; index < span; ++index) {
            const int left_has_byte = index < left_count;
            const int right_has_byte = index < right_count;
            const unsigned char left_byte = left_has_byte ? left_buffer[index] : 0u;
            const unsigned char right_byte = right_has_byte ? right_buffer[index] : 0u;
            const int differs = !left_has_byte || !right_has_byte ||
                                left_byte != right_byte;

            if (differs) {
                if (next.differing_bytes == UINT64_MAX) {
                    return PL_FILE_COMPARE_OFFSET_OVERFLOW;
                }
                ++next.differing_bytes;

                if (next.reported_bytes < max_rows) {
                    const int status = write_difference(
                        output, offset, left_has_byte, left_byte,
                        right_has_byte, right_byte);
                    if (status != PL_FILE_COMPARE_OK) return status;
                    ++next.reported_bytes;
                }
            }

            if (offset == UINT64_MAX) return PL_FILE_COMPARE_OFFSET_OVERFLOW;
            ++offset;
        }
    }

    next.truncated = next.differing_bytes > next.reported_bytes;
    *result = next;
    return PL_FILE_COMPARE_OK;
}


#define PL_FILE_INSPECT_PREFIX_SIZE 4096u

const char *pl_file_kind_name(pl_file_kind kind)
{
    switch (kind) {
    case PL_FILE_KIND_ELF: return "ELF executable";
    case PL_FILE_KIND_PE: return "PE executable";
    case PL_FILE_KIND_MZ: return "MZ executable";
    case PL_FILE_KIND_ZIP: return "ZIP archive";
    case PL_FILE_KIND_PNG: return "PNG image";
    case PL_FILE_KIND_JPEG: return "JPEG image";
    case PL_FILE_KIND_GZIP: return "GZIP stream";
    case PL_FILE_KIND_ZSTD: return "Zstandard stream";
    case PL_FILE_KIND_PDF: return "PDF document";
    case PL_FILE_KIND_WAV: return "WAV audio";
    case PL_FILE_KIND_SQLITE: return "SQLite database";
    case PL_FILE_KIND_TAR: return "TAR archive";
    case PL_FILE_KIND_UNKNOWN: default: return "unknown";
    }
}

const char *pl_file_bom_name(pl_file_bom bom)
{
    switch (bom) {
    case PL_FILE_BOM_UTF8: return "UTF-8";
    case PL_FILE_BOM_UTF16_LE: return "UTF-16 LE";
    case PL_FILE_BOM_UTF16_BE: return "UTF-16 BE";
    case PL_FILE_BOM_NONE: default: return "none";
    }
}

static pl_file_kind detect_file_kind(const unsigned char *prefix, size_t size)
{
    if (prefix == NULL) return PL_FILE_KIND_UNKNOWN;

    if (size >= 4u && prefix[0] == 0x7fu &&
        prefix[1] == (unsigned char)'E' &&
        prefix[2] == (unsigned char)'L' &&
        prefix[3] == (unsigned char)'F') {
        return PL_FILE_KIND_ELF;
    }
    if (size >= 12u && memcmp(prefix, "RIFF", 4u) == 0 &&
        memcmp(prefix + 8u, "WAVE", 4u) == 0) {
        return PL_FILE_KIND_WAV;
    }
    if (size >= 8u &&
        prefix[0] == 0x89u && memcmp(prefix + 1u, "PNG\r\n\x1a\n", 7u) == 0) {
        return PL_FILE_KIND_PNG;
    }
    if (size >= 3u && prefix[0] == 0xffu &&
        prefix[1] == 0xd8u && prefix[2] == 0xffu) {
        return PL_FILE_KIND_JPEG;
    }
    if (size >= 4u && prefix[0] == (unsigned char)'P' &&
        prefix[1] == (unsigned char)'K' &&
        (prefix[2] == 0x03u || prefix[2] == 0x05u || prefix[2] == 0x07u) &&
        (prefix[3] == 0x04u || prefix[3] == 0x06u || prefix[3] == 0x08u)) {
        return PL_FILE_KIND_ZIP;
    }
    if (size >= 4u && prefix[0] == 0x1fu && prefix[1] == 0x8bu) {
        return PL_FILE_KIND_GZIP;
    }
    if (size >= 4u && prefix[0] == 0x28u && prefix[1] == 0xb5u &&
        prefix[2] == 0x2fu && prefix[3] == 0xfdu) {
        return PL_FILE_KIND_ZSTD;
    }
    if (size >= 5u && memcmp(prefix, "%PDF-", 5u) == 0) {
        return PL_FILE_KIND_PDF;
    }
    if (size >= 16u && memcmp(prefix, "SQLite format 3\0", 16u) == 0) {
        return PL_FILE_KIND_SQLITE;
    }
    if (size >= 262u && memcmp(prefix + 257u, "ustar", 5u) == 0) {
        return PL_FILE_KIND_TAR;
    }
    if (size >= 2u && prefix[0] == (unsigned char)'M' &&
        prefix[1] == (unsigned char)'Z') {
        if (size >= 64u) {
            const uint32_t pe_offset =
                (uint32_t)prefix[0x3cu] |
                ((uint32_t)prefix[0x3du] << 8u) |
                ((uint32_t)prefix[0x3eu] << 16u) |
                ((uint32_t)prefix[0x3fu] << 24u);
            if (pe_offset <= size && size - (size_t)pe_offset >= 4u &&
                memcmp(prefix + pe_offset, "PE\0\0", 4u) == 0) {
                return PL_FILE_KIND_PE;
            }
        }
        return PL_FILE_KIND_MZ;
    }

    return PL_FILE_KIND_UNKNOWN;
}

static pl_file_bom detect_bom(const unsigned char *prefix, size_t size)
{
    if (prefix == NULL) return PL_FILE_BOM_NONE;
    if (size >= 3u && prefix[0] == 0xefu &&
        prefix[1] == 0xbbu && prefix[2] == 0xbfu) {
        return PL_FILE_BOM_UTF8;
    }
    if (size >= 2u && prefix[0] == 0xffu && prefix[1] == 0xfeu) {
        return PL_FILE_BOM_UTF16_LE;
    }
    if (size >= 2u && prefix[0] == 0xfeu && prefix[1] == 0xffu) {
        return PL_FILE_BOM_UTF16_BE;
    }
    return PL_FILE_BOM_NONE;
}

int pl_file_inspect_stream(FILE *input, pl_file_inspection_report *result)
{
    unsigned char buffer[PL_FILE_COMPARE_CHUNK_SIZE];
    unsigned char prefix[PL_FILE_INSPECT_PREFIX_SIZE];
    size_t prefix_size = 0u;
    int previous_was_cr = 0;
    pl_file_inspection_report next = {0};

    if (input == NULL || result == NULL) return PL_FILE_COMPARE_INVALID_ARGUMENT;

    for (;;) {
        size_t count = 0u;
        size_t index;
        const int read_status = read_chunk(input, buffer, sizeof buffer, &count);
        if (read_status != PL_FILE_COMPARE_OK) return read_status;
        if (count == 0u) break;

        if (prefix_size < sizeof prefix) {
            size_t copy_count = sizeof prefix - prefix_size;
            if (copy_count > count) copy_count = count;
            memcpy(prefix + prefix_size, buffer, copy_count);
            prefix_size += copy_count;
        }

        for (index = 0u; index < count; ++index) {
            const unsigned char byte = buffer[index];

            if (next.bytes == UINT64_MAX) return PL_FILE_COMPARE_OFFSET_OVERFLOW;
            ++next.bytes;

            if (byte == 0u) ++next.nul_bytes;
            if (byte != 0u && byte < 0x20u && byte != 0x09u &&
                byte != 0x0bu && byte != 0x0cu && byte != 0x0du) {
                ++next.control_bytes;
            }

            if (previous_was_cr) {
                if (byte == 0x0au) {
                    ++next.crlf_count;
                    previous_was_cr = 0;
                    continue;
                }
                ++next.cr_only_count;
                previous_was_cr = 0;
            }

            if (byte == 0x0du) {
                previous_was_cr = 1;
            } else if (byte == 0x0au) {
                ++next.lf_only_count;
            }
        }
    }

    if (previous_was_cr) ++next.cr_only_count;
    next.kind = detect_file_kind(prefix, prefix_size);
    next.bom = detect_bom(prefix, prefix_size);
    *result = next;
    return PL_FILE_COMPARE_OK;
}
