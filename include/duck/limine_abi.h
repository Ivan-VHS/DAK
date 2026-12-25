#ifndef DUCK_LIMINE_ABI_H
#define DUCK_LIMINE_ABI_H

/*
 * DuckOS boot ABI declarations.
 * DuckOS-specific include structure, comments and layout assertions:
 * Copyright (c) 2026 Ivan-VHS.
 *
 * The request identifiers, marker values and binary field layouts below are
 * a reduced compatibility declaration based on the public Limine protocol
 * header. The full upstream header is not included in this repository.
 *
 * Protocol source:
 * https://github.com/Limine-Bootloader/limine-protocol
 * Commit: 877c2d4c50e170575f8b8e7fbf7b8fa89b1dc157
 * File: include/limine.h (blob 7fc9df9f358cf98f5f5a97e7c6daa5a9054df015)
 * Copyright (C) 2022-2026 Mintsuki and contributors.
 * SPDX-License-Identifier: 0BSD for the protocol declaration material.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <stddef.h>
#include <stdint.h>

#define LIMINE_REQUESTS_START_MARKER { \
    UINT64_C(0xf6b8f4b39de7d1ae), UINT64_C(0xfab91a6940fcb9cf), \
    UINT64_C(0x785c6ed015d3e316), UINT64_C(0x181e920a7852b9d9) \
}
#define LIMINE_REQUESTS_END_MARKER { \
    UINT64_C(0xadc0e0531bb10d03), UINT64_C(0x9572709f31764c62) \
}
#define LIMINE_BASE_REVISION(value) { \
    UINT64_C(0xf9562b2d5c95a6c8), UINT64_C(0x6a7b384944536bdc), (value) \
}
#define LIMINE_BASE_REVISION_SUPPORTED(value) ((value)[2] == 0)
#define LIMINE_COMMON_MAGIC UINT64_C(0xc7b1dd30df4c8b88), UINT64_C(0x0a82e883a194f07b)

#define LIMINE_BOOTLOADER_INFO_REQUEST_ID { LIMINE_COMMON_MAGIC, UINT64_C(0xf55038d8e2a1202f), UINT64_C(0x279426fcf5f59740) }
#define LIMINE_FIRMWARE_TYPE_REQUEST_ID { LIMINE_COMMON_MAGIC, UINT64_C(0x8c2f75d90bef28a8), UINT64_C(0x7045a4688eac00c3) }
#define LIMINE_STACK_SIZE_REQUEST_ID { LIMINE_COMMON_MAGIC, UINT64_C(0x224ef0460a8e8926), UINT64_C(0xe1cb0fc25f46ea3d) }
#define LIMINE_HHDM_REQUEST_ID { LIMINE_COMMON_MAGIC, UINT64_C(0x48dcf1cb8ad2b852), UINT64_C(0x63984e959a98244b) }
#define LIMINE_FRAMEBUFFER_REQUEST_ID { LIMINE_COMMON_MAGIC, UINT64_C(0x9d5827dcd881dd75), UINT64_C(0xa3148604f6fab11b) }
#define LIMINE_MEMMAP_REQUEST_ID { LIMINE_COMMON_MAGIC, UINT64_C(0x67cf3d9d378a806f), UINT64_C(0xe304acdfc50c3c62) }
#define LIMINE_MODULE_REQUEST_ID { LIMINE_COMMON_MAGIC, UINT64_C(0x3e7e279702be32af), UINT64_C(0xca1c4f3bd1280cee) }
#define LIMINE_EXECUTABLE_ADDRESS_REQUEST_ID { LIMINE_COMMON_MAGIC, UINT64_C(0x71ba76863cc55f63), UINT64_C(0xb2644a48c516a487) }

#define LIMINE_FRAMEBUFFER_RGB 1u

#define LIMINE_MEMMAP_USABLE 0u
#define LIMINE_MEMMAP_RESERVED 1u
#define LIMINE_MEMMAP_ACPI_RECLAIMABLE 2u
#define LIMINE_MEMMAP_ACPI_NVS 3u
#define LIMINE_MEMMAP_BAD_MEMORY 4u
#define LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE 5u
#define LIMINE_MEMMAP_EXECUTABLE_AND_MODULES 6u
#define LIMINE_MEMMAP_FRAMEBUFFER 7u
#define LIMINE_MEMMAP_RESERVED_MAPPED 8u

struct limine_uuid { uint32_t a; uint16_t b; uint16_t c; uint8_t d[8]; };

struct limine_file {
    uint64_t revision;
    void *address;
    uint64_t size;
    char *path;
    char *string;
    uint32_t media_type;
    uint32_t unused;
    uint8_t tftp_ipv4[4];
    uint32_t tftp_port;
    uint32_t partition_index;
    uint32_t mbr_disk_id;
    struct limine_uuid gpt_disk_uuid;
    struct limine_uuid gpt_part_uuid;
    struct limine_uuid part_uuid;
};

struct limine_bootloader_info_response { uint64_t revision; char *name; char *version; };
struct limine_bootloader_info_request { uint64_t id[4]; uint64_t revision; struct limine_bootloader_info_response *response; };
struct limine_firmware_type_response { uint64_t revision; uint64_t firmware_type; };
struct limine_firmware_type_request { uint64_t id[4]; uint64_t revision; struct limine_firmware_type_response *response; };
struct limine_stack_size_response { uint64_t revision; };
struct limine_stack_size_request { uint64_t id[4]; uint64_t revision; struct limine_stack_size_response *response; uint64_t stack_size; };
struct limine_hhdm_response { uint64_t revision; uint64_t offset; };
struct limine_hhdm_request { uint64_t id[4]; uint64_t revision; struct limine_hhdm_response *response; };

struct limine_video_mode {
    uint64_t pitch;
    uint64_t width;
    uint64_t height;
    uint16_t bpp;
    uint8_t memory_model;
    uint8_t red_mask_size;
    uint8_t red_mask_shift;
    uint8_t green_mask_size;
    uint8_t green_mask_shift;
    uint8_t blue_mask_size;
    uint8_t blue_mask_shift;
};

struct limine_framebuffer {
    void *address;
    uint64_t width;
    uint64_t height;
    uint64_t pitch;
    uint16_t bpp;
    uint8_t memory_model;
    uint8_t red_mask_size;
    uint8_t red_mask_shift;
    uint8_t green_mask_size;
    uint8_t green_mask_shift;
    uint8_t blue_mask_size;
    uint8_t blue_mask_shift;
    uint8_t unused[7];
    uint64_t edid_size;
    void *edid;
    uint64_t mode_count;
    struct limine_video_mode **modes;
    uint64_t upright_rotation;
};

struct limine_framebuffer_response { uint64_t revision; uint64_t framebuffer_count; struct limine_framebuffer **framebuffers; };
struct limine_framebuffer_request { uint64_t id[4]; uint64_t revision; struct limine_framebuffer_response *response; };
struct limine_memmap_entry { uint64_t base; uint64_t length; uint64_t type; };
struct limine_memmap_response { uint64_t revision; uint64_t entry_count; struct limine_memmap_entry **entries; };
struct limine_memmap_request { uint64_t id[4]; uint64_t revision; struct limine_memmap_response *response; };
struct limine_module_response { uint64_t revision; uint64_t module_count; struct limine_file **modules; };
struct limine_module_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_module_response *response;
    uint64_t internal_module_count;
    void **internal_modules;
};
#define LIMINE_RSDP_REQUEST_ID { LIMINE_COMMON_MAGIC, UINT64_C(0xc5e77b6b397e7b43), UINT64_C(0x27637845accdcf3c) }
struct limine_rsdp_response { uint64_t revision; void *address; };
struct limine_rsdp_request { uint64_t id[4]; uint64_t revision; struct limine_rsdp_response *response; };

struct limine_executable_address_response { uint64_t revision; uint64_t physical_base; uint64_t virtual_base; };
struct limine_executable_address_request { uint64_t id[4]; uint64_t revision; struct limine_executable_address_response *response; };

#if defined(__cplusplus)
#define DUCK_ABI_STATIC_ASSERT(condition, message) static_assert(condition, message)
#else
#define DUCK_ABI_STATIC_ASSERT(condition, message) _Static_assert(condition, message)
#endif

DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_bootloader_info_request) == 48u, "bootloader request ABI size");
DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_firmware_type_request) == 48u, "firmware request ABI size");
DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_hhdm_request) == 48u, "HHDM request ABI size");
DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_framebuffer) == 88u, "framebuffer ABI size");
DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_framebuffer_request) == 48u, "framebuffer request ABI size");
DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_memmap_entry) == 24u, "memory-map entry ABI size");
DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_memmap_request) == 48u, "memory-map request ABI size");
DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_rsdp_request) == 48u, "RSDP request ABI size");
DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_module_request) == 64u, "module request ABI size");
DUCK_ABI_STATIC_ASSERT(sizeof(struct limine_executable_address_request) == 48u, "image-address request ABI size");
DUCK_ABI_STATIC_ASSERT(offsetof(struct limine_framebuffer, width) == 8u, "framebuffer width offset");
DUCK_ABI_STATIC_ASSERT(offsetof(struct limine_framebuffer, bpp) == 32u, "framebuffer format offset");
DUCK_ABI_STATIC_ASSERT(offsetof(struct limine_file, size) == 16u, "module file size offset");

#undef DUCK_ABI_STATIC_ASSERT

#endif
