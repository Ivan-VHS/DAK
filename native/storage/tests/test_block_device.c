#include "duck_block_device.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TEST_BLOCK_SIZE 512U
#define TEST_BLOCK_COUNT 8U

typedef struct MemoryDisk {
    uint8_t bytes[TEST_BLOCK_SIZE * TEST_BLOCK_COUNT];
} MemoryDisk;

static bool memory_read(void *context, uint64_t lba, uint32_t count, void *buffer)
{
    MemoryDisk *disk = context;
    memcpy(buffer, disk->bytes + (size_t)lba * TEST_BLOCK_SIZE,
           (size_t)count * TEST_BLOCK_SIZE);
    return true;
}

static bool memory_write(void *context, uint64_t lba, uint32_t count,
                         const void *buffer)
{
    MemoryDisk *disk = context;
    memcpy(disk->bytes + (size_t)lba * TEST_BLOCK_SIZE, buffer,
           (size_t)count * TEST_BLOCK_SIZE);
    return true;
}

int main(void)
{
    MemoryDisk disk = {{0}};
    uint8_t source[TEST_BLOCK_SIZE];
    uint8_t target[TEST_BLOCK_SIZE];
    memset(source, 0xA5, sizeof(source));

    DuckBlockDevice device = {
        &disk, TEST_BLOCK_COUNT, TEST_BLOCK_SIZE, true,
        memory_read, memory_write
    };

    assert(duck_block_device_validate(&device) == DUCK_BLOCK_OK);
    assert(duck_block_write(&device, 2U, 1U, source) == DUCK_BLOCK_OK);
    assert(duck_block_read(&device, 2U, 1U, target) == DUCK_BLOCK_OK);
    assert(memcmp(source, target, sizeof(source)) == 0);
    assert(duck_block_read(&device, 8U, 1U, target) == DUCK_BLOCK_OUT_OF_RANGE);
    assert(duck_block_read(&device, UINT64_MAX, 1U, target) == DUCK_BLOCK_OUT_OF_RANGE);

    device.writable = false;
    assert(duck_block_write(&device, 0U, 1U, source) == DUCK_BLOCK_READ_ONLY);
    device.block_size = 513U;
    assert(duck_block_device_validate(&device) == DUCK_BLOCK_INVALID_GEOMETRY);

    puts("duck-block-device: PASS");
    return 0;
}
