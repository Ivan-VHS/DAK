#ifndef DUCK_BLOCK_DEVICE_H
#define DUCK_BLOCK_DEVICE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum DuckBlockStatus {
    DUCK_BLOCK_OK = 0,
    DUCK_BLOCK_INVALID_ARGUMENT,
    DUCK_BLOCK_INVALID_GEOMETRY,
    DUCK_BLOCK_OUT_OF_RANGE,
    DUCK_BLOCK_READ_ONLY,
    DUCK_BLOCK_IO_ERROR
} DuckBlockStatus;

typedef bool (*DuckBlockReadFn)(void *context, uint64_t first_lba,
                                uint32_t block_count, void *buffer);
typedef bool (*DuckBlockWriteFn)(void *context, uint64_t first_lba,
                                 uint32_t block_count, const void *buffer);

typedef struct DuckBlockDevice {
    void *context;
    uint64_t block_count;
    uint32_t block_size;
    bool writable;
    DuckBlockReadFn read_blocks;
    DuckBlockWriteFn write_blocks;
} DuckBlockDevice;

DuckBlockStatus duck_block_device_validate(const DuckBlockDevice *device);
DuckBlockStatus duck_block_read(const DuckBlockDevice *device,
                                uint64_t first_lba, uint32_t block_count,
                                void *buffer);
DuckBlockStatus duck_block_write(const DuckBlockDevice *device,
                                 uint64_t first_lba, uint32_t block_count,
                                 const void *buffer);

#ifdef __cplusplus
}
#endif

#endif
