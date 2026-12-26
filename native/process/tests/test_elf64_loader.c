#include "dak/process/elf64_loader.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

typedef struct fake_loader {
    uint32_t begins;
    uint32_t maps;
    uint32_t copies;
    uint32_t zeros;
    uint32_t commits;
    uint32_t rollbacks;
    int32_t fail_map_at;
} fake_loader;

static void write_le16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
}

static void write_le32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u);
    p[3] = (uint8_t)(value >> 24u);
}

static void write_le64(uint8_t *p, uint64_t value)
{
    write_le32(p, (uint32_t)value);
    write_le32(p + 4u, (uint32_t)(value >> 32u));
}

static void write_program_header(uint8_t *p,
                                 uint32_t type,
                                 uint32_t flags,
                                 uint64_t offset,
                                 uint64_t vaddr,
                                 uint64_t file_size,
                                 uint64_t memory_size,
                                 uint64_t alignment)
{
    memset(p, 0, 56u);
    write_le32(p, type);
    write_le32(p + 4u, flags);
    write_le64(p + 8u, offset);
    write_le64(p + 16u, vaddr);
    write_le64(p + 24u, vaddr);
    write_le64(p + 32u, file_size);
    write_le64(p + 40u, memory_size);
    write_le64(p + 48u, alignment);
}

static void make_valid_image(uint8_t image[0x400])
{
    memset(image, 0, 0x400u);
    image[0] = 0x7fu;
    image[1] = 'E';
    image[2] = 'L';
    image[3] = 'F';
    image[4] = 2u;
    image[5] = 1u;
    image[6] = 1u;
    image[7] = 0u;
    write_le16(image + 16u, 2u);       /* ET_EXEC */
    write_le16(image + 18u, 62u);      /* EM_X86_64 */
    write_le32(image + 20u, 1u);
    write_le64(image + 24u, UINT64_C(0x400080));
    write_le64(image + 32u, 64u);
    write_le64(image + 40u, 0u);
    write_le32(image + 48u, 0u);
    write_le16(image + 52u, 64u);
    write_le16(image + 54u, 56u);
    write_le16(image + 56u, 2u);
    write_le16(image + 58u, 0u);
    write_le16(image + 60u, 0u);
    write_le16(image + 62u, 0u);

    write_program_header(image + 64u, 1u, 5u, 0x200u,
                         UINT64_C(0x400000), 0x100u, 0x200u, 0x100u);
    write_program_header(image + 120u, 1u, 6u, 0x300u,
                         UINT64_C(0x401000), 0x040u, 0x100u, 0x100u);
    memset(image + 0x200u, 0x90, 0x100u);
    memset(image + 0x300u, 0x41, 0x040u);
}

static dak_elf64_status fake_begin(void *context,
                                   uint64_t entry_point,
                                   uint64_t total_memory_bytes)
{
    fake_loader *loader = (fake_loader *)context;
    if (loader == NULL || entry_point != UINT64_C(0x400080) ||
        total_memory_bytes != 0x300u) return DAK_ELF64_INVALID_ARGUMENT;
    ++loader->begins;
    return DAK_ELF64_OK;
}

static dak_elf64_status fake_map(void *context,
                                 uint64_t virtual_address,
                                 uint64_t memory_size,
                                 uint32_t permissions)
{
    fake_loader *loader = (fake_loader *)context;
    if (loader == NULL || virtual_address < DAK_ELF64_USER_MIN ||
        memory_size == 0u || (permissions & DAK_ELF64_SEGMENT_READ) == 0u) {
        return DAK_ELF64_INVALID_ARGUMENT;
    }
    ++loader->maps;
    if (loader->fail_map_at > 0 && loader->maps == (uint32_t)loader->fail_map_at) {
        return DAK_ELF64_INVALID_ARGUMENT;
    }
    return DAK_ELF64_OK;
}

static dak_elf64_status fake_copy(void *context,
                                  uint64_t virtual_address,
                                  const uint8_t *source,
                                  size_t bytes)
{
    fake_loader *loader = (fake_loader *)context;
    if (loader == NULL || virtual_address == 0u || source == NULL || bytes == 0u) {
        return DAK_ELF64_INVALID_ARGUMENT;
    }
    ++loader->copies;
    return DAK_ELF64_OK;
}

static dak_elf64_status fake_zero(void *context,
                                  uint64_t virtual_address,
                                  uint64_t bytes)
{
    fake_loader *loader = (fake_loader *)context;
    if (loader == NULL || virtual_address == 0u || bytes == 0u) {
        return DAK_ELF64_INVALID_ARGUMENT;
    }
    ++loader->zeros;
    return DAK_ELF64_OK;
}

static dak_elf64_status fake_commit(void *context, uint64_t entry_point)
{
    fake_loader *loader = (fake_loader *)context;
    if (loader == NULL || entry_point != UINT64_C(0x400080)) {
        return DAK_ELF64_INVALID_ARGUMENT;
    }
    ++loader->commits;
    return DAK_ELF64_OK;
}

static void fake_rollback(void *context)
{
    fake_loader *loader = (fake_loader *)context;
    if (loader != NULL) ++loader->rollbacks;
}

static dak_elf64_loader_ops_v1 make_ops(void)
{
    dak_elf64_loader_ops_v1 ops;
    memset(&ops, 0, sizeof(ops));
    ops.struct_size = (uint32_t)sizeof(ops);
    ops.version = DAK_ELF64_LOADER_ABI;
    ops.begin = fake_begin;
    ops.map_segment = fake_map;
    ops.copy_segment = fake_copy;
    ops.zero_segment = fake_zero;
    ops.commit = fake_commit;
    ops.rollback = fake_rollback;
    return ops;
}

static int test_valid_static_image_and_load_order(void)
{
    uint8_t image[0x400];
    dak_elf64_load_plan_v1 plan;
    dak_elf64_loader_ops_v1 ops = make_ops();
    fake_loader fake = {0};
    make_valid_image(image);

    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_OK);
    CHECK(plan.segment_count == 2u);
    CHECK(plan.entry_point == UINT64_C(0x400080));
    CHECK(plan.total_memory_bytes == 0x300u);
    CHECK(plan.segments[0].flags == 5u);
    CHECK(plan.segments[1].flags == 6u);

    CHECK(dak_elf64_load_static_x86_64(image, sizeof(image), &ops, &fake, &plan) ==
          DAK_ELF64_OK);
    CHECK(fake.begins == 1u);
    CHECK(fake.maps == 2u);
    CHECK(fake.copies == 2u);
    CHECK(fake.zeros == 2u);
    CHECK(fake.commits == 1u);
    CHECK(fake.rollbacks == 0u);
    return 1;
}

static int test_rejects_invalid_elf_headers_and_ranges(void)
{
    uint8_t image[0x400];
    dak_elf64_load_plan_v1 plan;

    make_valid_image(image);
    image[0] = 0u;
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_BAD_MAGIC);

    make_valid_image(image);
    image[4] = 1u;
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_UNSUPPORTED_CLASS);

    make_valid_image(image);
    image[5] = 2u;
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_UNSUPPORTED_ENDIAN);

    make_valid_image(image);
    write_le64(image + 64u + 8u, 0x100u);
    write_le64(image + 64u + 32u, 0x201u);
    write_le64(image + 64u + 40u, 0x200u);
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_BOUNDS);

    make_valid_image(image);
    write_le64(image + 64u + 8u, 0x3f0u);
    write_le64(image + 64u + 32u, 0x40u);
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_BOUNDS);

    make_valid_image(image);
    write_le32(image + 64u + 4u, 7u); /* PF_R | PF_W | PF_X */
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_WRITE_EXECUTE);

    make_valid_image(image);
    write_le64(image + 120u + 16u, UINT64_C(0x400100));
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_SEGMENT_OVERLAP);

    make_valid_image(image);
    write_le64(image + 24u, UINT64_C(0x401020));
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_ENTRY_NOT_EXECUTABLE);

    make_valid_image(image);
    write_le64(image + 120u + 16u, UINT64_C(0x400800));
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_SEGMENT_OVERLAP); /* distinct bytes, shared 4 KiB page */

    make_valid_image(image);
    write_le32(image + 64u, 2u); /* PT_DYNAMIC is not supported. */
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_UNSUPPORTED_SEGMENT);
    return 1;
}

static int test_rejects_alignment_and_capacity_exhaustion(void)
{
    uint8_t image[0x400];
    dak_elf64_load_plan_v1 plan;

    make_valid_image(image);
    write_le64(image + 64u + 48u, 3u);
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_BAD_HEADER);

    make_valid_image(image);
    write_le16(image + 56u, (uint16_t)(DAK_ELF64_MAX_SEGMENTS + 1u));
    CHECK(dak_elf64_validate_static_x86_64(image, sizeof(image), &plan) ==
          DAK_ELF64_BAD_HEADER);

    CHECK(dak_elf64_validate_static_x86_64(NULL, 0u, &plan) ==
          DAK_ELF64_INVALID_ARGUMENT);
    CHECK(dak_elf64_validate_static_x86_64(image, 8u, &plan) ==
          DAK_ELF64_BOUNDS);
    return 1;
}

static int test_load_failure_rolls_back_without_commit(void)
{
    uint8_t image[0x400];
    dak_elf64_load_plan_v1 plan;
    dak_elf64_loader_ops_v1 ops = make_ops();
    fake_loader fake = {0};
    fake.fail_map_at = 2;
    make_valid_image(image);

    CHECK(dak_elf64_load_static_x86_64(image, sizeof(image), &ops, &fake, &plan) ==
          DAK_ELF64_LOAD_CALLBACK_FAILED);
    CHECK(fake.begins == 1u);
    CHECK(fake.maps == 2u);
    CHECK(fake.copies == 0u);
    CHECK(fake.commits == 0u);
    CHECK(fake.rollbacks == 1u);
    return 1;
}

int main(void)
{
    if (!test_valid_static_image_and_load_order() ||
        !test_rejects_invalid_elf_headers_and_ranges() ||
        !test_rejects_alignment_and_capacity_exhaustion() ||
        !test_load_failure_rolls_back_without_commit()) {
        return 1;
    }
    (void)puts("Duck static ELF64 loader tests passed");
    return 0;
}
