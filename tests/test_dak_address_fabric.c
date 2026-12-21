#include "dak_address_fabric.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define TEST_NODE_CAPACITY 64u

_Static_assert(DAK_ADDRESS_FABRIC_LEVELS == 128u, "address depth must be 128");
_Static_assert(DAK_ADDRESS_FABRIC_PATH_BITS == 1152u, "path width mismatch");
_Static_assert(DAK_ADDRESS_FABRIC_LOGICAL_ADDRESS_BITS == 1164u,
    "logical address width mismatch");

typedef union test_node_slot {
    max_align_t alignment;
    unsigned char storage[384];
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
    if (size > sizeof(pool->slots[0].storage) || alignment > _Alignof(max_align_t))
        return NULL;
    if (pool->allocations >= pool->allocation_limit) return NULL;
    for (uint32_t i = 0u; i < TEST_NODE_CAPACITY; ++i) {
        if (pool->used[i] == 0u) {
            pool->used[i] = 1u;
            ++pool->allocations;
            return pool->slots[i].storage;
        }
    }
    return NULL;
}

static void test_release_node(void *context, void *node)
{
    test_node_pool *pool = context;
    for (uint32_t i = 0u; i < TEST_NODE_CAPACITY; ++i) {
        if (pool->slots[i].storage == node) {
            assert(pool->used[i] != 0u);
            pool->used[i] = 0u;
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
    for (uint32_t i = 0u; i < TEST_NODE_CAPACITY; ++i)
        if (pool->used[i] != 0u) ++count;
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

static dak_address_path base_path(uint16_t offset)
{
    dak_address_path path = {{0u}, offset};
    for (uint32_t i = 0u; i < DAK_ADDRESS_FABRIC_LEVELS; ++i)
        path.index[i] = (uint16_t)((i * 17u + 3u) % DAK_ADDRESS_FABRIC_FANOUT);
    return path;
}

static uint16_t next_component(uint16_t value, uint16_t add)
{
    return (uint16_t)(((uint32_t)value + add) % DAK_ADDRESS_FABRIC_FANOUT);
}

static void assert_lookup(
    const dak_address_fabric *fabric,
    const dak_address_path *path,
    uint64_t expected_physical,
    uint64_t expected_flags,
    uint64_t expected_binding
)
{
    uint64_t physical = 0u;
    uint64_t flags = 0u;
    uint64_t binding = 0u;
    assert(dak_address_fabric_lookup(
        fabric, path, &physical, &flags, &binding
    ) == DAK_ADDRESS_FABRIC_OK);
    assert(physical == expected_physical + path->offset);
    assert(flags == expected_flags);
    assert(binding == expected_binding);
}

static void test_one_full_depth_mapping_is_path_compressed(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = TEST_NODE_CAPACITY;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};
    const dak_address_path page = base_path(0u);
    const dak_address_path byte = base_path(0xabcU);
    const uint64_t flags = DAK_ADDRESS_READ | DAK_ADDRESS_USER;

    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) ==
        DAK_ADDRESS_FABRIC_OK);
    assert(dak_address_fabric_map_bound(
        &fabric, &page, 0x12345000u, flags, 0xffff800012340000u
    ) == DAK_ADDRESS_FABRIC_OK);
    assert(fabric.mapping_count == 1u);
    assert(fabric.node_count == 1u);
    assert(count_used(&pool) == 1u);
    assert_lookup(&fabric, &byte, 0x12345000u, flags, 0xffff800012340000u);

    assert(dak_address_fabric_map(
        &fabric, &page, 0x22345000u, DAK_ADDRESS_READ
    ) == DAK_ADDRESS_FABRIC_ALREADY_MAPPED);
    assert(dak_address_fabric_protect(
        &fabric, &page, DAK_ADDRESS_READ | DAK_ADDRESS_WRITE
    ) == DAK_ADDRESS_FABRIC_OK);
    assert_lookup(&fabric, &byte, 0x12345000u,
        DAK_ADDRESS_READ | DAK_ADDRESS_WRITE, 0xffff800012340000u);

    assert(dak_address_fabric_unmap(&fabric, &page) == DAK_ADDRESS_FABRIC_OK);
    assert(fabric.mapping_count == 0u && fabric.node_count == 0u);
    assert(dak_address_fabric_lookup(
        &fabric, &byte, &(uint64_t){0}, NULL, NULL
    ) == DAK_ADDRESS_FABRIC_NOT_MAPPED);
    dak_address_fabric_destroy(&fabric);
    assert(count_used(&pool) == 0u);
}

static void test_nested_splits_preserve_all_128_components(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = TEST_NODE_CAPACITY;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};
    dak_address_path paths[6];
    const uint64_t frame[6] = {
        0x200000u, 0x201000u, 0x202000u, 0x203000u, 0x204000u, 0x205000u
    };
    const uint64_t bind[6] = {
        0x400000000000ULL, 0x400000001000ULL, 0x400000002000ULL,
        0x400000003000ULL, 0x400000004000ULL, 0x400000005000ULL
    };
    const uint64_t flags[6] = {
        DAK_ADDRESS_READ | DAK_ADDRESS_USER,
        DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_USER,
        DAK_ADDRESS_READ | DAK_ADDRESS_USER,
        DAK_ADDRESS_READ | DAK_ADDRESS_EXEC | DAK_ADDRESS_USER,
        DAK_ADDRESS_READ | DAK_ADDRESS_USER,
        DAK_ADDRESS_READ | DAK_ADDRESS_WRITE | DAK_ADDRESS_USER
    };

    paths[0] = base_path(0u);
    paths[1] = paths[0];
    paths[1].index[127] = next_component(paths[0].index[127], 1u);
    paths[2] = paths[0];
    paths[2].index[40] = next_component(paths[0].index[40], 1u);
    paths[3] = paths[0];
    paths[3].index[70] = next_component(paths[0].index[70], 1u);
    paths[4] = paths[0];
    paths[4].index[127] = next_component(paths[0].index[127], 2u);
    paths[5] = paths[0];
    paths[5].index[40] = paths[2].index[40];
    paths[5].index[70] = paths[3].index[70];
    paths[5].index[127] = next_component(paths[0].index[127], 3u);

    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) ==
        DAK_ADDRESS_FABRIC_OK);
    for (uint32_t i = 0u; i < 6u; ++i) {
        assert(dak_address_fabric_map_bound(
            &fabric, &paths[i], frame[i], flags[i], bind[i]
        ) == DAK_ADDRESS_FABRIC_OK);
    }
    assert(fabric.mapping_count == 6u);
    assert(fabric.node_count < 2u * 6u + 1u);
    for (uint32_t i = 0u; i < 6u; ++i) {
        paths[i].offset = (uint16_t)(0x100u + i * 0x11u);
        assert_lookup(&fabric, &paths[i], frame[i], flags[i], bind[i]);
    }

    /* Removing the leaves exercises branch collapse without touching peers. */
    for (uint32_t i = 0u; i < 6u; ++i) {
        paths[i].offset = 0u;
        dak_address_fabric_status unmap_status = dak_address_fabric_unmap(&fabric, &paths[i]);
        if (unmap_status != DAK_ADDRESS_FABRIC_OK) {
            fprintf(stderr, "unmap i=%u status=%d node_count=%llu maps=%llu\n",
                i, (int)unmap_status, (unsigned long long)fabric.node_count,
                (unsigned long long)fabric.mapping_count);
        }
        assert(unmap_status == DAK_ADDRESS_FABRIC_OK);
        assert(fabric.mapping_count == 5u - i);
    }
    assert(fabric.node_count == 0u);
    assert(count_used(&pool) == 0u);
    dak_address_fabric_destroy(&fabric);
}

static void test_fanout_insert_and_sorted_lookup(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = TEST_NODE_CAPACITY;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};
    dak_address_path paths[12];
    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) ==
        DAK_ADDRESS_FABRIC_OK);

    for (uint32_t i = 0u; i < 12u; ++i) {
        paths[i] = base_path(0u);
        paths[i].index[127] = (uint16_t)i;
        assert(dak_address_fabric_map_bound(
            &fabric, &paths[i], 0x300000u + (uint64_t)i * 0x1000u,
            DAK_ADDRESS_READ | DAK_ADDRESS_USER, 0x500000u + (uint64_t)i * 0x1000u
        ) == DAK_ADDRESS_FABRIC_OK);
    }
    assert(fabric.mapping_count == 12u);
    for (uint32_t i = 0u; i < 12u; ++i) {
        paths[i].offset = 0xfffu;
        assert_lookup(&fabric, &paths[i],
            0x300000u + (uint64_t)i * 0x1000u,
            DAK_ADDRESS_READ | DAK_ADDRESS_USER,
            0x500000u + (uint64_t)i * 0x1000u);
    }
    dak_address_fabric_destroy(&fabric);
    assert(count_used(&pool) == 0u);
}

static void test_rejects_bad_paths_addresses_and_permissions(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = TEST_NODE_CAPACITY;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};
    dak_address_path path = base_path(0u);

    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) ==
        DAK_ADDRESS_FABRIC_OK);
    path.index[64] = 512u;
    assert(dak_address_fabric_map(&fabric, &path, 0x1000u, DAK_ADDRESS_READ) ==
        DAK_ADDRESS_FABRIC_INVALID_PATH);
    path = base_path(1u);
    assert(dak_address_fabric_map(&fabric, &path, 0x1000u, DAK_ADDRESS_READ) ==
        DAK_ADDRESS_FABRIC_INVALID_PATH);
    path = base_path(0u);
    assert(dak_address_fabric_map(&fabric, &path, 0x1001u, DAK_ADDRESS_READ) ==
        DAK_ADDRESS_FABRIC_INVALID_ADDRESS);
    assert(dak_address_fabric_map(&fabric, &path, UINT64_C(0x0010000000000000),
        DAK_ADDRESS_READ) == DAK_ADDRESS_FABRIC_INVALID_ADDRESS);
    assert(dak_address_fabric_map(&fabric, &path, 0x1000u,
        DAK_ADDRESS_WRITE | DAK_ADDRESS_EXEC) == DAK_ADDRESS_FABRIC_INVALID_FLAGS);
    assert(dak_address_fabric_map(&fabric, &path, 0x1000u, 0u) ==
        DAK_ADDRESS_FABRIC_INVALID_FLAGS);
    dak_address_fabric_destroy(&fabric);
    assert(count_used(&pool) == 0u);
}

static void test_oom_split_is_transactional(void)
{
    test_node_pool pool = {0};
    pool.allocation_limit = 1u;
    const dak_address_fabric_ops ops = test_ops(&pool);
    dak_address_fabric fabric = {0};
    dak_address_path first = base_path(0u);
    dak_address_path second = first;
    uint64_t physical = 0u;

    second.index[127] = next_component(second.index[127], 1u);
    assert(dak_address_fabric_init(&fabric, 52u, 4u, &ops) ==
        DAK_ADDRESS_FABRIC_OK);
    assert(dak_address_fabric_map(&fabric, &first, 0x6000u, DAK_ADDRESS_READ) ==
        DAK_ADDRESS_FABRIC_OK);
    assert(dak_address_fabric_map(&fabric, &second, 0x7000u, DAK_ADDRESS_READ) ==
        DAK_ADDRESS_FABRIC_OUT_OF_MEMORY);
    assert(fabric.mapping_count == 1u && fabric.node_count == 1u);
    assert(count_used(&pool) == 1u);
    assert(dak_address_fabric_translate(&fabric, &first, &physical, NULL) ==
        DAK_ADDRESS_FABRIC_OK && physical == 0x6000u);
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
    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) ==
        DAK_ADDRESS_FABRIC_OK);
    assert(dak_address_fabric_init(&fabric, 52u, TEST_NODE_CAPACITY, &ops) ==
        DAK_ADDRESS_FABRIC_INVALID_ARGUMENT);
    dak_address_fabric_destroy(&fabric);
    assert(count_used(&pool) == 0u);
}

int main(void)
{
    test_one_full_depth_mapping_is_path_compressed();
    test_nested_splits_preserve_all_128_components();
    test_fanout_insert_and_sorted_lookup();
    test_rejects_bad_paths_addresses_and_permissions();
    test_oom_split_is_transactional();
    test_rejects_invalid_initialization();
    puts("DAK 128-level address fabric tests passed");
    return 0;
}
