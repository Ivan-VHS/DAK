#ifdef NDEBUG
#undef NDEBUG
#endif

#include "x86_64_mmu_contract.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static pl_x86_64_mmu_target target4(void)
{
    const pl_x86_64_mmu_target target = {
        PL_X86_64_MMU_ABI_VERSION,
        (uint32_t)sizeof(pl_x86_64_mmu_target),
        4u,
        52u,
        1u,
        {0u, 0u, 0u, 0u, 0u}
    };
    return target;
}

static pl_x86_64_mmu_target target5(void)
{
    pl_x86_64_mmu_target target = target4();
    target.paging_levels = 5u;
    return target;
}

static void test_target_and_canonical_addresses(void)
{
    pl_x86_64_mmu_target target = target4();
    pl_x86_64_mmu_target invalid = target;

    assert(pl_x86_64_mmu_target_validate(&target) == PL_X86_64_OK);
    assert(pl_x86_64_address_is_canonical(UINT64_C(0x00007fffffffffff), 4u));
    assert(pl_x86_64_address_is_canonical(UINT64_C(0xffff800000000000), 4u));
    assert(!pl_x86_64_address_is_canonical(UINT64_C(0x0000800000000000), 4u));
    assert(!pl_x86_64_address_is_canonical(UINT64_C(0x0001000000000000), 3u));

    invalid.abi_version++;
    assert(pl_x86_64_mmu_target_validate(&invalid) == PL_X86_64_INVALID_ARGUMENT);
    invalid = target;
    invalid.paging_levels = 3u;
    assert(pl_x86_64_mmu_target_validate(&invalid) == PL_X86_64_INVALID_ARGUMENT);
    invalid = target;
    invalid.physical_address_bits = 53u;
    assert(pl_x86_64_mmu_target_validate(&invalid) == PL_X86_64_INVALID_ARGUMENT);
    invalid = target;
    invalid.reserved[2] = 1u;
    assert(pl_x86_64_mmu_target_validate(&invalid) == PL_X86_64_INVALID_ARGUMENT);

    target = target5();
    assert(pl_x86_64_address_is_canonical(UINT64_C(0x00ffffffffffffff), 5u));
    assert(pl_x86_64_address_is_canonical(UINT64_C(0xff00000000000000), 5u));
    assert(!pl_x86_64_address_is_canonical(UINT64_C(0x0100000000000000), 5u));
}

static void test_virtual_and_physical_ranges(void)
{
    pl_x86_64_mmu_target target = target4();

    assert(pl_x86_64_virtual_range_validate(
        &target, UINT64_C(0x00007ffffffff000), 4096u, 1
    ) == PL_X86_64_OK);
    assert(pl_x86_64_virtual_range_validate(
        &target, UINT64_C(0x00007ffffffff000), 8192u, 1
    ) == PL_X86_64_NONCANONICAL_ADDRESS);
    assert(pl_x86_64_virtual_range_validate(
        &target, UINT64_C(0x00007ffffffff000), 8192u, 0
    ) == PL_X86_64_NONCANONICAL_ADDRESS);
    assert(pl_x86_64_virtual_range_validate(
        &target, UINT64_C(0x0000800000000000), 4096u, 0
    ) == PL_X86_64_NONCANONICAL_ADDRESS);
    assert(pl_x86_64_virtual_range_validate(
        &target, UINT64_MAX - 3u, 8u, 0
    ) == PL_X86_64_OUT_OF_RANGE);
    assert(pl_x86_64_virtual_range_validate(
        &target, 0u, 0u, 1
    ) == PL_X86_64_OUT_OF_RANGE);

    assert(pl_x86_64_physical_range_validate(
        &target, UINT64_C(0x000fffffffffe000), 8192u
    ) == PL_X86_64_OK);
    assert(pl_x86_64_physical_range_validate(
        &target, UINT64_C(0x000fffffffffe000), 12288u
    ) == PL_X86_64_OUT_OF_RANGE);
    assert(pl_x86_64_physical_range_validate(
        &target, UINT64_MAX - 15u, 32u
    ) == PL_X86_64_OUT_OF_RANGE);
}

static void test_address_splitting(void)
{
    const pl_x86_64_mmu_target four = target4();
    const pl_x86_64_mmu_target five = target5();
    pl_x86_64_address_parts parts;
    const uint64_t address4 =
        (UINT64_C(1) << 39u) |
        (UINT64_C(2) << 30u) |
        (UINT64_C(3) << 21u) |
        (UINT64_C(4) << 12u) |
        UINT64_C(0xabc);
    const uint64_t address5 =
        (UINT64_C(5) << 48u) |
        (UINT64_C(1) << 39u) |
        (UINT64_C(2) << 30u) |
        (UINT64_C(3) << 21u) |
        (UINT64_C(4) << 12u) |
        UINT64_C(0x123);

    memset(&parts, 0, sizeof(parts));
    assert(pl_x86_64_split_address(&four, address4, &parts) == PL_X86_64_OK);
    assert(parts.level_count == 4u);
    assert(parts.index[0] == 1u && parts.index[1] == 2u);
    assert(parts.index[2] == 3u && parts.index[3] == 4u);
    assert(parts.page_offset == UINT16_C(0xabc));
    assert(parts.index[4] == 0u);

    assert(pl_x86_64_split_address(&five, address5, &parts) == PL_X86_64_OK);
    assert(parts.level_count == 5u);
    assert(parts.index[0] == 5u && parts.index[1] == 1u);
    assert(parts.index[2] == 2u && parts.index[3] == 3u);
    assert(parts.index[4] == 4u);
    assert(parts.page_offset == UINT16_C(0x123));
    assert(pl_x86_64_split_address(
        &five, UINT64_C(0x0100000000000000), &parts
    ) == PL_X86_64_NONCANONICAL_ADDRESS);
}

static void test_mapping_admission(void)
{
    pl_x86_64_mmu_target target = target4();
    const uint64_t base = UINT64_C(0x0000400000000000);
    const uint64_t physical = UINT64_C(0x00200000);
    const uint64_t user_rw = PL_X86_64_MAP_READ |
        PL_X86_64_MAP_WRITE | PL_X86_64_MAP_USER;

    assert(pl_x86_64_mapping_validate(
        &target, base, physical, 4096u, user_rw
    ) == PL_X86_64_OK);
    assert(pl_x86_64_mapping_validate(
        &target, base, physical, 8192u, user_rw
    ) == PL_X86_64_OK);
    assert(pl_x86_64_mapping_validate(
        &target, base, physical, 4096u,
        user_rw | PL_X86_64_MAP_EXECUTE
    ) == PL_X86_64_PERMISSION_DENIED);
    assert(pl_x86_64_mapping_validate(
        &target, base, physical + 1u, 4096u, user_rw
    ) == PL_X86_64_MISALIGNED);
    assert(pl_x86_64_mapping_validate(
        &target, UINT64_C(0x0000800000000000), physical,
        4096u, user_rw
    ) == PL_X86_64_NONCANONICAL_ADDRESS);
    assert(pl_x86_64_mapping_validate(
        &target, base, physical, 4096u,
        PL_X86_64_MAP_READ | PL_X86_64_MAP_USER |
        PL_X86_64_MAP_GLOBAL
    ) == PL_X86_64_INVALID_ARGUMENT);
    assert(pl_x86_64_mapping_validate(
        &target, base, physical, 4096u,
        user_rw | (UINT64_C(1) << 20u)
    ) == PL_X86_64_INVALID_ARGUMENT);

    target.nx_enabled = 0u;
    assert(pl_x86_64_mapping_validate(
        &target, base, physical, 4096u, user_rw
    ) == PL_X86_64_UNSUPPORTED);
    assert(pl_x86_64_mapping_validate(
        &target, base, physical, 4096u,
        PL_X86_64_MAP_READ | PL_X86_64_MAP_USER |
        PL_X86_64_MAP_EXECUTE
    ) == PL_X86_64_OK);
}

static void test_page_table_entry_decoding(void)
{
    const pl_x86_64_mmu_target target = target4();
    pl_x86_64_leaf_mapping mapping;

    assert(pl_x86_64_pte_decode(
        &target,
        UINT64_C(0x00200000) | PL_X86_64_PTE_PRESENT |
            PL_X86_64_PTE_WRITABLE | PL_X86_64_PTE_USER |
            PL_X86_64_PTE_ACCESSED | PL_X86_64_PTE_DIRTY |
            PL_X86_64_PTE_NX,
        1u, &mapping
    ) == PL_X86_64_OK);
    assert(mapping.physical_base == UINT64_C(0x00200000));
    assert(mapping.page_size == 4096u);
    assert((mapping.flags & (PL_X86_64_MAP_READ | PL_X86_64_MAP_WRITE |
        PL_X86_64_MAP_USER)) ==
        (PL_X86_64_MAP_READ | PL_X86_64_MAP_WRITE | PL_X86_64_MAP_USER));
    assert((mapping.flags & PL_X86_64_MAP_EXECUTE) == 0u);

    assert(pl_x86_64_pte_decode(
        &target, 0u, 1u, &mapping
    ) == PL_X86_64_NOT_PRESENT);
    assert(pl_x86_64_pte_decode(
        &target,
        UINT64_C(0x00200000) | PL_X86_64_PTE_PRESENT |
            PL_X86_64_PTE_NX | (UINT64_C(1) << 52u),
        1u, &mapping
    ) == PL_X86_64_RESERVED_BITS);
    assert(pl_x86_64_pte_decode(
        &target,
        UINT64_C(0x00200000) | PL_X86_64_PTE_PRESENT |
            PL_X86_64_PTE_NX | (UINT64_C(1) << 9u),
        1u, &mapping
    ) == PL_X86_64_RESERVED_BITS);
    assert(pl_x86_64_pte_decode(
        &target,
        UINT64_C(0x00200000) | PL_X86_64_PTE_PRESENT |
            PL_X86_64_PTE_LARGE | PL_X86_64_PTE_NX,
        2u, &mapping
    ) == PL_X86_64_OK);
    assert(mapping.physical_base == UINT64_C(0x00200000));
    assert(mapping.page_size == UINT64_C(0x200000));
    assert(pl_x86_64_pte_decode(
        &target,
        UINT64_C(0x00210000) | PL_X86_64_PTE_PRESENT |
            PL_X86_64_PTE_LARGE | PL_X86_64_PTE_NX,
        2u, &mapping
    ) == PL_X86_64_MISALIGNED);
    assert(pl_x86_64_pte_decode(
        &target,
        UINT64_C(0x00200000) | PL_X86_64_PTE_PRESENT |
            PL_X86_64_PTE_USER | PL_X86_64_PTE_GLOBAL |
            PL_X86_64_PTE_NX,
        1u, &mapping
    ) == PL_X86_64_PERMISSION_DENIED);
}

int main(void)
{
    test_target_and_canonical_addresses();
    test_virtual_and_physical_ranges();
    test_address_splitting();
    test_mapping_admission();
    test_page_table_entry_decoding();
    puts("Pytyliki x86-64 MMU contract tests passed");
    return 0;
}
