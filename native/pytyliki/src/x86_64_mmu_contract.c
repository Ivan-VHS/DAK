#include "x86_64_mmu_contract.h"

#include <string.h>

static int is_zero_bytes(const uint8_t *bytes, size_t count)
{
    for (size_t index = 0u; index < count; ++index) {
        if (bytes[index] != 0u) return 0;
    }
    return 1;
}

static int valid_paging_levels(uint8_t paging_levels)
{
    return paging_levels == 4u || paging_levels == 5u;
}

static uint8_t virtual_address_bits(uint8_t paging_levels)
{
    return (uint8_t)(PL_X86_64_PAGE_SHIFT + 9u * paging_levels);
}

static uint64_t physical_address_limit(uint8_t address_bits)
{
    return UINT64_C(1) << address_bits;
}

static uint64_t physical_address_mask(uint8_t address_bits)
{
    return (physical_address_limit(address_bits) - UINT64_C(1)) &
        ~(PL_X86_64_PAGE_SIZE - UINT64_C(1));
}

static int checked_range_end(uint64_t address, uint64_t size, uint64_t *end)
{
    if (end == NULL || size == 0u || size > UINT64_MAX - address)
        return 0;
    *end = address + size;
    return 1;
}

static uint64_t page_size_for_level(uint8_t leaf_level)
{
    return PL_X86_64_PAGE_SIZE <<
        (9u * (uint32_t)(leaf_level - 1u));
}

pl_x86_64_status pl_x86_64_mmu_target_validate(
    const pl_x86_64_mmu_target *target
)
{
    if (target == NULL ||
        target->abi_version != PL_X86_64_MMU_ABI_VERSION ||
        target->struct_size != sizeof(*target) ||
        !valid_paging_levels(target->paging_levels) ||
        target->physical_address_bits < 32u ||
        target->physical_address_bits > 52u ||
        target->nx_enabled > 1u ||
        !is_zero_bytes(target->reserved, sizeof(target->reserved))) {
        return PL_X86_64_INVALID_ARGUMENT;
    }
    return PL_X86_64_OK;
}

int pl_x86_64_address_is_canonical(
    uint64_t address,
    uint8_t paging_levels
)
{
    uint8_t bits;
    uint64_t upper;
    uint64_t expected_upper;
    int sign;

    if (!valid_paging_levels(paging_levels)) return 0;
    bits = virtual_address_bits(paging_levels);
    sign = (int)((address >> (bits - 1u)) & UINT64_C(1));
    upper = address >> bits;
    expected_upper = sign != 0
        ? (UINT64_MAX >> bits)
        : UINT64_C(0);
    return upper == expected_upper;
}

pl_x86_64_status pl_x86_64_virtual_range_validate(
    const pl_x86_64_mmu_target *target,
    uint64_t address,
    uint64_t size,
    int require_user
)
{
    uint64_t end;
    uint64_t last;
    uint8_t bits;
    uint64_t user_limit;

    if (pl_x86_64_mmu_target_validate(target) != PL_X86_64_OK ||
        (require_user != 0 && require_user != 1)) {
        return PL_X86_64_INVALID_ARGUMENT;
    }
    if (!checked_range_end(address, size, &end))
        return PL_X86_64_OUT_OF_RANGE;

    last = end - UINT64_C(1);
    if (!pl_x86_64_address_is_canonical(address, target->paging_levels) ||
        !pl_x86_64_address_is_canonical(last, target->paging_levels)) {
        return PL_X86_64_NONCANONICAL_ADDRESS;
    }

    bits = virtual_address_bits(target->paging_levels);
    if (((address >> (bits - 1u)) & UINT64_C(1)) !=
        ((last >> (bits - 1u)) & UINT64_C(1))) {
        return PL_X86_64_NONCANONICAL_ADDRESS;
    }

    if (require_user != 0) {
        user_limit = UINT64_C(1) << (bits - 1u);
        if (address >= user_limit || end > user_limit)
            return PL_X86_64_PERMISSION_DENIED;
    }
    return PL_X86_64_OK;
}

pl_x86_64_status pl_x86_64_physical_range_validate(
    const pl_x86_64_mmu_target *target,
    uint64_t address,
    uint64_t size
)
{
    uint64_t limit;
    uint64_t end;
    if (pl_x86_64_mmu_target_validate(target) != PL_X86_64_OK)
        return PL_X86_64_INVALID_ARGUMENT;
    if (!checked_range_end(address, size, &end))
        return PL_X86_64_OUT_OF_RANGE;
    limit = physical_address_limit(target->physical_address_bits);
    if (end > limit) return PL_X86_64_OUT_OF_RANGE;
    return PL_X86_64_OK;
}

pl_x86_64_status pl_x86_64_split_address(
    const pl_x86_64_mmu_target *target,
    uint64_t address,
    pl_x86_64_address_parts *parts
)
{
    pl_x86_64_address_parts result = {{0u}, 0u, 0u, 0u};
    if (pl_x86_64_mmu_target_validate(target) != PL_X86_64_OK ||
        parts == NULL) {
        return PL_X86_64_INVALID_ARGUMENT;
    }
    if (!pl_x86_64_address_is_canonical(address, target->paging_levels))
        return PL_X86_64_NONCANONICAL_ADDRESS;

    result.level_count = target->paging_levels;
    result.page_offset = (uint16_t)(address &
        (PL_X86_64_PAGE_SIZE - UINT64_C(1)));
    for (uint8_t level = 0u; level < target->paging_levels; ++level) {
        const uint8_t shift = (uint8_t)(
            PL_X86_64_PAGE_SHIFT +
            9u * (uint32_t)(target->paging_levels - 1u - level)
        );
        result.index[level] = (uint16_t)(
            (address >> shift) & UINT64_C(0x1ff)
        );
    }
    *parts = result;
    return PL_X86_64_OK;
}

pl_x86_64_status pl_x86_64_mapping_validate(
    const pl_x86_64_mmu_target *target,
    uint64_t virtual_base,
    uint64_t physical_base,
    uint64_t size,
    uint64_t flags
)
{
    pl_x86_64_status status;
    if (pl_x86_64_mmu_target_validate(target) != PL_X86_64_OK)
        return PL_X86_64_INVALID_ARGUMENT;
    if (size == 0u ||
        (virtual_base & (PL_X86_64_PAGE_SIZE - UINT64_C(1))) != 0u ||
        (physical_base & (PL_X86_64_PAGE_SIZE - UINT64_C(1))) != 0u ||
        (size & (PL_X86_64_PAGE_SIZE - UINT64_C(1))) != 0u) {
        return PL_X86_64_MISALIGNED;
    }
    if ((flags & ~PL_X86_64_MAP_KNOWN_FLAGS) != 0u ||
        (flags & PL_X86_64_MAP_READ) == 0u ||
        ((flags & PL_X86_64_MAP_USER) != 0u &&
         (flags & PL_X86_64_MAP_GLOBAL) != 0u)) {
        return PL_X86_64_INVALID_ARGUMENT;
    }
    if ((flags & (PL_X86_64_MAP_WRITE | PL_X86_64_MAP_EXECUTE)) ==
        (PL_X86_64_MAP_WRITE | PL_X86_64_MAP_EXECUTE)) {
        return PL_X86_64_PERMISSION_DENIED;
    }
    if (target->nx_enabled == 0u &&
        (flags & PL_X86_64_MAP_EXECUTE) == 0u) {
        return PL_X86_64_UNSUPPORTED;
    }

    status = pl_x86_64_virtual_range_validate(
        target, virtual_base, size,
        (flags & PL_X86_64_MAP_USER) != 0u ? 1 : 0
    );
    if (status != PL_X86_64_OK) return status;
    return pl_x86_64_physical_range_validate(
        target, physical_base, size
    );
}

pl_x86_64_status pl_x86_64_pte_decode(
    const pl_x86_64_mmu_target *target,
    uint64_t entry,
    uint8_t leaf_level,
    pl_x86_64_leaf_mapping *mapping
)
{
    uint64_t page_size;
    uint64_t address_mask;
    uint64_t allowed_bits;
    uint64_t physical_base;
    uint64_t flags = PL_X86_64_MAP_READ;

    if (pl_x86_64_mmu_target_validate(target) != PL_X86_64_OK ||
        mapping == NULL || (leaf_level != 1u && leaf_level != 2u)) {
        return PL_X86_64_INVALID_ARGUMENT;
    }
    if ((entry & PL_X86_64_PTE_PRESENT) == 0u)
        return PL_X86_64_NOT_PRESENT;
    if ((entry & PL_X86_64_PTE_NX) != 0u && target->nx_enabled == 0u)
        return PL_X86_64_RESERVED_BITS;

    address_mask = physical_address_mask(target->physical_address_bits);
    allowed_bits = address_mask |
        PL_X86_64_PTE_PRESENT |
        PL_X86_64_PTE_WRITABLE |
        PL_X86_64_PTE_USER |
        PL_X86_64_PTE_WRITE_THROUGH |
        PL_X86_64_PTE_CACHE_DISABLE |
        PL_X86_64_PTE_ACCESSED |
        PL_X86_64_PTE_DIRTY |
        PL_X86_64_PTE_LARGE |
        PL_X86_64_PTE_GLOBAL;
    if (target->nx_enabled != 0u) allowed_bits |= PL_X86_64_PTE_NX;
    if ((entry & ~allowed_bits) != 0u)
        return PL_X86_64_RESERVED_BITS;

    if (leaf_level == 1u) {
        if ((entry & PL_X86_64_PTE_LARGE) != 0u)
            return PL_X86_64_INVALID_ARGUMENT;
    } else if ((entry & PL_X86_64_PTE_LARGE) == 0u) {
        return PL_X86_64_INVALID_ARGUMENT;
    }

    page_size = page_size_for_level(leaf_level);
    physical_base = entry & address_mask;
    if ((physical_base & (page_size - UINT64_C(1))) != 0u)
        return PL_X86_64_MISALIGNED;

    if ((entry & PL_X86_64_PTE_WRITABLE) != 0u)
        flags |= PL_X86_64_MAP_WRITE;
    if ((entry & PL_X86_64_PTE_USER) != 0u)
        flags |= PL_X86_64_MAP_USER;
    if ((entry & PL_X86_64_PTE_GLOBAL) != 0u)
        flags |= PL_X86_64_MAP_GLOBAL;
    if ((entry & PL_X86_64_PTE_WRITE_THROUGH) != 0u)
        flags |= PL_X86_64_MAP_WRITE_THROUGH;
    if ((entry & PL_X86_64_PTE_CACHE_DISABLE) != 0u)
        flags |= PL_X86_64_MAP_CACHE_DISABLE;
    if ((entry & PL_X86_64_PTE_NX) == 0u)
        flags |= PL_X86_64_MAP_EXECUTE;

    if ((flags & PL_X86_64_MAP_USER) != 0u &&
        (flags & PL_X86_64_MAP_GLOBAL) != 0u) {
        return PL_X86_64_PERMISSION_DENIED;
    }
    if ((flags & (PL_X86_64_MAP_WRITE | PL_X86_64_MAP_EXECUTE)) ==
        (PL_X86_64_MAP_WRITE | PL_X86_64_MAP_EXECUTE)) {
        return PL_X86_64_PERMISSION_DENIED;
    }

    mapping->physical_base = physical_base;
    mapping->page_size = page_size;
    mapping->flags = flags;
    return PL_X86_64_OK;
}

const char *pl_x86_64_status_string(pl_x86_64_status status)
{
    static const char *const names[] = {
        "ok",
        "invalid-argument",
        "unsupported",
        "noncanonical-address",
        "out-of-range",
        "misaligned",
        "permission-denied",
        "reserved-bits",
        "not-present"
    };
    const unsigned index = (unsigned)status;
    return index < (sizeof(names) / sizeof(names[0]))
        ? names[index] : "unknown";
}
