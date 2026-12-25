#ifndef DAK_INSTALLER_DUALBOOT_H
#define DAK_INSTALLER_DUALBOOT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DUALBOOT_API_VERSION 1u
#define DAK_DUALBOOT_ID_BYTES 96u
#define DAK_DUALBOOT_LABEL_BYTES 64u
#define DAK_DUALBOOT_PATH_BYTES 160u
#define DAK_DUALBOOT_DIGEST_BYTES 65u
#define DAK_DUALBOOT_MAX_PARTITIONS 128u
#define DAK_DUALBOOT_MAX_EXTENTS 32u
#define DAK_DUALBOOT_MAX_OS 12u
#define DAK_DUALBOOT_MAX_OPERATIONS 8u
#define DAK_DUALBOOT_CONFIRMATION_BYTES 320u
#define DAK_DUALBOOT_MIN_ROOT_BYTES (UINT64_C(8) * 1024u * 1024u * 1024u)
#define DAK_DUALBOOT_ALIGNMENT_BYTES UINT64_C(1048576)

typedef void (*dak_dualboot_fill_rect_fn)(
    void *context, int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t argb
);
typedef void (*dak_dualboot_draw_text_fn)(
    void *context, int32_t x, int32_t y, const char *text, uint32_t argb
);
typedef struct dak_dualboot_canvas {
    void *context;
    int32_t width;
    int32_t height;
    dak_dualboot_fill_rect_fn fill_rect;
    dak_dualboot_draw_text_fn draw_text;
} dak_dualboot_canvas;

typedef enum dak_dualboot_status {
    DAK_DUALBOOT_OK = 0,
    DAK_DUALBOOT_INVALID_ARGUMENT = -1,
    DAK_DUALBOOT_INVALID_DISK = -2,
    DAK_DUALBOOT_INVALID_PARTITION_MAP = -3,
    DAK_DUALBOOT_EXTENT_NOT_FOUND = -4,
    DAK_DUALBOOT_EXTENT_UNSAFE = -5,
    DAK_DUALBOOT_INSUFFICIENT_SPACE = -6,
    DAK_DUALBOOT_NO_EXISTING_OS = -7,
    DAK_DUALBOOT_UNSUPPORTED_FIRMWARE = -8,
    DAK_DUALBOOT_UNTRUSTED_IMAGE = -9,
    DAK_DUALBOOT_BACKUP_REQUIRED = -10,
    DAK_DUALBOOT_REVIEW_REQUIRED = -11,
    DAK_DUALBOOT_CONSENT_REQUIRED = -12,
    DAK_DUALBOOT_CONFIRMATION_MISMATCH = -13,
    DAK_DUALBOOT_IDENTITY_CHANGED = -14,
    DAK_DUALBOOT_BACKEND_UNAVAILABLE = -15,
    DAK_DUALBOOT_BACKEND_FAILED = -16,
    DAK_DUALBOOT_ROLLED_BACK = 1,
    DAK_DUALBOOT_RECOVERY_REQUIRED = -17
} dak_dualboot_status;

typedef enum dak_dualboot_firmware {
    DAK_DUALBOOT_FIRMWARE_UEFI = 1,
    DAK_DUALBOOT_FIRMWARE_BIOS = 2
} dak_dualboot_firmware;

typedef enum dak_dualboot_table {
    DAK_DUALBOOT_TABLE_GPT = 1,
    DAK_DUALBOOT_TABLE_MBR = 2
} dak_dualboot_table;

typedef enum dak_dualboot_partition_kind {
    DAK_DUALBOOT_PARTITION_DATA = 1,
    DAK_DUALBOOT_PARTITION_ESP = 2,
    DAK_DUALBOOT_PARTITION_BIOS_BOOT = 3,
    DAK_DUALBOOT_PARTITION_WINDOWS = 4,
    DAK_DUALBOOT_PARTITION_LINUX = 5,
    DAK_DUALBOOT_PARTITION_RECOVERY = 6,
    DAK_DUALBOOT_PARTITION_RESERVED = 7
} dak_dualboot_partition_kind;

typedef enum dak_dualboot_os_kind {
    DAK_DUALBOOT_OS_WINDOWS = 1,
    DAK_DUALBOOT_OS_LINUX = 2,
    DAK_DUALBOOT_OS_OTHER = 3
} dak_dualboot_os_kind;

typedef enum dak_dualboot_operation {
    DAK_DUALBOOT_OP_BACKUP_PARTITION_MAP = 1,
    DAK_DUALBOOT_OP_BACKUP_BOOTLOADER = 2,
    DAK_DUALBOOT_OP_CREATE_ONE_PARTITION = 3,
    DAK_DUALBOOT_OP_FORMAT_NEW_PARTITION = 4,
    DAK_DUALBOOT_OP_COPY_DUCK_OS = 5,
    DAK_DUALBOOT_OP_ADD_DUCK_BOOT_ENTRY = 6,
    DAK_DUALBOOT_OP_VERIFY_EXISTING_BOOT_ENTRIES = 7
} dak_dualboot_operation;

typedef struct dak_dualboot_partition {
    char stable_id[DAK_DUALBOOT_ID_BYTES];
    dak_dualboot_partition_kind kind;
    uint64_t first_lba;
    uint64_t sector_count;
    bool mounted;
    bool contains_user_data;
} dak_dualboot_partition;

typedef struct dak_dualboot_extent {
    char stable_id[DAK_DUALBOOT_ID_BYTES];
    uint64_t first_lba;
    uint64_t sector_count;
} dak_dualboot_extent;

typedef struct dak_dualboot_os {
    char stable_id[DAK_DUALBOOT_ID_BYTES];
    char display_name[DAK_DUALBOOT_LABEL_BYTES];
    char partition_id[DAK_DUALBOOT_ID_BYTES];
    char bootloader_path[DAK_DUALBOOT_PATH_BYTES];
    dak_dualboot_os_kind kind;
    bool bootable;
} dak_dualboot_os;

typedef struct dak_dualboot_disk {
    char stable_id[DAK_DUALBOOT_ID_BYTES];
    char model[DAK_DUALBOOT_LABEL_BYTES];
    uint64_t total_bytes;
    uint32_t logical_sector_bytes;
    uint64_t partition_map_generation;
    dak_dualboot_firmware firmware;
    dak_dualboot_table table;
    bool installer_source;
    bool read_only;
    bool removable;
    bool legacy_bios_embedding_ready;
    const dak_dualboot_partition *partitions;
    size_t partition_count;
    const dak_dualboot_extent *free_extents;
    size_t free_extent_count;
    const dak_dualboot_os *existing_os;
    size_t existing_os_count;
} dak_dualboot_disk;

typedef struct dak_dualboot_image {
    char image_id[DAK_DUALBOOT_ID_BYTES];
    char architecture[32];
    char sha256[DAK_DUALBOOT_DIGEST_BYTES];
    bool signature_verified;
} dak_dualboot_image;

typedef struct dak_dualboot_plan {
    char target_disk_id[DAK_DUALBOOT_ID_BYTES];
    char selected_extent_id[DAK_DUALBOOT_ID_BYTES];
    char backup_destination_id[DAK_DUALBOOT_ID_BYTES];
    char installer_source_disk_id[DAK_DUALBOOT_ID_BYTES];
    char image_id[DAK_DUALBOOT_ID_BYTES];
    char confirmation[DAK_DUALBOOT_CONFIRMATION_BYTES];
    uint64_t partition_map_generation;
    uint64_t disk_total_lbas;
    uint64_t first_lba;
    uint64_t sector_count;
    uint32_t logical_sector_bytes;
    dak_dualboot_firmware firmware;
    dak_dualboot_table table;
    bool image_signature_verified;
    bool layout_reviewed;
    bool explicit_consent;
    dak_dualboot_os boot_menu[DAK_DUALBOOT_MAX_OS];
    size_t boot_menu_count;
    dak_dualboot_operation operations[DAK_DUALBOOT_MAX_OPERATIONS];
    size_t operation_count;
} dak_dualboot_plan;

typedef struct dak_dualboot_result {
    dak_dualboot_status status;
    bool partition_map_backup_verified;
    bool bootloader_backup_verified;
    bool new_partition_created;
    bool boot_entry_write_attempted;
    bool bootloader_restored;
    bool new_partition_removed;
} dak_dualboot_result;

/*
 * All mutation callbacks are intentionally narrow. There is no whole-disk
 * format or whole-partition-table replacement operation in this API.
 * create_partition_in_extent must be atomic on failure and must only add one
 * partition wholly inside the reviewed unallocated extent.
 */
typedef struct dak_dualboot_backend {
    void *context;
    dak_dualboot_status (*verify_signed_image)(
        void *context, const char *image_id
    );
    dak_dualboot_status (*revalidate_snapshot)(
        void *context, const dak_dualboot_plan *plan
    );
    dak_dualboot_status (*backup_partition_map)(
        void *context, const dak_dualboot_plan *plan
    );
    dak_dualboot_status (*verify_partition_map_backup)(
        void *context, const dak_dualboot_plan *plan
    );
    dak_dualboot_status (*backup_bootloader)(
        void *context, const dak_dualboot_plan *plan
    );
    dak_dualboot_status (*verify_bootloader_backup)(
        void *context, const dak_dualboot_plan *plan
    );
    dak_dualboot_status (*create_partition_in_extent)(
        void *context, const dak_dualboot_plan *plan,
        char *created_partition_id, size_t created_partition_id_capacity
    );
    dak_dualboot_status (*verify_created_partition)(
        void *context, const dak_dualboot_plan *plan,
        const char *created_partition_id
    );
    dak_dualboot_status (*format_new_partition_only)(
        void *context, const dak_dualboot_plan *plan,
        const char *created_partition_id
    );
    dak_dualboot_status (*copy_image_to_new_partition)(
        void *context, const dak_dualboot_plan *plan,
        const char *created_partition_id
    );
    dak_dualboot_status (*verify_new_partition_image)(
        void *context, const dak_dualboot_plan *plan,
        const char *created_partition_id
    );
    dak_dualboot_status (*install_duck_boot_entry_preserving_existing)(
        void *context, const dak_dualboot_plan *plan,
        const char *created_partition_id,
        const dak_dualboot_os *existing_os, size_t existing_os_count
    );
    dak_dualboot_status (*verify_boot_menu_preserves_existing)(
        void *context, const dak_dualboot_plan *plan,
        const char *created_partition_id,
        const dak_dualboot_os *existing_os, size_t existing_os_count
    );
    dak_dualboot_status (*restore_bootloader_backup)(
        void *context, const dak_dualboot_plan *plan
    );
    dak_dualboot_status (*verify_bootloader_restored)(
        void *context, const dak_dualboot_plan *plan
    );
    dak_dualboot_status (*remove_created_partition_only)(
        void *context, const dak_dualboot_plan *plan,
        const char *created_partition_id
    );
    dak_dualboot_status (*verify_created_partition_removed)(
        void *context, const dak_dualboot_plan *plan,
        const char *created_partition_id
    );
} dak_dualboot_backend;

dak_dualboot_status dak_dualboot_build_plan(
    const dak_dualboot_disk *disk,
    const char *selected_extent_id,
    const char *installer_source_disk_id,
    const char *backup_destination_id,
    const dak_dualboot_image *image,
    bool layout_reviewed,
    bool explicit_consent,
    const char *typed_confirmation,
    dak_dualboot_plan *plan
);

dak_dualboot_status dak_dualboot_validate_plan(
    const dak_dualboot_plan *plan
);

dak_dualboot_result dak_dualboot_execute(
    const dak_dualboot_plan *plan,
    const dak_dualboot_backend *backend
);

void dak_dualboot_render_review(
    const dak_dualboot_plan *plan,
    const char *disk_label,
    const dak_dualboot_canvas *canvas
);

const char *dak_dualboot_status_name(dak_dualboot_status status);
const char *dak_dualboot_operation_name(dak_dualboot_operation operation);

#ifdef __cplusplus
}
#endif

#endif