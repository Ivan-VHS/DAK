#include "dak_address_fabric.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define TEST_NODE_CAPACITY 300u

_Static_assert(DAK_ADDRESS_FABRIC_LEVELS == 128u, "address depth must be 128");
_Static_assert(DAK_ADDRESS_FABRIC_PATH_BITS == 1152u, "path width mismatch");
_Static_assert(DAK_ADDRESS_FABRIC_LOGICAL_ADDRESS_BITS == 1164u,
    "logical address width mismatch");

typedef union test_node_slot {
    max_align_t alignment;
    unsigned char storage[64];
} test_node_slot;

typedef struct test_node_pool {
    test_node_slot slots[TEST_NODE_CAPACITY];
    uint8_t used[TEST_NODE_CAPACITY];
    uint32_t allocation_limit;
    uint32_t allocations;
} test_node_pool;

static void *test_allocate_node(void *context, size_t size, size_t alignment)
{
    test_node_pool *pool = context;
    if (size > sizeof(pool->slots[0].storage) ||
        alignment > _Alignof(max_align_t)) return NULL;
    if (pool->allocations >= pool->allocation_limit) return NULL;
    for (uint32_t index = 0u; index < TEST_NODE_CAPACITY; ++index) {
        if (pool->used[index] == 0u) {
            pool->used[index] = 1u;
            ++pool->allocations;
            return pool->slots[index].storage;
        }
    }
    return NULL;
}

static void test_release_node(void *context, void *node)
{
    test_node_pool *pool = context;
    for (uint32_t index = 0u; index < TEST_NODE_CAPACITY; ++index) {
        if (pool->slots[index].storage == node) {
            assert(pool->used[index] != 0u);
            pool->used[index] = 0u;
            assert(pool->allocations != 0u);
            --pool->allocations;
            return;
        }
    }
    assert(!"release of foreign node");
}

static uint32_t count_used(const test_node_pool *pool)
{
    uint32_t count = 0u;
    for (uint32_t index = 0u; index < TEST_NODE_CAPACITY; ++index) {
        if (pool->used[index] != 0u) ++count;
    }
    return count;
}

static dak_address_fabric_ops test_ops(test_node_pool *pool)
{
    dak_address_fabric_ops ops = {
        .context = pool,
        .allocate_node = test_allocate_node,
        .release_node = test_release_node
    };
    return ops;
}

static dak_address_path make_path(uint16_t terminal, uint16_t offset)
{
    dak_address_path path = {{0u}, offset};
    for (uint32_t depth = 0u; depth < DAK_ADDRESS_FABRIC_LEVELS; ++depth) {
        path.index[depth] = (uint16_t)((depth * 13u) % DAK_ADDRESS_FABRIC_FANOUT);
    }
    path.index[DAK_ADDRESS_FABRIC_LEVELS - 1u] = terminal;
    return path;
}

static void test_full_depth_map_translate_protect_and_unmap(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = TEST_NODE_CAPACITY;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};
    const dak_address_path page = make_path(511u, 0u);
    const dak_address_path byte = make_path(511u, 0xabcU);
    uint64_t physical = 0u;
    uint64_t flags = 0u;

    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) == DAK_ADDRESS_FABRIC_OK);
    assert(dak_address_fabric_map(
        &fabric, &page, 0x12345000u, DAK_ADDRESS_READ | DAK_ADDRESS_USER
    ) == DAK_ADDRESS_FABRIC_OK);
    assert(fabric.mapping_count == 1u);
    assert(fabric.node_count == DAK_ADDRESS_FABRIC_LEVELS + 1u);
    assert(count_used(&pool) == DAK_ADDRESS_FABRIC_LEVELS + 1u);
    assert(dak_address_fabric_translate(
        &fabric, &byte, &physical, &flags
    ) == DAK_ADDRESS_FABRIC_OK);
    assert(physical == 0x12345abcu);
    assert(flags == (DAK_ADDRESS_READ | DAK_ADDRESS_USER));

    assert(dak_address_fabric_map(
        &fabric, &page, 0x22345000u, DAK_ADDRESS_READ
    ) == DAK_ADDRESS_FABRIC_ALREADY_MAPPED);
    assert(dak_address_fabric_protect(
        &fabric, &page, DAK_ADDRESS_READ | DAK_ADDRESS_WRITE
    ) == DAK_ADDRESS_FABRIC_OK);
    assert(dak_address_fabric_translate(
        &fabric, &byte, &physical, &flags
    ) == DAK_ADDRESS_FABRIC_OK);
    assert(flags == (DAK_ADDRESS_READ | DAK_ADDRESS_WRITE));

    assert(dak_address_fabric_unmap(&fabric, &page) == DAK_ADDRESS_FABRIC_OK);
    assert(fabric.mapping_count == 0u);
    assert(fabric.node_count == 1u);
    assert(dak_address_fabric_translate(
        &fabric, &byte, &physical, NULL
    ) == DAK_ADDRESS_FABRIC_NOT_MAPPED);
    assert(count_used(&pool) == 1u);
    dak_address_fabric_destroy(&fabric);
    assert(count_used(&pool) == 0u);
}

static void test_shared_prefix_and_pruning(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = TEST_NODE_CAPACITY;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};
    dak_address_path first = make_path(100u, 0u);
    dak_address_path second = make_path(101u, 0u);
    uint64_t physical = 0u;

    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) == DAK_ADDRESS_FABRIC_OK);
    assert(dak_address_fabric_map(
        &fabric, &first, 0x200000u, DAK_ADDRESS_READ
    ) == DAK_ADDRESS_FABRIC_OK);
    const uint32_t first_count = count_used(&pool);
    assert(dak_address_fabric_map(
        &fabric, &second, 0x201000u, DAK_ADDRESS_READ
    ) == DAK_ADDRESS_FABRIC_OK);
    assert(count_used(&pool) == first_count + 1u);
    assert(dak_address_fabric_translate(
        &fabric, &second, &physical, NULL
    ) == DAK_ADDRESS_FABRIC_OK);
    assert(physical == 0x201000u);
    assert(dak_address_fabric_unmap(&fabric, &second) == DAK_ADDRESS_FABRIC_OK);
    assert(count_used(&pool) == first_count);
    assert(dak_address_fabric_translate(
        &fabric, &first, &physical, NULL
    ) == DAK_ADDRESS_FABRIC_OK);
    assert(physical == 0x200000u);
    dak_address_fabric_destroy(&fabric);
    assert(count_used(&pool) == 0u);
}

static void test_rejects_bad_paths_addresses_and_permissions(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = TEST_NODE_CAPACITY;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};
    dak_address_path path = make_path(0u, 0u);

    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) == DAK_ADDRESS_FABRIC_OK);
    path.index[64] = 512u;
    assert(dak_address_fabric_map(
        &fabric, &path, 0x1000u, DAK_ADDRESS_READ
    ) == DAK_ADDRESS_FABRIC_INVALID_PATH);
    path = make_path(0u, 1u);
    assert(dak_address_fabric_map(
        &fabric, &path, 0x1000u, DAK_ADDRESS_READ
    ) == DAK_ADDRESS_FABRIC_INVALID_PATH);
    path = make_path(0u, 0u);
    assert(dak_address_fabric_map(
        &fabric, &path, 0x1001u, DAK_ADDRESS_READ
    ) == DAK_ADDRESS_FABRIC_INVALID_ADDRESS);
    assert(dak_address_fabric_map(
        &fabric, &path, UINT64_C(0x0010000000000000), DAK_ADDRESS_READ
    ) == DAK_ADDRESS_FABRIC_INVALID_ADDRESS);
    assert(dak_address_fabric_map(
        &fabric, &path, 0x1000u, DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC
    ) == DAK_ADDRESS_FABRIC_INVALID_FLAGS);
    assert(dak_address_fabric_map(
        &fabric, &path, 0x1000u, 0u
    ) == DAK_ADDRESS_FABRIC_INVALID_FLAGS);
    dak_address_fabric_destroy(&fabric);
    assert(count_used(&pool) == 0u);
}

static void test_out_of_memory_rolls_back_unpublished_path(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = 8u;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};
    const dak_address_path path = make_path(42u, 0u);

    assert(dak_address_fabric_init(&fabric, 52u, 8u, &ops) == DAK_ADDRESS_FABRIC_OK);
    assert(dak_address_fabric_map(
        &fabric, &path, 0x3000u, DAK_ADDRESS_READ
    ) == DAK_ADDRESS_FABRIC_OUT_OF_MEMORY);
    assert(fabric.mapping_count == 0u);
    assert(count_used(&pool) == 1u);
    dak_address_fabric_destroy(&fabric);
    assert(count_used(&pool) == 0u);
}

static void test_rejects_invalid_initialization(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = TEST_NODE_CAPACITY;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};

    assert(dak_address_fabric_init(&fabric, 31u, TEST_NODE_CAPACITY, &ops) ==
        DAK_ADDRESS_FABRIC_INVALID_ARGUMENT);
    assert(dak_address_fabric_init(&fabric, 64u, TEST_NODE_CAPACITY, &ops) ==
        DAK_ADDRESS_FABRIC_INVALID_ARGUMENT);
    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) == DAK_ADDRESS_FABRIC_OK);
    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) ==
        DAK_ADDRESS_FABRIC_INVALID_ARGUMENT);
    dak_address_fabric_destroy(&fabric);
    assert(count_used(&pool) == 0u);
}

int main(void)
{
    test_full_depth_map_translate_protect_and_unmap();
    test_shared_prefix_and_pruning();
    test_rejects_bad_paths_addresses_and_permissions();
    test_out_of_memory_rolls_back_unpublished_path();
    test_rejects_invalid_initialization();
    puts("DAK 128-level address fabric tests passed");
    return 0;
}
