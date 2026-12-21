#ifndef DAK_DRIVER_ABI_H
#define DAK_DRIVER_ABI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DRIVER_ABI_MAJOR 1u
#define DAK_DRIVER_ABI_MINOR 0u
#define DAK_DRIVER_NAME_MAX 32u

#define DAK_DRIVER_CAP_BLOCK  (1ull << 0)
#define DAK_DRIVER_CAP_CHAR   (1ull << 1)
#define DAK_DRIVER_CAP_NET    (1ull << 2)
#define DAK_DRIVER_CAP_INPUT  (1ull << 3)
#define DAK_DRIVER_CAP_GPU    (1ull << 4)
#define DAK_DRIVER_CAP_AUDIO  (1ull << 5)

enum dak_driver_status {
    DAK_DRIVER_OK = 0,
    DAK_DRIVER_E_INVALID = -1,
    DAK_DRIVER_E_UNSUPPORTED = -2,
    DAK_DRIVER_E_BUSY = -3,
    DAK_DRIVER_E_IO = -4,
    DAK_DRIVER_E_TIMEOUT = -5,
    DAK_DRIVER_E_NO_DEVICE = -6
};

struct dak_device_id {
    uint16_t bus_type;
    uint16_t vendor_id;
    uint16_t device_id;
    uint16_t subsystem_vendor_id;
    uint16_t subsystem_device_id;
    uint32_t class_code;
    uint32_t revision;
};

struct dak_driver_context {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint64_t device_handle;
    uint64_t capabilities;
    const struct dak_device_id *device_id;
};

struct dak_driver_descriptor_v1 {
    uint32_t struct_size;
    uint16_t abi_major;
    uint16_t abi_minor;
    char name[DAK_DRIVER_NAME_MAX];
    uint64_t capabilities;
    int32_t (*probe)(const struct dak_device_id *device);
    int32_t (*attach)(const struct dak_driver_context *context);
    void (*detach)(uint64_t device_handle);
};

struct dak_io_request_v1 {
    uint32_t struct_size;
    uint32_t operation;
    uint64_t offset;
    uint64_t buffer_token;
    uint64_t buffer_length;
    uint32_t flags;
    uint32_t reserved;
};

struct dak_io_result_v1 {
    uint32_t struct_size;
    int32_t status;
    uint64_t bytes_transferred;
};

typedef const struct dak_driver_descriptor_v1 *
    (*dak_driver_entry_v1)(uint32_t requested_major, uint32_t requested_minor);

#ifdef __cplusplus
}
#endif

#endif
