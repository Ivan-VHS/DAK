#ifndef DUCKOS_INITRAMFS_H
#define DUCKOS_INITRAMFS_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define DUCK_INITRAMFS_NAME_CAP 4096u
typedef struct {
    char name[DUCK_INITRAMFS_NAME_CAP];
    uint64_t file_size;
    uint64_t data_offset;
    uint32_t mode;
    uint32_t reserved;
} duck_initramfs_entry_info;

bool initramfs_validate(const void *archive, uint64_t archive_size,
                        uint64_t *entry_count);
bool initramfs_entry_at(const void *archive, uint64_t archive_size,
                        uint64_t index, duck_initramfs_entry_info *entry);
bool initramfs_read_file(const void *archive, uint64_t archive_size,
                         const char *name, void *destination,
                         uint64_t destination_capacity, uint64_t *bytes_read);

#endif
