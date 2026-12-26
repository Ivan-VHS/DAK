#include "duck_block_device.h"

static bool valid_block_size(uint32_t size)
{
    return size >= 512U && size <= 65536U && (size & (size - 1U)) == 0U;
}

DuckBlockStatus duck_block_device_validate(const DuckBlockDevice *device)
{
    if (device == 0 || device->context == 0 ||
        device->read_blocks == 0 || device->block_count == 0U) {
        return DUCK_BLOCK_INVALID_ARGUMENT;
    }
    if (!valid_block_size(device->block_size)) {
        return DUCK_BLOCK_INVALID_GEOMETRY;
    }
    if (device->writable && device->write_blocks == 0) {
        return DUCK_BLOCK_INVALID_ARGUMENT;
    }
    return DUCK_BLOCK_OK;
}

static DuckBlockStatus validate_request(const DuckBlockDevice *device,
                                        uint64_t first_lba,
                                        uint32_t block_count,
                                        const void *buffer)
{
    const DuckBlockStatus status = duck_block_device_validate(device);
    if (status != DUCK_BLOCK_OK) {
        return status;
    }
    if (buffer == 0 || block_count == 0U) {
        return DUCK_BLOCK_INVALID_ARGUMENT;
    }
    if (first_lba > device->block_count ||
        (uint64_t)block_count > device->block_count - first_lba) {
        return DUCK_BLOCK_OUT_OF_RANGE;
    }
    return DUCK_BLOCK_OK;
}

DuckBlockStatus duck_block_read(const DuckBlockDevice *device,
                                uint64_t first_lba, uint32_t block_count,
                                void *buffer)
{
    const DuckBlockStatus status =
        validate_request(device, first_lba, block_count, buffer);
    if (status != DUCK_BLOCK_OK) {
        return status;
    }
    return device->read_blocks(device->context, first_lba, block_count, buffer)
        ? DUCK_BLOCK_OK : DUCK_BLOCK_IO_ERROR;
}

DuckBlockStatus duck_block_write(const DuckBlockDevice *device,
                                 uint64_t first_lba, uint32_t block_count,
                                 const void *buffer)
{
    const DuckBlockStatus status =
        validate_request(device, first_lba, block_count, buffer);
    if (status != DUCK_BLOCK_OK) {
        return status;
    }
    if (!device->writable || device->write_blocks == 0) {
        return DUCK_BLOCK_READ_ONLY;
    }
    return device->write_blocks(device->context, first_lba, block_count, buffer)
        ? DUCK_BLOCK_OK : DUCK_BLOCK_IO_ERROR;
}
