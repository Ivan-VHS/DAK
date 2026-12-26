#include "dak/process/elf64_loader.h"

#include <stdbool.h>
#include <string.h>

#define ELF64_HEADER_BYTES 64u
#define ELF64_PROGRAM_HEADER_BYTES 56u
#define ELF64_ET_EXEC 2u
#define ELF64_EM_X86_64 62u
#define ELF64_PT_LOAD 1u
#define ELF64_PT_DYNAMIC 2u
#define ELF64_PT_INTERP 3u
#define ELF64_PT_TLS 7u
#define ELF64_PT_GNU_STACK UINT32_C(0x6474e551)
#define ELF64_PF_X UINT32_C(1)
#define ELF64_PF_W UINT32_C(2)
#define ELF64_PF_R UINT32_C(4)
#define ELF64_PF_MASK UINT32_C(7)
#define ELF64_PAGE_SIZE UINT64_C(4096)

static uint16_t read_le16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static uint32_t read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
        ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}

static uint64_t read_le64(const uint8_t *p)
{
    return (uint64_t)read_le32(p) | ((uint64_t)read_le32(p + 4u) << 32u);
}

static bool power_of_two(uint64_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static bool range_inside(uint64_t offset, uint64_t length, size_t available)
{
    return offset <= (uint64_t)available &&
        length <= (uint64_t)available - offset;
}

static bool segment_overlaps(const dak_elf64_segment_v1 *a,
                             const dak_elf64_segment_v1 *b)
{
    const uint64_t a_end = a->virtual_address + a->memory_size;
    const uint64_t b_end = b->virtual_address + b->memory_size;
    return a->virtual_address < b_end && b->virtual_address < a_end;
}

static bool segment_pages_overlap(const dak_elf64_segment_v1 *a,
                                   const dak_elf64_segment_v1 *b)
{
    const uint64_t a_start = a->virtual_address & ~(ELF64_PAGE_SIZE - 1u);
    const uint64_t b_start = b->virtual_address & ~(ELF64_PAGE_SIZE - 1u);
    const uint64_t a_end_raw = a->virtual_address + a->memory_size;
    const uint64_t b_end_raw = b->virtual_address + b->memory_size;
    const uint64_t a_end = (a_end_raw + ELF64_PAGE_SIZE - 1u) &
        ~(ELF64_PAGE_SIZE - 1u);
    const uint64_t b_end = (b_end_raw + ELF64_PAGE_SIZE - 1u) &
        ~(ELF64_PAGE_SIZE - 1u);
    return a_start < b_end && b_start < a_end;
}

static uint64_t page_start(uint64_t address)
{
    return address & ~(ELF64_PAGE_SIZE - 1u);
}

static uint64_t page_length(uint64_t address, uint64_t length)
{
    const uint64_t end = address + length;
    const uint64_t aligned_end = (end + ELF64_PAGE_SIZE - 1u) &
        ~(ELF64_PAGE_SIZE - 1u);
    return aligned_end - page_start(address);
}

dak_elf64_status dak_elf64_validate_static_x86_64(
    const uint8_t *image,
    size_t image_bytes,
    dak_elf64_load_plan_v1 *out_plan
)
{
    dak_elf64_load_plan_v1 plan;
    const uint16_t image_type = image != NULL && image_bytes >= 18u
        ? read_le16(image + 16u) : 0u;
    const uint16_t machine = image != NULL && image_bytes >= 20u
        ? read_le16(image + 18u) : 0u;
    uint16_t header_size;
    uint16_t ph_size;
    uint16_t ph_count;
    uint64_t ph_offset;
    uint64_t total_memory = 0u;
    bool entry_is_executable = false;

    if (image == NULL || out_plan == NULL) return DAK_ELF64_INVALID_ARGUMENT;
    if (image_bytes < ELF64_HEADER_BYTES) return DAK_ELF64_BOUNDS;
    if (image[0] != 0x7fu || image[1] != 'E' ||
        image[2] != 'L' || image[3] != 'F') return DAK_ELF64_BAD_MAGIC;
    if (image[4] != 2u) return DAK_ELF64_UNSUPPORTED_CLASS;
    if (image[5] != 1u) return DAK_ELF64_UNSUPPORTED_ENDIAN;
    if (image[6] != 1u) return DAK_ELF64_BAD_HEADER;
    if (image[7] != 0u && image[7] != 3u) return DAK_ELF64_UNSUPPORTED_IMAGE;
    if (image_type != ELF64_ET_EXEC || machine != ELF64_EM_X86_64 ||
        read_le32(image + 20u) != 1u || read_le32(image + 48u) != 0u) {
        return DAK_ELF64_UNSUPPORTED_IMAGE;
    }

    header_size = read_le16(image + 52u);
    ph_size = read_le16(image + 54u);
    ph_count = read_le16(image + 56u);
    ph_offset = read_le64(image + 32u);

    if (header_size != ELF64_HEADER_BYTES ||
        ph_size != ELF64_PROGRAM_HEADER_BYTES || ph_count == 0u ||
        ph_count > DAK_ELF64_MAX_SEGMENTS) return DAK_ELF64_BAD_HEADER;
    if (ph_offset < ELF64_HEADER_BYTES ||
        !range_inside(ph_offset,
            (uint64_t)ph_count * ELF64_PROGRAM_HEADER_BYTES, image_bytes)) {
        return DAK_ELF64_BOUNDS;
    }

    memset(&plan, 0, sizeof(plan));
    plan.struct_size = (uint32_t)sizeof(plan);
    plan.version = DAK_ELF64_LOADER_ABI;
    plan.entry_point = read_le64(image + 24u);
    if (plan.entry_point < DAK_ELF64_USER_MIN ||
        plan.entry_point >= DAK_ELF64_USER_MAX) return DAK_ELF64_BAD_HEADER;

    for (uint16_t i = 0u; i < ph_count; ++i) {
        const uint8_t *ph = image + (size_t)(ph_offset +
            (uint64_t)i * ELF64_PROGRAM_HEADER_BYTES);
        const uint32_t type = read_le32(ph);
        const uint32_t flags = read_le32(ph + 4u);
        const uint64_t file_offset = read_le64(ph + 8u);
        const uint64_t virtual_address = read_le64(ph + 16u);
        const uint64_t file_size = read_le64(ph + 32u);
        const uint64_t memory_size = read_le64(ph + 40u);
        const uint64_t alignment = read_le64(ph + 48u);
        dak_elf64_segment_v1 segment;

        if (type == ELF64_PT_DYNAMIC || type == ELF64_PT_INTERP ||
            type == ELF64_PT_TLS) return DAK_ELF64_UNSUPPORTED_SEGMENT;
        if (type == ELF64_PT_GNU_STACK) {
            if ((flags & ELF64_PF_X) != 0u) return DAK_ELF64_WRITE_EXECUTE;
            continue;
        }
        if (type != ELF64_PT_LOAD) continue;
        if (plan.segment_count >= DAK_ELF64_MAX_SEGMENTS) {
            return DAK_ELF64_TOO_MANY_SEGMENTS;
        }
        if (memory_size == 0u || file_size > memory_size ||
            !range_inside(file_offset, file_size, image_bytes)) {
            return DAK_ELF64_BOUNDS;
        }
        if ((flags & ~ELF64_PF_MASK) != 0u ||
            (flags & ELF64_PF_R) == 0u) return DAK_ELF64_UNSUPPORTED_SEGMENT;
        if ((flags & (ELF64_PF_W | ELF64_PF_X)) ==
            (ELF64_PF_W | ELF64_PF_X)) return DAK_ELF64_WRITE_EXECUTE;
        if (virtual_address < DAK_ELF64_USER_MIN ||
            virtual_address >= DAK_ELF64_USER_MAX ||
            memory_size > DAK_ELF64_USER_MAX - virtual_address) {
            return DAK_ELF64_BOUNDS;
        }
        if (alignment > 1u &&
            (!power_of_two(alignment) ||
             (virtual_address & (alignment - 1u)) !=
             (file_offset & (alignment - 1u)))) return DAK_ELF64_BAD_HEADER;
        if (memory_size > DAK_ELF64_MAX_IMAGE_MEMORY - total_memory) {
            return DAK_ELF64_OVERFLOW;
        }

        segment.file_offset = file_offset;
        segment.virtual_address = virtual_address;
        segment.file_size = file_size;
        segment.memory_size = memory_size;
        segment.alignment = alignment;
        segment.flags = flags;
        segment.reserved = 0u;

        for (uint32_t previous = 0u; previous < plan.segment_count; ++previous) {
            if (segment_overlaps(&segment, &plan.segments[previous]) ||
                segment_pages_overlap(&segment, &plan.segments[previous])) {
                return DAK_ELF64_SEGMENT_OVERLAP;
            }
        }
        if ((flags & ELF64_PF_X) != 0u &&
            plan.entry_point >= virtual_address &&
            plan.entry_point < virtual_address + memory_size) {
            entry_is_executable = true;
        }
        plan.segments[plan.segment_count++] = segment;
        total_memory += memory_size;
    }

    if (plan.segment_count == 0u) return DAK_ELF64_UNSUPPORTED_IMAGE;
    if (!entry_is_executable) return DAK_ELF64_ENTRY_NOT_EXECUTABLE;
    plan.total_memory_bytes = total_memory;
    *out_plan = plan;
    return DAK_ELF64_OK;
}

dak_elf64_status dak_elf64_load_static_x86_64(
    const uint8_t *image,
    size_t image_bytes,
    const dak_elf64_loader_ops_v1 *ops,
    void *context,
    dak_elf64_load_plan_v1 *out_plan
)
{
    dak_elf64_load_plan_v1 plan;
    dak_elf64_status status;

    if (ops == NULL || out_plan == NULL ||
        ops->struct_size != (uint32_t)sizeof(*ops) ||
        ops->version != DAK_ELF64_LOADER_ABI ||
        ops->begin == NULL || ops->map_segment == NULL ||
        ops->copy_segment == NULL || ops->zero_segment == NULL ||
        ops->commit == NULL || ops->rollback == NULL) {
        return DAK_ELF64_INVALID_ARGUMENT;
    }

    status = dak_elf64_validate_static_x86_64(image, image_bytes, &plan);
    if (status != DAK_ELF64_OK) return status;
    *out_plan = plan;

    status = ops->begin(context, plan.entry_point, plan.total_memory_bytes);
    if (status != DAK_ELF64_OK) {
        ops->rollback(context);
        return DAK_ELF64_LOAD_CALLBACK_FAILED;
    }

    for (uint32_t i = 0u; i < plan.segment_count; ++i) {
        const dak_elf64_segment_v1 *segment = &plan.segments[i];
        status = ops->map_segment(context,
            page_start(segment->virtual_address),
            page_length(segment->virtual_address, segment->memory_size),
            segment->flags);
        if (status != DAK_ELF64_OK) {
            ops->rollback(context);
            return DAK_ELF64_LOAD_CALLBACK_FAILED;
        }
    }

    for (uint32_t i = 0u; i < plan.segment_count; ++i) {
        const dak_elf64_segment_v1 *segment = &plan.segments[i];
        if (segment->file_size != 0u) {
            status = ops->copy_segment(context, segment->virtual_address,
                image + (size_t)segment->file_offset, (size_t)segment->file_size);
            if (status != DAK_ELF64_OK) {
                ops->rollback(context);
                return DAK_ELF64_LOAD_CALLBACK_FAILED;
            }
        }
        if (segment->memory_size > segment->file_size) {
            status = ops->zero_segment(context,
                segment->virtual_address + segment->file_size,
                segment->memory_size - segment->file_size);
            if (status != DAK_ELF64_OK) {
                ops->rollback(context);
                return DAK_ELF64_LOAD_CALLBACK_FAILED;
            }
        }
    }

    status = ops->commit(context, plan.entry_point);
    if (status != DAK_ELF64_OK) {
        ops->rollback(context);
        return DAK_ELF64_LOAD_CALLBACK_FAILED;
    }
    return DAK_ELF64_OK;
}

const char *dak_elf64_status_name(dak_elf64_status status)
{
    switch (status) {
        case DAK_ELF64_OK: return "ok";
        case DAK_ELF64_INVALID_ARGUMENT: return "invalid-argument";
        case DAK_ELF64_BAD_MAGIC: return "bad-magic";
        case DAK_ELF64_UNSUPPORTED_CLASS: return "unsupported-class";
        case DAK_ELF64_UNSUPPORTED_ENDIAN: return "unsupported-endian";
        case DAK_ELF64_BAD_HEADER: return "bad-header";
        case DAK_ELF64_BOUNDS: return "bounds";
        case DAK_ELF64_OVERFLOW: return "overflow";
        case DAK_ELF64_UNSUPPORTED_IMAGE: return "unsupported-image";
        case DAK_ELF64_UNSUPPORTED_SEGMENT: return "unsupported-segment";
        case DAK_ELF64_WRITE_EXECUTE: return "write-execute";
        case DAK_ELF64_SEGMENT_OVERLAP: return "segment-overlap";
        case DAK_ELF64_ENTRY_NOT_EXECUTABLE: return "entry-not-executable";
        case DAK_ELF64_TOO_MANY_SEGMENTS: return "too-many-segments";
        case DAK_ELF64_LOAD_CALLBACK_FAILED: return "load-callback-failed";
        default: return "unknown";
    }
}
