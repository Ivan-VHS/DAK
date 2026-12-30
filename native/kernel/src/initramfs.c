#include "initramfs.h"

static bool has_magic(const uint8_t *header)
{
    static const char magic[] = "070701";

    for (uint64_t i = 0; i < sizeof(magic) - 1; ++i) {
        if (header[i] != (uint8_t)magic[i]) {
            return false;
        }
    }

    return true;
}

static bool parse_hex32(const uint8_t *text, uint64_t *value)
{
    uint64_t result = 0;

    for (uint64_t i = 0; i < 8; ++i) {
        const uint8_t ch = text[i];
        uint64_t digit;

        if (ch >= '0' && ch <= '9') {
            digit = ch - '0';
        } else if (ch >= 'a' && ch <= 'f') {
            digit = ch - 'a' + 10;
        } else if (ch >= 'A' && ch <= 'F') {
            digit = ch - 'A' + 10;
        } else {
            return false;
        }

        result = (result << 4) | digit;
    }

    *value = result;
    return true;
}


static bool safe_archive_name(const uint8_t *name, uint64_t name_size)
{
    if (name_size < 2 || name[0] == '/' || name[name_size - 1] != 0) {
        return false;
    }

    uint64_t component_start = 0;

    for (uint64_t i = 0; i < name_size; ++i) {
        const bool at_end = i == name_size - 1;
        const uint8_t ch = name[i];

        if ((ch == '\\') || (ch == 0 && !at_end)) {
            return false;
        }

        if (ch != '/' && !at_end) {
            continue;
        }

        const uint64_t component_length = i - component_start;
        if (component_length == 0 ||
            (component_length == 1 && name[component_start] == '.') ||
            (component_length == 2 && name[component_start] == '.' &&
             name[component_start + 1] == '.')) {
            return false;
        }

        component_start = i + 1;
    }

    return true;
}


static bool safe_symlink_target(const uint8_t *target, uint64_t target_size)
{
    if (target == 0 || target_size == 0 || target[0] == '/') {
        return false;
    }

    uint64_t component_start = 0;

    for (uint64_t i = 0; i <= target_size; ++i) {
        const bool at_end = i == target_size;
        const uint8_t ch = at_end ? '/' : target[i];

        if (ch == 0 || ch == '\\') {
            return false;
        }

        if (ch != '/' && !at_end) {
            continue;
        }

        const uint64_t component_length = i - component_start;
        if (component_length == 0 ||
            (component_length == 1 && target[component_start] == '.') ||
            (component_length == 2 && target[component_start] == '.' &&
             target[component_start + 1] == '.')) {
            return false;
        }

        component_start = i + 1;
    }

    return true;
}

static bool align4(uint64_t value, uint64_t *aligned)
{
    if (value > UINT64_MAX - 3) {
        return false;
    }

    *aligned = (value + 3) & ~3ull;
    return true;
}

static bool is_trailer(const uint8_t *name, uint64_t name_size)
{
    static const char trailer[] = "TRAILER!!!";

    if (name_size != sizeof(trailer)) {
        return false;
    }

    for (uint64_t i = 0; i < sizeof(trailer) - 1; ++i) {
        if (name[i] != (uint8_t)trailer[i]) {
            return false;
        }
    }

    return name[sizeof(trailer) - 1] == 0;
}

bool initramfs_validate(const void *archive, uint64_t archive_size,
                        uint64_t *entry_count)
{
    if (archive == 0 || entry_count == 0) {
        return false;
    }

    const uint8_t *bytes = archive;
    uint64_t offset = 0;
    uint64_t entries = 0;

    while (offset <= archive_size && archive_size - offset >= 110) {
        const uint8_t *header = bytes + offset;
        uint64_t file_size;
        uint64_t name_size;
        uint64_t mode;

        if (!has_magic(header) ||
            !parse_hex32(header + 14, &mode) ||
            !parse_hex32(header + 54, &file_size) ||
            !parse_hex32(header + 94, &name_size) ||
            name_size == 0 || name_size > 4096) {
            return false;
        }

        const uint64_t name_offset = offset + 110;
        if (name_size > archive_size - name_offset) {
            return false;
        }

        const uint8_t *name = bytes + name_offset;
        if (name[name_size - 1] != 0) {
            return false;
        }

        uint64_t data_offset;
        if (!align4(name_offset + name_size, &data_offset) ||
            data_offset > archive_size ||
            file_size > archive_size - data_offset) {
            return false;
        }

        const bool trailer = is_trailer(name, name_size);
        if (trailer) {
            if (file_size != 0) {
                return false;
            }

            *entry_count = entries;
            return true;
        }

        const uint64_t file_type = mode & 0170000u;
        if (!safe_archive_name(name, name_size) ||
            (file_type != 0100000u && file_type != 0040000u &&
             file_type != 0120000u) ||
            (file_type == 0120000u &&
             !safe_symlink_target(bytes + data_offset, file_size))) {
            return false;
        }

        if (entries == UINT64_MAX) {
            return false;
        }
        ++entries;

        if (!align4(data_offset + file_size, &offset)) {
            return false;
        }
    }

    return false;
}


bool initramfs_entry_at(const void *archive, uint64_t archive_size,
                        uint64_t requested_index,
                        duck_initramfs_entry_info *entry)
{
    const uint8_t *bytes = (const uint8_t *)archive;
    uint64_t offset = 0u;
    uint64_t index = 0u;

    if (archive == NULL || entry == NULL) return false;

    while (offset <= archive_size && archive_size - offset >= 110u) {
        const uint8_t *header = bytes + offset;
        uint64_t file_size, name_size, mode;
        uint64_t name_offset, data_offset, next_offset;

        if (!has_magic(header) ||
            !parse_hex32(header + 14u, &mode) ||
            !parse_hex32(header + 54u, &file_size) ||
            !parse_hex32(header + 94u, &name_size) ||
            name_size == 0u || name_size > 4096u) return false;

        name_offset = offset + 110u;
        if (name_size > archive_size - name_offset) return false;
        if (!align4(name_offset + name_size, &data_offset) ||
            data_offset > archive_size ||
            file_size > archive_size - data_offset) return false;

        const uint8_t *name = bytes + name_offset;
        if (is_trailer(name, name_size)) return false;
        if (!safe_archive_name(name, name_size)) return false;

        if (index == requested_index) {
            uint64_t name_bytes = name_size - 1u;
            if (name_bytes >= DUCK_INITRAMFS_NAME_CAP) return false;
            for (uint64_t i = 0u; i < name_bytes; ++i) {
                if (name[i] == 0u) return false;
                entry->name[i] = (char)name[i];
            }
            entry->name[name_bytes] = '\0';
            entry->file_size = file_size;
            entry->data_offset = data_offset;
            entry->mode = (uint32_t)mode;
            entry->reserved = 0u;
            return true;
        }

        if (!align4(data_offset + file_size, &next_offset) ||
            next_offset <= offset) return false;
        offset = next_offset;
        ++index;
    }
    return false;
}

/*
 * Copy one regular file from a structurally validated newc archive.
 *
 * The caller owns the destination buffer. No archive path is created and no
 * symlink is followed. Duplicate names are rejected as ambiguous.
 */
bool initramfs_read_file(const void *archive, uint64_t archive_size,
                         const char *name, void *destination,
                         uint64_t destination_capacity, uint64_t *bytes_read)
{
    if (bytes_read != NULL) {
        *bytes_read = 0u;
    }
    if (archive == NULL || name == NULL || bytes_read == NULL) {
        return false;
    }

    uint64_t requested_length = 0u;
    while (requested_length < DUCK_INITRAMFS_NAME_CAP &&
           name[requested_length] != '\0') {
        ++requested_length;
    }
    if (requested_length == 0u ||
        requested_length >= DUCK_INITRAMFS_NAME_CAP ||
        !safe_archive_name((const uint8_t *)name, requested_length + 1u)) {
        return false;
    }

    uint64_t entry_count = 0u;
    if (!initramfs_validate(archive, archive_size, &entry_count)) {
        return false;
    }

    const uint8_t *bytes = (const uint8_t *)archive;
    uint64_t offset = 0u;
    uint64_t selected_data_offset = 0u;
    uint64_t selected_file_size = 0u;
    bool found = false;

    for (uint64_t index = 0u; index < entry_count; ++index) {
        if (offset > archive_size || archive_size - offset < 110u) {
            return false;
        }

        const uint8_t *record = bytes + offset;
        uint64_t file_size = 0u;
        uint64_t name_size = 0u;
        uint64_t mode = 0u;
        if (!has_magic(record) ||
            !parse_hex32(record + 14u, &mode) ||
            !parse_hex32(record + 54u, &file_size) ||
            !parse_hex32(record + 94u, &name_size) ||
            name_size == 0u || name_size > DUCK_INITRAMFS_NAME_CAP) {
            return false;
        }

        const uint64_t name_offset = offset + 110u;
        if (name_offset > archive_size ||
            name_size > archive_size - name_offset) {
            return false;
        }

        uint64_t data_offset = 0u;
        if (!align4(name_offset + name_size, &data_offset) ||
            data_offset > archive_size ||
            file_size > archive_size - data_offset) {
            return false;
        }

        const uint8_t *entry_name = bytes + name_offset;
        bool matches = name_size == requested_length + 1u;
        for (uint64_t character = 0u;
             matches && character < requested_length; ++character) {
            if (entry_name[character] != (uint8_t)name[character]) {
                matches = false;
            }
        }

        if (matches) {
            if (found || (mode & 0170000u) != 0100000u) {
                return false;
            }
            found = true;
            selected_data_offset = data_offset;
            selected_file_size = file_size;
        }

        if (!align4(data_offset + file_size, &offset)) {
            return false;
        }
    }

    if (!found || selected_file_size > destination_capacity ||
        (selected_file_size != 0u && destination == NULL) ||
        selected_data_offset > archive_size ||
        selected_file_size > archive_size - selected_data_offset) {
        return false;
    }

    uint8_t *output = (uint8_t *)destination;
    for (uint64_t index = 0u; index < selected_file_size; ++index) {
        output[index] = bytes[selected_data_offset + index];
    }

    *bytes_read = selected_file_size;
    return true;
}
