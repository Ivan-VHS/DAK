#include "firmware_inventory.h"

#define SMBIOS2_ENTRY_MIN_LENGTH 31u
#define SMBIOS3_ENTRY_MIN_LENGTH 24u
#define SMBIOS_TYPE_SYSTEM_INFORMATION 1u
#define SMBIOS_TYPE_PROCESSOR_INFORMATION 4u
#define SMBIOS_TYPE_MEMORY_DEVICE 17u
#define SMBIOS_TYPE_END 127u

#define FDT_MAGIC UINT32_C(0xd00dfeed)
#define FDT_BEGIN_NODE 1u
#define FDT_END_NODE 2u
#define FDT_PROPERTY 3u
#define FDT_NOP 4u
#define FDT_END 9u

static uint16_t read_le16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}
static uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8u) |
        ((uint32_t)p[2] << 16u) | ((uint32_t)p[3] << 24u);
}
static uint64_t read_le64(const uint8_t *p) {
    return (uint64_t)read_le32(p) | ((uint64_t)read_le32(p + 4u) << 32u);
}
static uint32_t read_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24u) | ((uint32_t)p[1] << 16u) |
        ((uint32_t)p[2] << 8u) | (uint32_t)p[3];
}
static uint64_t read_be_cells(const uint8_t *p, uint32_t cells) {
    uint64_t value = 0u;
    for (uint32_t index = 0u; index < cells; ++index) {
        value = (value << 32u) | (uint64_t)read_be32(p + (size_t)index * 4u);
    }
    return value;
}
static int checksum_ok(const uint8_t *p, size_t length) {
    uint8_t sum = 0u;
    if (p == NULL || length == 0u) return 0;
    for (size_t index = 0u; index < length; ++index) {
        sum = (uint8_t)(sum + p[index]);
    }
    return sum == 0u;
}
static void copy_string(char *destination, size_t capacity,
                        const uint8_t *source, size_t source_length) {
    size_t index = 0u;
    if (destination == NULL || capacity == 0u) return;
    while (index + 1u < capacity && index < source_length &&
           source[index] != 0u) {
        const uint8_t value = source[index];
        destination[index] = value >= 0x20u && value <= 0x7eu
            ? (char)value : '?';
        ++index;
    }
    destination[index] = '\0';
}
static const uint8_t *smbios_string(
    const uint8_t *strings, size_t strings_length, uint8_t wanted,
    size_t *out_length
) {
    size_t offset = 0u;
    uint8_t current = 1u;
    if (out_length != NULL) *out_length = 0u;
    if (wanted == 0u || strings == NULL) return NULL;

    while (offset + 1u < strings_length) {
        size_t end = offset;
        while (end < strings_length && strings[end] != 0u) ++end;
        if (end >= strings_length) return NULL;
        if (end == offset) return NULL;
        if (current == wanted) {
            if (out_length != NULL) *out_length = end - offset;
            return strings + offset;
        }
        ++current;
        offset = end + 1u;
    }
    return NULL;
}

static dak_firmware_status parse_smbios_table(
    const uint8_t *table, size_t length, dak_smbios_summary *summary
) {
    size_t offset = 0u;
    uint32_t structures = 0u;
    int saw_end = 0;

    while (offset + 4u <= length && structures < 4096u) {
        const uint8_t *structure = table + offset;
        const uint8_t type = structure[0];
        const uint8_t formatted_length = structure[1];
        const size_t formatted_end = offset + (size_t)formatted_length;
        size_t strings_end;
        size_t strings_start;
        const uint8_t *strings;
        size_t strings_length;

        if (formatted_length < 4u || formatted_end > length) {
            return DAK_FIRMWARE_BAD_TABLE;
        }
        strings_start = formatted_end;
        strings_end = strings_start;
        while (strings_end + 1u < length &&
               !(table[strings_end] == 0u && table[strings_end + 1u] == 0u)) {
            ++strings_end;
        }
        if (strings_end + 1u >= length) return DAK_FIRMWARE_BAD_TABLE;
        strings = table + strings_start;
        strings_length = strings_end - strings_start + 2u;

        ++structures;
        if (type == SMBIOS_TYPE_SYSTEM_INFORMATION && formatted_length >= 8u) {
            size_t value_length = 0u;
            const uint8_t *value = smbios_string(
                strings, strings_length, structure[4], &value_length);
            if (value != NULL && summary->system_manufacturer[0] == '\0') {
                copy_string(summary->system_manufacturer,
                    sizeof(summary->system_manufacturer), value, value_length);
            }
            value = smbios_string(strings, strings_length, structure[5],
                                  &value_length);
            if (value != NULL && summary->product_name[0] == '\0') {
                copy_string(summary->product_name,
                    sizeof(summary->product_name), value, value_length);
            }
            value = smbios_string(strings, strings_length, structure[7],
                                  &value_length);
            if (value != NULL && summary->serial_number[0] == '\0') {
                copy_string(summary->serial_number,
                    sizeof(summary->serial_number), value, value_length);
            }
        } else if (type == SMBIOS_TYPE_PROCESSOR_INFORMATION) {
            ++summary->processor_count;
        } else if (type == SMBIOS_TYPE_MEMORY_DEVICE) {
            ++summary->memory_device_count;
        }

        offset = strings_end + 2u;
        if (type == SMBIOS_TYPE_END) {
            saw_end = 1;
            break;
        }
    }

    if (structures == 0u || saw_end == 0) return DAK_FIRMWARE_BAD_TABLE;
    summary->structure_count = structures;
    return DAK_FIRMWARE_OK;
}

dak_firmware_status dak_smbios_discover(
    const void *entry_point_pointer,
    const dak_firmware_map_ops *map_ops,
    dak_smbios_summary *summary
) {
    const uint8_t *entry = (const uint8_t *)entry_point_pointer;
    const uint8_t *table;
    uint64_t table_address;
    uint32_t table_length;
    size_t entry_length;
    int version3;

    if (entry == NULL || map_ops == NULL || map_ops->map == NULL ||
        summary == NULL) return DAK_FIRMWARE_INVALID_ARGUMENT;

    for (size_t index = 0u; index < sizeof(*summary); ++index) {
        ((uint8_t *)summary)[index] = 0u;
    }

    version3 = entry[0] == '_' && entry[1] == 'S' &&
        entry[2] == 'M' && entry[3] == '3' && entry[4] == '_';
    if (version3) {
        entry_length = entry[6];
        if (entry_length < SMBIOS3_ENTRY_MIN_LENGTH || entry_length > 64u ||
            !checksum_ok(entry, entry_length)) {
            return DAK_FIRMWARE_BAD_ENTRY_POINT;
        }
        summary->major_version = entry[7];
        summary->minor_version = entry[8];
        summary->document_revision = entry[9];
        summary->entry_point_revision = entry[10];
        table_length = read_le32(entry + 12u);
        table_address = read_le64(entry + 16u);
    } else {
        if (!(entry[0] == '_' && entry[1] == 'S' &&
              entry[2] == 'M' && entry[3] == '_')) {
            return DAK_FIRMWARE_BAD_ENTRY_POINT;
        }
        entry_length = entry[5];
        if (entry_length < SMBIOS2_ENTRY_MIN_LENGTH || entry_length > 64u ||
            !checksum_ok(entry, entry_length) ||
            entry[16] != '_' || entry[17] != 'D' ||
            entry[18] != 'M' || entry[19] != 'I' || entry[20] != '_' ||
            !checksum_ok(entry + 16u, 15u)) {
            return DAK_FIRMWARE_BAD_ENTRY_POINT;
        }
        summary->major_version = entry[6];
        summary->minor_version = entry[7];
        summary->entry_point_revision = entry[10];
        table_length = read_le16(entry + 22u);
        table_address = read_le32(entry + 24u);
    }

    if (table_length == 0u || table_length > DAK_SMBIOS_TABLE_MAX_SIZE ||
        table_address == 0u) return DAK_FIRMWARE_BAD_ENTRY_POINT;
    table = map_ops->map(map_ops->context, table_address, table_length);
    if (table == NULL) return DAK_FIRMWARE_BAD_TABLE;
    summary->table_length = table_length;
    return parse_smbios_table(table, table_length, summary);
}

typedef struct dak_fdt_node_context {
    char name[DAK_FIRMWARE_NAME_MAX];
    char compatible[DAK_FIRMWARE_COMPATIBLE_MAX];
    uint32_t parent_address_cells;
    uint32_t parent_size_cells;
    uint32_t address_cells;
    uint32_t size_cells;
    uint64_t register_base;
    uint64_t register_size;
    uint8_t has_register_range;
    uint8_t disabled;
} dak_fdt_node_context;

static void copy_fdt_string(char *destination, size_t capacity,
                            const uint8_t *source, size_t length) {
    copy_string(destination, capacity, source, length);
}

static int fdt_copy_one_string(char *destination, size_t capacity,
                               const uint8_t *value, size_t length) {
    size_t end = 0u;
    while (end < length && value[end] != 0u) ++end;
    if (end == length || end == 0u) return 0;
    copy_fdt_string(destination, capacity, value, end);
    return 1;
}

static int fdt_string_at(const uint8_t *strings, uint32_t strings_size,
                         uint32_t offset, const uint8_t **out_name,
                         size_t *out_name_length) {
    if (offset >= strings_size || out_name == NULL ||
        out_name_length == NULL) return 0;
    for (uint32_t index = offset; index < strings_size; ++index) {
        if (strings[index] == 0u) {
            *out_name = strings + offset;
            *out_name_length = (size_t)(index - offset);
            return 1;
        }
    }
    return 0;
}

static int fdt_name_equals(
    const uint8_t *name, size_t name_length, const char *expected
) {
    size_t index = 0u;
    while (expected[index] != '\0') {
        if (index >= name_length || name[index] != (uint8_t)expected[index]) {
            return 0;
        }
        ++index;
    }
    return index == name_length;
}

dak_firmware_status dak_fdt_discover(
    const void *blob_pointer,
    size_t blob_length,
    dak_fdt_inventory *inventory
) {
    const uint8_t *blob = (const uint8_t *)blob_pointer;
    const uint8_t *structure;
    const uint8_t *strings;
    uint32_t total_size;
    uint32_t struct_offset;
    uint32_t strings_offset;
    uint32_t struct_size;
    uint32_t strings_size;
    size_t offset = 0u;
    size_t depth = 0u;
    int ended = 0;
    dak_fdt_node_context stack[DAK_FDT_MAX_DEPTH];

    if (blob == NULL || inventory == NULL || blob_length < 40u) {
        return DAK_FIRMWARE_INVALID_ARGUMENT;
    }
    inventory->count = 0u;
    if (read_be32(blob) != FDT_MAGIC) return DAK_FIRMWARE_BAD_TABLE;

    total_size = read_be32(blob + 4u);
    struct_offset = read_be32(blob + 8u);
    strings_offset = read_be32(blob + 12u);
    strings_size = read_be32(blob + 32u);
    struct_size = read_be32(blob + 36u);
    if (total_size < 40u || total_size > blob_length ||
        total_size > (2u * 1024u * 1024u) ||
        struct_offset > total_size || struct_size > total_size - struct_offset ||
        strings_offset > total_size || strings_size > total_size - strings_offset) {
        return DAK_FIRMWARE_BAD_TABLE;
    }
    structure = blob + struct_offset;
    strings = blob + strings_offset;

    while (offset + 4u <= struct_size && !ended) {
        const uint32_t token = read_be32(structure + offset);
        offset += 4u;

        if (token == FDT_BEGIN_NODE) {
            size_t name_length = 0u;
            dak_fdt_node_context *node;
            if (depth >= DAK_FDT_MAX_DEPTH) return DAK_FIRMWARE_CAPACITY;
            while (offset + name_length < struct_size &&
                   structure[offset + name_length] != 0u) {
                ++name_length;
            }
            if (offset + name_length >= struct_size) return DAK_FIRMWARE_BAD_TABLE;
            node = &stack[depth];
            for (size_t i = 0u; i < sizeof(*node); ++i) {
                ((uint8_t *)node)[i] = 0u;
            }
            if (depth == 0u) {
                node->parent_address_cells = 2u;
                node->parent_size_cells = 1u;
            } else {
                node->parent_address_cells = stack[depth - 1u].address_cells;
                node->parent_size_cells = stack[depth - 1u].size_cells;
            }
            node->address_cells = node->parent_address_cells;
            node->size_cells = node->parent_size_cells;
            copy_fdt_string(node->name, sizeof(node->name),
                            structure + offset, name_length);
            offset += name_length + 1u;
            offset = (offset + 3u) & ~(size_t)3u;
            if (offset > struct_size) return DAK_FIRMWARE_BAD_TABLE;
            ++depth;
        } else if (token == FDT_END_NODE) {
            dak_fdt_node_context *node;
            if (depth == 0u) return DAK_FIRMWARE_BAD_TABLE;
            node = &stack[depth - 1u];
            if (!node->disabled && node->compatible[0] != '\0') {
                dak_fdt_device *device;
                if (inventory->count >= DAK_FDT_MAX_DEVICES) {
                    return DAK_FIRMWARE_CAPACITY;
                }
                device = &inventory->devices[inventory->count++];
                for (size_t i = 0u; i < sizeof(*device); ++i) {
                    ((uint8_t *)device)[i] = 0u;
                }
                copy_fdt_string(device->name, sizeof(device->name),
                                (const uint8_t *)node->name,
                                sizeof(node->name));
                copy_fdt_string(device->compatible, sizeof(device->compatible),
                                (const uint8_t *)node->compatible,
                                sizeof(node->compatible));
                device->register_base = node->register_base;
                device->register_size = node->register_size;
                device->has_register_range = node->has_register_range;
            }
            --depth;
        } else if (token == FDT_PROPERTY) {
            uint32_t property_length;
            uint32_t name_offset;
            const uint8_t *property_name;
            size_t property_name_length = 0u;
            const uint8_t *value;
            dak_fdt_node_context *node;
            if (depth == 0u || offset + 8u > struct_size) {
                return DAK_FIRMWARE_BAD_TABLE;
            }
            property_length = read_be32(structure + offset);
            name_offset = read_be32(structure + offset + 4u);
            offset += 8u;
            if (property_length > struct_size - offset ||
                !fdt_string_at(strings, strings_size, name_offset,
                               &property_name, &property_name_length)) {
                return DAK_FIRMWARE_BAD_TABLE;
            }
            value = structure + offset;
            node = &stack[depth - 1u];

            if (fdt_name_equals(property_name, property_name_length,
                                 "#address-cells")) {
                if (property_length != 4u) return DAK_FIRMWARE_BAD_TABLE;
                node->address_cells = read_be32(value);
                if (node->address_cells == 0u || node->address_cells > 2u) {
                    return DAK_FIRMWARE_BAD_TABLE;
                }
            } else if (fdt_name_equals(property_name, property_name_length,
                                            "#size-cells")) {
                if (property_length != 4u) return DAK_FIRMWARE_BAD_TABLE;
                node->size_cells = read_be32(value);
                if (node->size_cells > 2u) return DAK_FIRMWARE_BAD_TABLE;
            } else if (fdt_name_equals(property_name, property_name_length,
                                            "compatible")) {
                (void)fdt_copy_one_string(
                    node->compatible, sizeof(node->compatible), value, property_length);
            } else if (fdt_name_equals(property_name, property_name_length,
                                            "status")) {
                if (property_length < 3u || value[property_length - 1u] != 0u) {
                    return DAK_FIRMWARE_BAD_TABLE;
                }
                node->disabled = !(
                    (property_length == 5u && value[0] == 'o' &&
                     value[1] == 'k' && value[2] == 'a' && value[3] == 'y') ||
                    (property_length == 3u && value[0] == 'o' && value[1] == 'k')
                );
            } else if (fdt_name_equals(property_name, property_name_length,
                                       "reg")) {
                const uint32_t address_cells = node->parent_address_cells;
                const uint32_t size_cells = node->parent_size_cells;
                const uint32_t tuple_cells = address_cells + size_cells;
                if (address_cells == 0u || address_cells > 2u ||
                    size_cells > 2u || tuple_cells == 0u ||
                    property_length < tuple_cells * 4u) {
                    return DAK_FIRMWARE_BAD_TABLE;
                }
                node->register_base = read_be_cells(value, address_cells);
                node->register_size = read_be_cells(
                    value + (size_t)address_cells * 4u, size_cells);
                node->has_register_range = 1u;
            }

            offset += property_length;
            offset = (offset + 3u) & ~(size_t)3u;
            if (offset > struct_size) return DAK_FIRMWARE_BAD_TABLE;
        } else if (token == FDT_NOP) {
            continue;
        } else if (token == FDT_END) {
            if (depth != 0u) return DAK_FIRMWARE_BAD_TABLE;
            ended = 1;
        } else {
            return DAK_FIRMWARE_BAD_TABLE;
        }
    }

    if (!ended) return DAK_FIRMWARE_BAD_TABLE;
    return inventory->count != 0u ? DAK_FIRMWARE_OK : DAK_FIRMWARE_NOT_FOUND;
}
