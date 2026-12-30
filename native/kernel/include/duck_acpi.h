#ifndef DUCK_ACPI_H
#define DUCK_ACPI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_ACPI_SIGNATURE_BYTES 4u
#define DUCK_ACPI_HEADER_BYTES 36u
#define DUCK_ACPI_RSDP_V1_BYTES 20u
#define DUCK_ACPI_RSDP_V2_MIN_BYTES 36u
#define DUCK_ACPI_MAX_ROOT_ENTRIES 1024u
#define DUCK_ACPI_MAX_MCFG_WINDOWS 32u

typedef int (*duck_acpi_phys_read_fn)(
    void *context, uint64_t physical_address, void *buffer, size_t length
);

typedef struct duck_acpi_reader {
    void *context;
    duck_acpi_phys_read_fn read;
} duck_acpi_reader;

typedef struct duck_acpi_rsdp {
    uint8_t revision;
    uint32_t rsdt_address;
    uint64_t xsdt_address;
    uint32_t length;
} duck_acpi_rsdp;

typedef struct duck_acpi_table_header {
    char signature[4];
    uint32_t length;
    uint8_t revision;
    uint8_t checksum;
    char oem_id[6];
    char oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creator_revision;
} duck_acpi_table_header;

typedef enum duck_acpi_status {
    DUCK_ACPI_OK = 0,
    DUCK_ACPI_INVALID_ARGUMENT = 1,
    DUCK_ACPI_NOT_FOUND = 2,
    DUCK_ACPI_IO_ERROR = 3,
    DUCK_ACPI_INVALID_RSDP = 4,
    DUCK_ACPI_INVALID_TABLE = 5,
    DUCK_ACPI_CHECKSUM_ERROR = 6,
    DUCK_ACPI_CAPACITY_EXHAUSTED = 7,
    DUCK_ACPI_MCFG_NOT_FOUND = 8
} duck_acpi_status;

/* Scan a caller-selected ACPI/BIOS memory window for a 16-byte aligned RSDP. */
duck_acpi_status duck_acpi_find_rsdp(
    const duck_acpi_reader *reader,
    uint64_t physical_start,
    size_t length,
    uint64_t *rsdp_physical_address,
    duck_acpi_rsdp *out
);

/* Discover and copy the MCFG table through an explicit physical-read provider. */
duck_acpi_status duck_acpi_read_mcfg(
    const duck_acpi_reader *reader,
    uint64_t rsdp_physical_address,
    void *table_buffer,
    size_t table_capacity,
    size_t *table_length
);

const char *duck_acpi_status_name(duck_acpi_status status);

#ifdef __cplusplus
}
#endif

#endif
