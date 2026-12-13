#ifndef DAK_KERNEL_FIRMWARE_INVENTORY_H
#define DAK_KERNEL_FIRMWARE_INVENTORY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_FIRMWARE_NAME_MAX 64u
#define DAK_FIRMWARE_COMPATIBLE_MAX 96u
#define DAK_FDT_MAX_DEVICES 64u
#define DAK_FDT_MAX_DEPTH 16u
#define DAK_SMBIOS_TABLE_MAX_SIZE (1024u * 1024u)

typedef enum dak_firmware_status {
    DAK_FIRMWARE_OK = 0,
    DAK_FIRMWARE_INVALID_ARGUMENT = -1,
    DAK_FIRMWARE_BAD_ENTRY_POINT = -2,
    DAK_FIRMWARE_BAD_TABLE = -3,
    DAK_FIRMWARE_CAPACITY = -4,
    DAK_FIRMWARE_NOT_FOUND = -5
} dak_firmware_status;

typedef const uint8_t *(*dak_firmware_map_fn)(
    void *context, uint64_t physical_address, size_t length);

typedef struct dak_firmware_map_ops {
    void *context;
    dak_firmware_map_fn map;
} dak_firmware_map_ops;

typedef struct dak_smbios_summary {
    uint8_t major_version;
    uint8_t minor_version;
    uint8_t document_revision;
    uint8_t entry_point_revision;
    uint32_t table_length;
    uint32_t structure_count;
    uint32_t processor_count;
    uint32_t memory_device_count;
    char system_manufacturer[DAK_FIRMWARE_NAME_MAX];
    char product_name[DAK_FIRMWARE_NAME_MAX];
    char serial_number[DAK_FIRMWARE_NAME_MAX];
} dak_smbios_summary;

/* entry_point is the mapped SMBIOS 2.x or 3.x entry-point structure. */
dak_firmware_status dak_smbios_discover(
    const void *entry_point,
    const dak_firmware_map_ops *map_ops,
    dak_smbios_summary *summary
);

typedef struct dak_fdt_device {
    char name[DAK_FIRMWARE_NAME_MAX];
    char compatible[DAK_FIRMWARE_COMPATIBLE_MAX];
    uint64_t register_base;
    uint64_t register_size;
    uint8_t has_register_range;
    uint8_t reserved[7];
} dak_fdt_device;

typedef struct dak_fdt_inventory {
    size_t count;
    dak_fdt_device devices[DAK_FDT_MAX_DEVICES];
} dak_fdt_inventory;

/*
 * Parses a flattened Device Tree blob into a bounded, read-only inventory.
 * Only enabled nodes with a compatible property are reported. The first reg
 * tuple is retained; bus-specific address translation is a later service.
 */
dak_firmware_status dak_fdt_discover(
    const void *blob,
    size_t blob_length,
    dak_fdt_inventory *inventory
);

#ifdef __cplusplus
}
#endif

#endif
