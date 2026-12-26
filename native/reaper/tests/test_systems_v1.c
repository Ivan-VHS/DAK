#ifdef NDEBUG
#undef NDEBUG
#endif
#include "dak/reaper/systems_v1.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const DakReaperTypeV1 primitive_types[] = {
    {1u, DAK_REAPER_TYPE_U8, "u8", 1u, 1u, 0u, 0u, 0u, NULL, 0u, NULL, 0u},
    {2u, DAK_REAPER_TYPE_U32, "u32", 4u, 4u, 0u, 0u, 0u, NULL, 0u, NULL, 0u},
    {3u, DAK_REAPER_TYPE_POINTER, "ptr_u8", 8u, 8u, 0u, 1u, 0u, NULL, 0u, NULL, 0u},
    {4u, DAK_REAPER_TYPE_ARRAY, "u32x2", 8u, 4u, 0u, 2u, 2u, NULL, 0u, NULL, 0u}
};

static const DakReaperFieldV1 packet_fields[] = {
    {"tag", 1u, 0u, 0u, 1u, 1u, 0u},
    {"value", 2u, 0u, 4u, 4u, 4u, 0u},
    {"samples", 4u, 0u, 8u, 8u, 4u, 0u}
};

static void test_type_layouts(void) {
    DakReaperTypeV1 types[5];
    memcpy(types, primitive_types, sizeof primitive_types);
    types[4] = (DakReaperTypeV1){
        5u, DAK_REAPER_TYPE_STRUCT, "Packet", 16u, 4u, 0u,
        0u, 0u, packet_fields, 3u, NULL, 0u
    };
    assert(dak_reaper_types_validate_v1(types, 5u) == DAK_REAPER_SYSTEMS_OK);

    types[4].type_id = 4u;
    assert(dak_reaper_types_validate_v1(types, 5u) == DAK_REAPER_SYSTEMS_DUPLICATE_ID);
    types[4].type_id = 5u;

    DakReaperFieldV1 overlap[] = {
        {"first", 1u, 0u, 0u, 1u, 1u, 0u},
        {"second", 2u, 0u, 0u, 4u, 4u, 0u}
    };
    types[4].size = 4u;
    types[4].alignment = 4u;
    types[4].fields = overlap;
    types[4].field_count = 2u;
    assert(dak_reaper_types_validate_v1(types, 5u) == DAK_REAPER_SYSTEMS_INVALID_LAYOUT);

    DakReaperFieldV1 recursive_field = {"next", 5u, 0u, 0u, 16u, 4u, 0u};
    types[4].size = 16u;
    types[4].fields = &recursive_field;
    types[4].field_count = 1u;
    assert(dak_reaper_types_validate_v1(types, 5u) == DAK_REAPER_SYSTEMS_RECURSIVE_VALUE_TYPE);

    types[4].fields = packet_fields;
    types[4].field_count = 3u;
    types[4].size = 16u;
    types[4].alignment = 4u;
    types[3].size = 7u;
    assert(dak_reaper_types_validate_v1(types, 5u) == DAK_REAPER_SYSTEMS_INVALID_LAYOUT);

    types[3].size = 8u;
    types[4].fields = NULL;
    types[4].field_count = 0u;
    static const DakReaperFieldV1 pointer_cycle[] = {
        {"next", 3u, 0u, 0u, 8u, 8u, 0u}
    };
    types[4].size = 8u;
    types[4].alignment = 8u;
    types[4].fields = pointer_cycle;
    types[4].field_count = 1u;
    types[2].element_type_id = 5u;
    assert(dak_reaper_types_validate_v1(types, 5u) == DAK_REAPER_SYSTEMS_OK);
    types[2].element_type_id = 99u;
    assert(dak_reaper_types_validate_v1(types, 5u) == DAK_REAPER_SYSTEMS_UNKNOWN_TYPE);
}

static void test_enum_layout(void) {
    static const int64_t values[] = {0, 1, 7};
    DakReaperTypeV1 types[] = {
        {1u, DAK_REAPER_TYPE_ENUM, "State", 4u, 4u, 0u,
         0u, 0u, NULL, 0u, values, 3u}
    };
    assert(dak_reaper_types_validate_v1(types, 1u) == DAK_REAPER_SYSTEMS_OK);
    static const int64_t duplicate[] = {0, 1, 1};
    types[0].enum_values = duplicate;
    assert(dak_reaper_types_validate_v1(types, 1u) == DAK_REAPER_SYSTEMS_INVALID_LAYOUT);
}

static void test_memory_regions(void) {
    DakReaperMemoryRegionV1 region = {
        UINT64_C(0x1000), 4096u, 1u, 4096u,
        DAK_REAPER_MEMORY_READ | DAK_REAPER_MEMORY_WRITE,
        DAK_REAPER_ADDRESS_KERNEL, DAK_REAPER_MEMORY_HEAP,
        DAK_REAPER_OWNERSHIP_OWNED, 0u
    };
    assert(dak_reaper_memory_region_validate_v1(&region) == DAK_REAPER_SYSTEMS_OK);
    assert(dak_reaper_memory_access_validate_v1(
        &region, 64u, 128u,
        DAK_REAPER_MEMORY_READ | DAK_REAPER_MEMORY_WRITE) == DAK_REAPER_SYSTEMS_OK);
    assert(dak_reaper_memory_access_validate_v1(
        &region, 4090u, 16u, DAK_REAPER_MEMORY_READ) ==
        DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION);
    assert(dak_reaper_memory_access_validate_v1(
        &region, 0u, 1u, DAK_REAPER_MEMORY_EXEC) ==
        DAK_REAPER_SYSTEMS_MEMORY_ACCESS_DENIED);

    region.permissions |= DAK_REAPER_MEMORY_EXEC;
    assert(dak_reaper_memory_region_validate_v1(&region) ==
           DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION);
    region.permissions = DAK_REAPER_MEMORY_READ | DAK_REAPER_MEMORY_WRITE;
    region.memory_kind = DAK_REAPER_MEMORY_DMA;
    region.address_space = DAK_REAPER_ADDRESS_PHYSICAL;
    region.ownership = DAK_REAPER_OWNERSHIP_OWNED;
    assert(dak_reaper_memory_region_validate_v1(&region) ==
           DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION);
    region.ownership = DAK_REAPER_OWNERSHIP_PINNED;
    assert(dak_reaper_memory_region_validate_v1(&region) == DAK_REAPER_SYSTEMS_OK);
    region.alignment = 3u;
    assert(dak_reaper_memory_region_validate_v1(&region) ==
           DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION);
    region.alignment = 4096u;
    region.base = UINT64_MAX - 2047u;
    assert(dak_reaper_memory_region_validate_v1(&region) ==
           DAK_REAPER_SYSTEMS_INVALID_MEMORY_REGION);
}

static DakReaperSyscallRequestV1 make_request(uint32_t number, uint32_t count) {
    DakReaperSyscallRequestV1 request = {0};
    request.abi_version = DAK_REAPER_SYSTEMS_ABI_V1;
    request.syscall_number = number;
    request.argument_count = count;
    return request;
}

static void test_syscalls(void) {
    DakReaperSyscallRequestV1 request = make_request(DAK_REAPER_SYSCALL_WRITE, 3u);
    request.arguments[0] = 1u;
    request.arguments[1] = UINT64_C(0x2000);
    request.arguments[2] = 1024u;
    assert(dak_reaper_syscall_validate_v1(&request) == DAK_REAPER_SYSTEMS_OK);

    request.arguments[2] = DAK_REAPER_MAX_TRANSFER + 1u;
    assert(dak_reaper_syscall_validate_v1(&request) == DAK_REAPER_SYSTEMS_SYSCALL_LIMIT);
    request.arguments[2] = 16u;
    request.arguments[1] = DAK_REAPER_USER_LIMIT - 8u;
    assert(dak_reaper_syscall_validate_v1(&request) ==
           DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS);

    request = make_request(DAK_REAPER_SYSCALL_OPEN, 3u);
    request.arguments[0] = UINT64_C(0x3000);
    request.arguments[1] = 12u;
    request.arguments[2] = 1u;
    assert(dak_reaper_syscall_validate_v1(&request) == DAK_REAPER_SYSTEMS_OK);
    request.arguments[1] = DAK_REAPER_MAX_PATH + 1u;
    assert(dak_reaper_syscall_validate_v1(&request) == DAK_REAPER_SYSTEMS_SYSCALL_LIMIT);

    request = make_request(DAK_REAPER_SYSCALL_CLOSE, 1u);
    request.arguments[0] = 5u;
    assert(dak_reaper_syscall_validate_v1(&request) == DAK_REAPER_SYSTEMS_OK);
    request = make_request(DAK_REAPER_SYSCALL_YIELD, 0u);
    assert(dak_reaper_syscall_validate_v1(&request) == DAK_REAPER_SYSTEMS_OK);
    request.argument_count = 1u;
    assert(dak_reaper_syscall_validate_v1(&request) ==
           DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS);
    request = make_request(99u, 0u);
    assert(dak_reaper_syscall_validate_v1(&request) == DAK_REAPER_SYSTEMS_UNKNOWN_SYSCALL);
    request = make_request(DAK_REAPER_SYSCALL_YIELD, 0u);
    request.arguments[5] = 1u;
    assert(dak_reaper_syscall_validate_v1(&request) ==
           DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS);
    request = make_request(DAK_REAPER_SYSCALL_YIELD, 7u);
    assert(dak_reaper_syscall_validate_v1(&request) ==
           DAK_REAPER_SYSTEMS_INVALID_SYSCALL_ARGUMENTS);
    request = make_request(DAK_REAPER_SYSCALL_YIELD, 0u);
    request.abi_version = 2u;
    assert(dak_reaper_syscall_validate_v1(&request) == DAK_REAPER_SYSTEMS_UNSUPPORTED_ABI);
}

int main(void) {
    test_type_layouts();
    test_enum_layout();
    test_memory_regions();
    test_syscalls();
    assert(strcmp(dak_reaper_systems_status_name_v1(DAK_REAPER_SYSTEMS_OK), "ok") == 0);
    puts("DAK Reaper systems ABI v1 tests passed");
    return 0;
}
