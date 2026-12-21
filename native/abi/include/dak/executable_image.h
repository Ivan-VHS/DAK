#ifndef DAK_EXECUTABLE_IMAGE_H
#define DAK_EXECUTABLE_IMAGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_IMAGE_MAX_SEGMENTS 128u
#define DAK_IMAGE_MAX_SECTIONS 96u
#define DAK_IMAGE_MAX_FAT_SLICES 32u

typedef enum dak_image_format {
    DAK_IMAGE_FORMAT_UNKNOWN = 0,
    DAK_IMAGE_FORMAT_ELF64,
    DAK_IMAGE_FORMAT_PE32_PLUS,
    DAK_IMAGE_FORMAT_MACHO64,
    DAK_IMAGE_FORMAT_FAT_MACHO
} dak_image_format;

typedef enum dak_image_architecture {
    DAK_IMAGE_ARCH_UNKNOWN = 0,
    DAK_IMAGE_ARCH_X86_64,
    DAK_IMAGE_ARCH_AARCH64
} dak_image_architecture;

typedef enum dak_image_status {
    DAK_IMAGE_OK = 0,
    DAK_IMAGE_INVALID_ARGUMENT,
    DAK_IMAGE_TOO_SMALL,
    DAK_IMAGE_BAD_MAGIC,
    DAK_IMAGE_UNSUPPORTED_FORMAT,
    DAK_IMAGE_UNSUPPORTED_ARCH,
    DAK_IMAGE_INVALID_HEADER,
    DAK_IMAGE_OUT_OF_BOUNDS,
    DAK_IMAGE_INVALID_LAYOUT,
    DAK_IMAGE_WX_SEGMENT,
    DAK_IMAGE_LIMIT_EXCEEDED
} dak_image_status;

typedef struct dak_image_info {
    dak_image_format format;
    dak_image_architecture architecture;
    uint64_t entry_point;
    uint64_t image_base;
    uint64_t image_size;
    uint32_t segment_count;
    uint32_t section_count;
    uint32_t slice_count;
    uint32_t flags;
} dak_image_info;

typedef struct dak_image_error {
    dak_image_status status;
    size_t offset;
    char message[128];
} dak_image_error;

/*
 * Inspect a complete in-memory image without allocating or executing it.
 * Supported: little-endian ELF64, PE32+, thin Mach-O 64 and universal FAT
 * Mach-O containing supported 64-bit slices. Import resolution, relocation,
 * signature verification, mapping and execution are deliberately separate.
 */
dak_image_status dak_image_inspect(
    const void *image, size_t image_bytes,
    dak_image_info *info, dak_image_error *error);

const char *dak_image_format_name(dak_image_format format);
const char *dak_image_status_name(dak_image_status status);

#ifdef __cplusplus
}
#endif
#endif
