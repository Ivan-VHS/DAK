#include "dak/executable_image.h"

#include <stdio.h>
#include <string.h>

#define ELF_PT_LOAD 1u
#define ELF_PF_X 1u
#define ELF_PF_W 2u
#define PE_IMAGE_FILE_MACHINE_AMD64 0x8664u
#define PE_IMAGE_FILE_MACHINE_ARM64 0xaa64u
#define PE_IMAGE_NT_OPTIONAL_HDR64_MAGIC 0x20bu
#define PE_SCN_MEM_EXECUTE 0x20000000u
#define PE_SCN_MEM_WRITE 0x80000000u
#define MACHO_MAGIC_64 0xfeedfacfu
#define MACHO_MAGIC_FAT 0xcafebabeu
#define MACHO_MAGIC_FAT64 0xcafebabfu
#define MACHO_CPU_TYPE_X86_64 0x01000007u
#define MACHO_CPU_TYPE_ARM64 0x0100000cu
#define MACHO_LC_SEGMENT_64 0x19u
#define MACHO_LC_MAIN 0x80000028u
#define MACHO_VM_PROT_WRITE 2u
#define MACHO_VM_PROT_EXECUTE 4u

typedef struct image_range {
    uint64_t start;
    uint64_t length;
} image_range;

static int range_ok(size_t total, uint64_t offset, uint64_t length) {
    return offset <= (uint64_t)total && length <= (uint64_t)total - offset;
}

static int add_u64(uint64_t left, uint64_t right, uint64_t *result) {
    if (right > UINT64_MAX - left) return 0;
    *result = left + right;
    return 1;
}

static uint16_t le16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}
static uint64_t le64(const uint8_t *p) {
    return (uint64_t)le32(p) | ((uint64_t)le32(p + 4u) << 32u);
}
static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24u) | ((uint32_t)p[1] << 16u) |
           ((uint32_t)p[2] << 8u) | (uint32_t)p[3];
}
static uint64_t be64(const uint8_t *p) {
    return ((uint64_t)be32(p) << 32u) | (uint64_t)be32(p + 4u);
}
static int power_of_two_u32(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}
static int power_of_two_u64(uint64_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static dak_image_status fail(dak_image_error *error, dak_image_status status,
                             size_t offset, const char *message) {
    if (error != NULL) {
        error->status = status;
        error->offset = offset;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static dak_image_architecture architecture_from_elf(uint16_t machine) {
    if (machine == 62u) return DAK_IMAGE_ARCH_X86_64;
    if (machine == 183u) return DAK_IMAGE_ARCH_AARCH64;
    return DAK_IMAGE_ARCH_UNKNOWN;
}

static dak_image_architecture architecture_from_pe(uint16_t machine) {
    if (machine == PE_IMAGE_FILE_MACHINE_AMD64) return DAK_IMAGE_ARCH_X86_64;
    if (machine == PE_IMAGE_FILE_MACHINE_ARM64) return DAK_IMAGE_ARCH_AARCH64;
    return DAK_IMAGE_ARCH_UNKNOWN;
}

static dak_image_architecture architecture_from_macho(uint32_t machine) {
    if (machine == MACHO_CPU_TYPE_X86_64) return DAK_IMAGE_ARCH_X86_64;
    if (machine == MACHO_CPU_TYPE_ARM64) return DAK_IMAGE_ARCH_AARCH64;
    return DAK_IMAGE_ARCH_UNKNOWN;
}

static dak_image_status inspect_elf64(const uint8_t *p, size_t n,
                                      dak_image_info *info,
                                      dak_image_error *error) {
    uint16_t type, machine, header_size, program_entry_size, program_count;
    uint64_t entry, program_offset, table_bytes;
    image_range ranges[DAK_IMAGE_MAX_SEGMENTS];
    uint32_t range_count = 0u;
    int entry_executable = 0;
    uint16_t i;

    if (n < 64u) return fail(error, DAK_IMAGE_TOO_SMALL, n, "ELF64 header is truncated");
    if (p[4] != 2u || p[5] != 1u || p[6] != 1u)
        return fail(error, DAK_IMAGE_UNSUPPORTED_FORMAT, 4u,
                    "only little-endian ELF64 version 1 is supported");
    type = le16(p + 16u);
    machine = le16(p + 18u);
    if (type != 2u && type != 3u)
        return fail(error, DAK_IMAGE_UNSUPPORTED_FORMAT, 16u,
                    "ELF type must be ET_EXEC or ET_DYN");
    info->architecture = architecture_from_elf(machine);
    if (info->architecture == DAK_IMAGE_ARCH_UNKNOWN)
        return fail(error, DAK_IMAGE_UNSUPPORTED_ARCH, 18u, "unsupported ELF machine");
    entry = le64(p + 24u);
    program_offset = le64(p + 32u);
    header_size = le16(p + 52u);
    program_entry_size = le16(p + 54u);
    program_count = le16(p + 56u);
    if (header_size != 64u || program_entry_size != 56u ||
        program_count == 0u || program_count > DAK_IMAGE_MAX_SEGMENTS)
        return fail(error, DAK_IMAGE_INVALID_HEADER, 52u,
                    "invalid ELF64 header or program-header dimensions");
    table_bytes = (uint64_t)program_entry_size * program_count;
    if (!range_ok(n, program_offset, table_bytes))
        return fail(error, DAK_IMAGE_OUT_OF_BOUNDS, 32u,
                    "ELF program-header table is outside the image");

    for (i = 0u; i < program_count; ++i) {
        const size_t at = (size_t)(program_offset + (uint64_t)i * 56u);
        const uint32_t kind = le32(p + at);
        const uint32_t flags = le32(p + at + 4u);
        const uint64_t file_offset = le64(p + at + 8u);
        const uint64_t virtual_address = le64(p + at + 16u);
        const uint64_t file_size = le64(p + at + 32u);
        const uint64_t memory_size = le64(p + at + 40u);
        const uint64_t alignment = le64(p + at + 48u);
        uint64_t end;
        uint32_t j;
        if (kind != ELF_PT_LOAD) continue;
        if (memory_size == 0u || file_size > memory_size ||
            !range_ok(n, file_offset, file_size) ||
            !add_u64(virtual_address, memory_size, &end))
            return fail(error, DAK_IMAGE_INVALID_LAYOUT, at,
                        "ELF load segment has invalid file or virtual bounds");
        if (alignment > 1u &&
            (!power_of_two_u64(alignment) ||
             (file_offset % alignment) != (virtual_address % alignment)))
            return fail(error, DAK_IMAGE_INVALID_LAYOUT, at + 48u,
                        "ELF segment alignment is invalid");
        if ((flags & (ELF_PF_W | ELF_PF_X)) == (ELF_PF_W | ELF_PF_X))
            return fail(error, DAK_IMAGE_WX_SEGMENT, at + 4u,
                        "ELF writable executable segments are rejected");
        for (j = 0u; j < range_count; ++j) {
            uint64_t old_end;
            if (!add_u64(ranges[j].start, ranges[j].length, &old_end) ||
                (virtual_address < old_end && ranges[j].start < end))
                return fail(error, DAK_IMAGE_INVALID_LAYOUT, at + 16u,
                            "ELF load segments overlap in virtual memory");
        }
        ranges[range_count].start = virtual_address;
        ranges[range_count].length = memory_size;
        ++range_count;
        if ((flags & ELF_PF_X) != 0u && entry >= virtual_address &&
            entry < end && entry - virtual_address < file_size)
            entry_executable = 1;
        if (range_count == 1u || virtual_address < info->image_base)
            info->image_base = virtual_address;
        if (end > info->image_size) info->image_size = end;
    }
    if (range_count == 0u || !entry_executable)
        return fail(error, DAK_IMAGE_INVALID_LAYOUT, 24u,
                    "ELF entry point is not inside an executable load segment");
    info->image_size -= info->image_base;
    info->format = DAK_IMAGE_FORMAT_ELF64;
    info->entry_point = entry;
    info->segment_count = range_count;
    info->section_count = 0u;
    info->slice_count = 1u;
    info->flags = (uint32_t)type;
    return DAK_IMAGE_OK;
}

static dak_image_status inspect_pe32_plus(const uint8_t *p, size_t n,
                                          dak_image_info *info,
                                          dak_image_error *error) {
    uint32_t nt_offset, section_alignment, file_alignment, size_image, size_headers;
    uint16_t machine, section_count, optional_bytes;
    uint64_t image_base;
    uint32_t entry_rva;
    uint64_t section_table;
    image_range raw_ranges[DAK_IMAGE_MAX_SECTIONS];
    image_range virtual_ranges[DAK_IMAGE_MAX_SECTIONS];
    uint32_t raw_count = 0u, virtual_count = 0u;
    int entry_executable = 0;
    uint16_t i;

    if (n < 64u) return fail(error, DAK_IMAGE_TOO_SMALL, n, "DOS header is truncated");
    if (le16(p) != 0x5a4du)
        return fail(error, DAK_IMAGE_BAD_MAGIC, 0u, "missing DOS MZ signature");
    nt_offset = le32(p + 0x3cu);
    if (!range_ok(n, nt_offset, 24u))
        return fail(error, DAK_IMAGE_OUT_OF_BOUNDS, 0x3cu, "PE header offset is outside the image");
    if (le32(p + nt_offset) != 0x00004550u)
        return fail(error, DAK_IMAGE_BAD_MAGIC, nt_offset, "missing PE signature");
    machine = le16(p + nt_offset + 4u);
    info->architecture = architecture_from_pe(machine);
    if (info->architecture == DAK_IMAGE_ARCH_UNKNOWN)
        return fail(error, DAK_IMAGE_UNSUPPORTED_ARCH, nt_offset + 4u, "unsupported PE machine");
    section_count = le16(p + nt_offset + 6u);
    optional_bytes = le16(p + nt_offset + 20u);
    if (section_count == 0u || section_count > DAK_IMAGE_MAX_SECTIONS ||
        optional_bytes < 112u)
        return fail(error, DAK_IMAGE_INVALID_HEADER, nt_offset + 6u,
                    "PE section count or optional-header size is invalid");
    if (!range_ok(n, (uint64_t)nt_offset + 24u, optional_bytes))
        return fail(error, DAK_IMAGE_OUT_OF_BOUNDS, nt_offset + 20u,
                    "PE optional header is truncated");
    if (le16(p + nt_offset + 24u) != PE_IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        return fail(error, DAK_IMAGE_UNSUPPORTED_FORMAT, nt_offset + 24u,
                    "only PE32+ optional headers are supported");
    entry_rva = le32(p + nt_offset + 24u + 16u);
    image_base = le64(p + nt_offset + 24u + 24u);
    section_alignment = le32(p + nt_offset + 24u + 32u);
    file_alignment = le32(p + nt_offset + 24u + 36u);
    size_image = le32(p + nt_offset + 24u + 56u);
    size_headers = le32(p + nt_offset + 24u + 60u);
    if (!power_of_two_u32(section_alignment) || !power_of_two_u32(file_alignment) ||
        file_alignment < 512u || file_alignment > 65536u ||
        section_alignment < file_alignment || size_image == 0u ||
        size_headers == 0u || size_headers > size_image || size_headers > n ||
        entry_rva >= size_image || (size_image % section_alignment) != 0u)
        return fail(error, DAK_IMAGE_INVALID_LAYOUT, nt_offset + 24u + 32u,
                    "PE image alignment, headers or image size is invalid");
    section_table = (uint64_t)nt_offset + 24u + optional_bytes;
    if (!range_ok(n, section_table, (uint64_t)section_count * 40u))
        return fail(error, DAK_IMAGE_OUT_OF_BOUNDS, (size_t)section_table,
                    "PE section table is truncated");

    for (i = 0u; i < section_count; ++i) {
        const size_t at = (size_t)(section_table + (uint64_t)i * 40u);
        const uint32_t virtual_size = le32(p + at + 8u);
        const uint32_t virtual_address = le32(p + at + 12u);
        const uint32_t raw_size = le32(p + at + 16u);
        const uint32_t raw_offset = le32(p + at + 20u);
        const uint32_t characteristics = le32(p + at + 36u);
        const uint64_t mapped_size = virtual_size > raw_size ? virtual_size : raw_size;
        uint64_t virtual_end;
        uint32_t j;
        if (raw_size != 0u) {
            if (raw_offset < size_headers || (raw_offset % file_alignment) != 0u ||
                (raw_size % file_alignment) != 0u ||
                !range_ok(n, raw_offset, raw_size))
                return fail(error, DAK_IMAGE_INVALID_LAYOUT, at + 16u,
                            "PE section raw data is misaligned or out of bounds");
            for (j = 0u; j < raw_count; ++j) {
                uint64_t end;
                if (!add_u64(raw_ranges[j].start, raw_ranges[j].length, &end) ||
                    ((uint64_t)raw_offset < end &&
                     raw_ranges[j].start < (uint64_t)raw_offset + raw_size))
                    return fail(error, DAK_IMAGE_INVALID_LAYOUT, at + 20u,
                                "PE raw sections overlap");
            }
            raw_ranges[raw_count++] = (image_range){raw_offset, raw_size};
        }
        if (mapped_size == 0u ||
            (virtual_address % section_alignment) != 0u ||
            !add_u64(virtual_address, mapped_size, &virtual_end) ||
            virtual_end > size_image)
            return fail(error, DAK_IMAGE_INVALID_LAYOUT, at + 8u,
                        "PE section virtual range is invalid");
        for (j = 0u; j < virtual_count; ++j) {
            uint64_t end;
            if (!add_u64(virtual_ranges[j].start, virtual_ranges[j].length, &end) ||
                ((uint64_t)virtual_address < end &&
                 virtual_ranges[j].start < virtual_end))
                return fail(error, DAK_IMAGE_INVALID_LAYOUT, at + 12u,
                            "PE virtual sections overlap");
        }
        virtual_ranges[virtual_count++] = (image_range){virtual_address, mapped_size};
        if ((characteristics & (PE_SCN_MEM_EXECUTE | PE_SCN_MEM_WRITE)) ==
            (PE_SCN_MEM_EXECUTE | PE_SCN_MEM_WRITE))
            return fail(error, DAK_IMAGE_WX_SEGMENT, at + 36u,
                        "PE writable executable sections are rejected");
        if ((characteristics & PE_SCN_MEM_EXECUTE) != 0u &&
            entry_rva >= virtual_address &&
            (uint64_t)entry_rva - virtual_address < raw_size)
            entry_executable = 1;
    }
    if (!entry_executable)
        return fail(error, DAK_IMAGE_INVALID_LAYOUT, nt_offset + 24u + 16u,
                    "PE entry point is not in an executable section");
    info->format = DAK_IMAGE_FORMAT_PE32_PLUS;
    info->entry_point = image_base + (uint64_t)entry_rva;
    if (info->entry_point < image_base)
        return fail(error, DAK_IMAGE_INVALID_LAYOUT, nt_offset + 24u + 24u,
                    "PE entry point overflows the image address");
    info->image_base = image_base;
    info->image_size = size_image;
    info->segment_count = section_count;
    info->section_count = section_count;
    info->slice_count = 1u;
    info->flags = 0u;
    return DAK_IMAGE_OK;
}

static dak_image_status inspect_macho64(const uint8_t *p, size_t n,
                                        dak_image_info *info,
                                        dak_image_error *error) {
    uint32_t cpu, file_type, command_count, command_bytes;
    uint64_t entry_offset = UINT64_MAX;
    uint64_t entry_address = 0u;
    uint64_t segment_start[DAK_IMAGE_MAX_SEGMENTS];
    uint64_t segment_size[DAK_IMAGE_MAX_SEGMENTS];
    uint32_t segment_count = 0u;
    uint32_t index;
    int entry_found = 0;

    if (n < 32u) return fail(error, DAK_IMAGE_TOO_SMALL, n, "Mach-O 64 header is truncated");
    if (le32(p) != MACHO_MAGIC_64)
        return fail(error, DAK_IMAGE_BAD_MAGIC, 0u, "missing little-endian Mach-O 64 magic");
    cpu = le32(p + 4u);
    info->architecture = architecture_from_macho(cpu);
    if (info->architecture == DAK_IMAGE_ARCH_UNKNOWN)
        return fail(error, DAK_IMAGE_UNSUPPORTED_ARCH, 4u, "unsupported Mach-O CPU type");
    file_type = le32(p + 12u);
    if (file_type != 2u && file_type != 6u)
        return fail(error, DAK_IMAGE_UNSUPPORTED_FORMAT, 12u,
                    "only MH_EXECUTE and MH_DYLIB are accepted");
    command_count = le32(p + 16u);
    command_bytes = le32(p + 20u);
    if (command_count > DAK_IMAGE_MAX_SEGMENTS ||
        !range_ok(n, 32u, command_bytes))
        return fail(error, DAK_IMAGE_OUT_OF_BOUNDS, 16u,
                    "Mach-O load-command table is invalid");
    {
        uint64_t cursor = 32u;
        const uint64_t command_end = 32u + command_bytes;
        for (index = 0u; index < command_count; ++index) {
            const uint32_t command = le32(p + (size_t)cursor);
            const uint32_t command_size = le32(p + (size_t)cursor + 4u);
            if (command_size < 8u || (command_size & 7u) != 0u ||
                cursor + command_size > command_end)
                return fail(error, DAK_IMAGE_INVALID_LAYOUT, (size_t)cursor,
                            "Mach-O load command has an invalid size");
            if (command == MACHO_LC_SEGMENT_64) {
                const uint64_t vm_address = le64(p + (size_t)cursor + 24u);
                const uint64_t vm_size = le64(p + (size_t)cursor + 32u);
                const uint64_t file_offset = le64(p + (size_t)cursor + 40u);
                const uint64_t file_size = le64(p + (size_t)cursor + 48u);
                const uint32_t protections = le32(p + (size_t)cursor + 60u);
                const uint32_t section_count = le32(p + (size_t)cursor + 64u);
                uint64_t vm_end;
                uint32_t j;
                if (command_size < 72u || section_count > 256u ||
                    (uint64_t)72u + (uint64_t)section_count * 80u > command_size ||
                    file_size > vm_size || !range_ok(n, file_offset, file_size) ||
                    !add_u64(vm_address, vm_size, &vm_end))
                    return fail(error, DAK_IMAGE_INVALID_LAYOUT, (size_t)cursor,
                                "Mach-O segment has invalid bounds");
                if ((protections & (MACHO_VM_PROT_WRITE | MACHO_VM_PROT_EXECUTE)) ==
                    (MACHO_VM_PROT_WRITE | MACHO_VM_PROT_EXECUTE))
                    return fail(error, DAK_IMAGE_WX_SEGMENT, (size_t)cursor + 60u,
                                "Mach-O writable executable segment is rejected");
                for (j = 0u; j < segment_count; ++j) {
                    uint64_t old_end;
                    if (!add_u64(segment_start[j], segment_size[j], &old_end) ||
                        (vm_address < old_end && segment_start[j] < vm_end))
                        return fail(error, DAK_IMAGE_INVALID_LAYOUT, (size_t)cursor + 24u,
                                    "Mach-O virtual segments overlap");
                }
                if (segment_count >= DAK_IMAGE_MAX_SEGMENTS)
                    return fail(error, DAK_IMAGE_LIMIT_EXCEEDED, (size_t)cursor,
                                "too many Mach-O segments");
                segment_start[segment_count] = vm_address;
                segment_size[segment_count] = vm_size;
                ++segment_count;
                if (segment_count == 1u || vm_address < info->image_base)
                    info->image_base = vm_address;
                if (vm_end > info->image_size) info->image_size = vm_end;
                if (entry_offset != UINT64_MAX &&
                    (protections & MACHO_VM_PROT_EXECUTE) != 0u &&
                    entry_offset >= file_offset && entry_offset - file_offset < file_size) {
                    if (!add_u64(vm_address, entry_offset - file_offset,
                                 &entry_address))
                        return fail(error, DAK_IMAGE_INVALID_LAYOUT,
                                    (size_t)cursor + 24u,
                                    "Mach-O entry address overflows");
                    entry_found = 1;
                }
            } else if (command == MACHO_LC_MAIN) {
                if (command_size < 24u)
                    return fail(error, DAK_IMAGE_INVALID_LAYOUT, (size_t)cursor,
                                "Mach-O LC_MAIN command is truncated");
                entry_offset = le64(p + (size_t)cursor + 8u);
            }
            cursor += command_size;
        }
        if (cursor != command_end)
            return fail(error, DAK_IMAGE_INVALID_LAYOUT, (size_t)cursor,
                        "Mach-O load-command byte count does not match");
    }
    if (segment_count == 0u)
        return fail(error, DAK_IMAGE_INVALID_LAYOUT, 32u, "Mach-O contains no loadable segments");
    if (file_type == 2u && entry_offset != UINT64_MAX && !entry_found) {
        uint64_t file_cursor = 32u;
        uint32_t j;
        for (j = 0u; j < command_count; ++j) {
            const uint32_t command = le32(p + (size_t)file_cursor);
            const uint32_t command_size = le32(p + (size_t)file_cursor + 4u);
            if (command == MACHO_LC_SEGMENT_64) {
                const uint64_t vm_address = le64(p + (size_t)file_cursor + 24u);
                const uint64_t file_offset = le64(p + (size_t)file_cursor + 40u);
                const uint64_t file_size = le64(p + (size_t)file_cursor + 48u);
                const uint32_t protections = le32(p + (size_t)file_cursor + 60u);
                if ((protections & MACHO_VM_PROT_EXECUTE) != 0u &&
                    entry_offset >= file_offset && entry_offset - file_offset < file_size) {
                    if (!add_u64(vm_address, entry_offset - file_offset,
                                 &entry_address))
                        return fail(error, DAK_IMAGE_INVALID_LAYOUT,
                                    (size_t)file_cursor + 24u,
                                    "Mach-O entry address overflows");
                    entry_found = 1;
                    break;
                }
            }
            file_cursor += command_size;
        }
    }
    if (file_type == 2u && !entry_found)
        return fail(error, DAK_IMAGE_INVALID_LAYOUT, 32u,
                    "Mach-O entry point does not map into executable text");
    info->image_size -= info->image_base;
    info->format = DAK_IMAGE_FORMAT_MACHO64;
    info->entry_point = entry_address;
    info->segment_count = segment_count;
    info->section_count = 0u;
    info->slice_count = 1u;
    info->flags = file_type;
    return DAK_IMAGE_OK;
}

static dak_image_status inspect_fat_macho(const uint8_t *p, size_t n,
                                          dak_image_info *info,
                                          dak_image_error *error) {
    const uint32_t magic = be32(p);
    const uint32_t count = be32(p + 4u);
    const uint32_t entry_size = magic == MACHO_MAGIC_FAT64 ? 32u : 20u;
    image_range ranges[DAK_IMAGE_MAX_FAT_SLICES];
    uint32_t i;
    if (count == 0u || count > DAK_IMAGE_MAX_FAT_SLICES ||
        !range_ok(n, 8u, (uint64_t)count * entry_size))
        return fail(error, DAK_IMAGE_INVALID_HEADER, 4u,
                    "universal Mach-O architecture table is invalid");
    for (i = 0u; i < count; ++i) {
        const size_t at = 8u + (size_t)i * entry_size;
        const uint32_t cpu = be32(p + at);
        const uint64_t offset = magic == MACHO_MAGIC_FAT64 ? be64(p + at + 8u) : be32(p + at + 8u);
        const uint64_t slice_size = magic == MACHO_MAGIC_FAT64 ? be64(p + at + 16u) : be32(p + at + 12u);
        const uint32_t align = magic == MACHO_MAGIC_FAT64 ? be32(p + at + 24u) : be32(p + at + 16u);
        dak_image_info slice_info;
        dak_image_error slice_error;
        dak_image_status status;
        uint32_t j;
        if (align > 30u || offset < 8u + (uint64_t)count * entry_size ||
            !range_ok(n, offset, slice_size) || slice_size < 32u ||
            (offset & ((UINT64_C(1) << align) - 1u)) != 0u)
            return fail(error, DAK_IMAGE_INVALID_LAYOUT, at,
                        "universal Mach-O slice bounds or alignment are invalid");
        for (j = 0u; j < i; ++j) {
            uint64_t old_end;
            if (!add_u64(ranges[j].start, ranges[j].length, &old_end) ||
                (offset < old_end && ranges[j].start < offset + slice_size))
                return fail(error, DAK_IMAGE_INVALID_LAYOUT, at,
                            "universal Mach-O slices overlap");
        }
        ranges[i] = (image_range){offset, slice_size};
        memset(&slice_info, 0, sizeof slice_info);
        status = inspect_macho64(p + (size_t)offset, (size_t)slice_size,
                                 &slice_info, &slice_error);
        if (status != DAK_IMAGE_OK)
            return fail(error, status, (size_t)offset + slice_error.offset,
                        "universal Mach-O contains an invalid or unsupported slice");
        if ((cpu == MACHO_CPU_TYPE_X86_64 && slice_info.architecture != DAK_IMAGE_ARCH_X86_64) ||
            (cpu == MACHO_CPU_TYPE_ARM64 && slice_info.architecture != DAK_IMAGE_ARCH_AARCH64))
            return fail(error, DAK_IMAGE_INVALID_LAYOUT, at,
                        "universal Mach-O CPU table does not match its slice");
    }
    info->format = DAK_IMAGE_FORMAT_FAT_MACHO;
    info->architecture = DAK_IMAGE_ARCH_UNKNOWN;
    info->entry_point = 0u;
    info->image_base = 0u;
    info->image_size = n;
    info->segment_count = 0u;
    info->section_count = 0u;
    info->slice_count = count;
    info->flags = 0u;
    return DAK_IMAGE_OK;
}

dak_image_status dak_image_inspect(const void *image, size_t image_bytes,
                                   dak_image_info *info, dak_image_error *error) {
    const uint8_t *p = (const uint8_t *)image;
    dak_image_status status;
    if (error != NULL) memset(error, 0, sizeof(*error));
    if (info != NULL) memset(info, 0, sizeof(*info));
    if (image == NULL || info == NULL)
        return fail(error, DAK_IMAGE_INVALID_ARGUMENT, 0u,
                    "image and output structure are required");
    if (image_bytes < 4u)
        return fail(error, DAK_IMAGE_TOO_SMALL, image_bytes, "image is shorter than a magic value");
    if (le32(p) == 0x464c457fu) {
        if (image_bytes < 16u)
            return fail(error, DAK_IMAGE_TOO_SMALL, image_bytes, "ELF identification is truncated");
        status = inspect_elf64(p, image_bytes, info, error);
    } else if (le16(p) == 0x5a4du) {
        status = inspect_pe32_plus(p, image_bytes, info, error);
    } else if (le32(p) == MACHO_MAGIC_64) {
        status = inspect_macho64(p, image_bytes, info, error);
    } else if (be32(p) == MACHO_MAGIC_FAT || be32(p) == MACHO_MAGIC_FAT64) {
        status = inspect_fat_macho(p, image_bytes, info, error);
    } else {
        status = fail(error, DAK_IMAGE_BAD_MAGIC, 0u,
                      "unsupported executable image magic");
    }
    if (status != DAK_IMAGE_OK) memset(info, 0, sizeof(*info));
    return status;
}

const char *dak_image_format_name(dak_image_format format) {
    switch (format) {
        case DAK_IMAGE_FORMAT_ELF64: return "ELF64";
        case DAK_IMAGE_FORMAT_PE32_PLUS: return "PE32+";
        case DAK_IMAGE_FORMAT_MACHO64: return "Mach-O64";
        case DAK_IMAGE_FORMAT_FAT_MACHO: return "FAT Mach-O";
        default: return "unknown";
    }
}
const char *dak_image_status_name(dak_image_status status) {
    switch (status) {
        case DAK_IMAGE_OK: return "ok";
        case DAK_IMAGE_INVALID_ARGUMENT: return "invalid argument";
        case DAK_IMAGE_TOO_SMALL: return "too small";
        case DAK_IMAGE_BAD_MAGIC: return "bad magic";
        case DAK_IMAGE_UNSUPPORTED_FORMAT: return "unsupported format";
        case DAK_IMAGE_UNSUPPORTED_ARCH: return "unsupported architecture";
        case DAK_IMAGE_INVALID_HEADER: return "invalid header";
        case DAK_IMAGE_OUT_OF_BOUNDS: return "out of bounds";
        case DAK_IMAGE_INVALID_LAYOUT: return "invalid layout";
        case DAK_IMAGE_WX_SEGMENT: return "writable executable image segment";
        case DAK_IMAGE_LIMIT_EXCEEDED: return "limit exceeded";
        default: return "unknown image status";
    }
}
