#ifndef DAK_INSTALLER_INSTALLER_H
#define DAK_INSTALLER_INSTALLER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_INSTALLER_API_VERSION 1u
#define DAK_INSTALLER_DISK_ID_BYTES 96u
#define DAK_INSTALLER_MODEL_BYTES 64u
#define DAK_INSTALLER_ARCH_BYTES 32u
#define DAK_INSTALLER_IMAGE_ID_BYTES 96u
#define DAK_INSTALLER_DIGEST_BYTES 65u
#define DAK_INSTALLER_PARTITION_ID_BYTES 24u

typedef enum dak_installer_status {
    DAK_INSTALLER_OK = 0,
    DAK_INSTALLER_ROLLED_BACK = 1,
    DAK_INSTALLER_INVALID_ARGUMENT = -1,
    DAK_INSTALLER_INVALID_DISK = -2,
    DAK_INSTALLER_DISK_UNAVAILABLE = -3,
    DAK_INSTALLER_DUPLICATE_DISK = -4,
    DAK_INSTALLER_INSUFFICIENT_CAPACITY = -5,
    DAK_INSTALLER_BUFFER_TOO_SMALL = -6,
    DAK_INSTALLER_INVALID_LAYOUT = -7,
    DAK_INSTALLER_INVALID_IMAGE = -8,
    DAK_INSTALLER_UNTRUSTED_IMAGE = -9,
    DAK_INSTALLER_BACKUP_REQUIRED = -10,
    DAK_INSTALLER_RECOVERY_REQUIRED = -11,
    DAK_INSTALLER_CONSENT_REQUIRED = -12,
    DAK_INSTALLER_CONFIRMATION_MISMATCH = -13,
    DAK_INSTALLER_BACKEND_UNAVAILABLE = -14,
    DAK_INSTALLER_BACKEND_FAILED = -15,
    DAK_INSTALLER_CANCELLED = -16
} dak_installer_status;

typedef enum dak_installer_firmware {
    DAK_INSTALLER_FIRMWARE_UEFI = 1,
    DAK_INSTALLER_FIRMWARE_BIOS = 2
} dak_installer_firmware;

typedef enum dak_installer_partition_table {
    DAK_INSTALLER_TABLE_GPT = 1
} dak_installer_partition_table;

typedef enum dak_installer_partition_kind {
    DAK_INSTALLER_PARTITION_EFI = 1,
    DAK_INSTALLER_PARTITION_BIOS_BOOT = 2,
    DAK_INSTALLER_PARTITION_SYSTEM_A = 3,
    DAK_INSTALLER_PARTITION_SYSTEM_B = 4,
    DAK_INSTALLER_PARTITION_RECOVERY = 5,
    DAK_INSTALLER_PARTITION_USERDATA = 6
} dak_installer_partition_kind;

typedef enum dak_installer_phase {
    DAK_INSTALLER_PHASE_IDLE = 0,
    DAK_INSTALLER_PHASE_PREFLIGHT,
    DAK_INSTALLER_PHASE_VERIFYING_SOURCE,
    DAK_INSTALLER_PHASE_BACKING_UP,
    DAK_INSTALLER_PHASE_BACKUP_VERIFICATION,
    DAK_INSTALLER_PHASE_WRITING_LAYOUT,
    DAK_INSTALLER_PHASE_FORMATTING,
    DAK_INSTALLER_PHASE_COPYING,
    DAK_INSTALLER_PHASE_INSTALLING_BOOT,
    DAK_INSTALLER_PHASE_VERIFYING_INSTALL,
    DAK_INSTALLER_PHASE_PUBLISHING_BOOT,
    DAK_INSTALLER_PHASE_COMMITTED,
    DAK_INSTALLER_PHASE_ROLLED_BACK,
    DAK_INSTALLER_PHASE_RECOVERY_REQUIRED
} dak_installer_phase;

typedef enum dak_installer_page {
    DAK_INSTALLER_PAGE_WELCOME = 0,
    DAK_INSTALLER_PAGE_STORAGE,
    DAK_INSTALLER_PAGE_LAYOUT,
    DAK_INSTALLER_PAGE_SOURCE,
    DAK_INSTALLER_PAGE_REVIEW,
    DAK_INSTALLER_PAGE_PROGRESS,
    DAK_INSTALLER_PAGE_COMPLETE,
    DAK_INSTALLER_PAGE_RECOVERY
} dak_installer_page;

typedef enum dak_installer_frontend_action {
    DAK_INSTALLER_ACTION_BACK = 1,
    DAK_INSTALLER_ACTION_NEXT = 2,
    DAK_INSTALLER_ACTION_QUIT = 3
} dak_installer_frontend_action;

typedef struct dak_installer_frontend_state {
    dak_installer_page page;
    bool target_selected;
    bool layout_valid;
    bool source_verified;
    bool backup_verified;
    bool recovery_ready;
    bool explicit_consent;
    bool cancelled;
} dak_installer_frontend_state;

typedef struct dak_installer_disk {
    char stable_id[DAK_INSTALLER_DISK_ID_BYTES];
    char model[DAK_INSTALLER_MODEL_BYTES];
    uint64_t total_bytes;
    uint32_t logical_sector_bytes;
    bool removable;
    bool read_only;
    bool boot_media;
    bool has_mounted_filesystems;
    bool contains_running_system;
} dak_installer_disk;

typedef struct dak_installer_inventory {
    const dak_installer_disk *disks;
    size_t disk_count;
} dak_installer_inventory;

typedef struct dak_installer_storage_provider {
    void *context;
    dak_installer_status (*enumerate)(
        void *context,
        dak_installer_disk *disks,
        size_t capacity,
        size_t *written
    );
} dak_installer_storage_provider;

typedef struct dak_installer_image {
    char image_id[DAK_INSTALLER_IMAGE_ID_BYTES];
    char architecture[DAK_INSTALLER_ARCH_BYTES];
    char sha256[DAK_INSTALLER_DIGEST_BYTES];
    uint64_t image_bytes;
    bool signature_verified;
} dak_installer_image;

typedef struct dak_installer_partition {
    char id[DAK_INSTALLER_PARTITION_ID_BYTES];
    dak_installer_partition_kind kind;
    uint64_t first_lba;
    uint64_t sector_count;
} dak_installer_partition;

typedef struct dak_installer_layout {
    dak_installer_partition_table table;
    dak_installer_firmware firmware;
    uint32_t logical_sector_bytes;
    uint64_t total_lbas;
    dak_installer_partition *partitions;
    size_t partition_count;
    size_t partition_capacity;
} dak_installer_layout;

typedef struct dak_installer_request {
    const dak_installer_disk *target;
    const dak_installer_image *image;
    const dak_installer_layout *layout;
    char backup_disk_id[DAK_INSTALLER_DISK_ID_BYTES];
    char confirmation_id[DAK_INSTALLER_DISK_ID_BYTES];
    bool backup_destination_ready;
    bool recovery_environment_ready;
    bool explicit_consent;
} dak_installer_request;

typedef struct dak_installer_view_model {
    dak_installer_page page;
    dak_installer_firmware firmware;
    dak_installer_phase phase;
    size_t disk_count;
    const char *selected_disk_id;
    const char *image_label;
    const char *status_message;
    unsigned progress_percent;
    bool storage_provider_connected;
    bool source_verified;
    bool recovery_ready;
    bool destructive_confirmation_required;
} dak_installer_view_model;

typedef void (*dak_installer_write_line_fn)(void *context, const char *line);

typedef struct dak_installer_text_sink {
    void *context;
    dak_installer_write_line_fn write_line;
} dak_installer_text_sink;

typedef void (*dak_installer_fill_rect_fn)(
    void *context, int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t argb
);
typedef void (*dak_installer_draw_text_fn)(
    void *context, int32_t x, int32_t y, const char *text, uint32_t argb
);

typedef struct dak_installer_canvas {
    void *context;
    int32_t width;
    int32_t height;
    dak_installer_fill_rect_fn fill_rect;
    dak_installer_draw_text_fn draw_text;
} dak_installer_canvas;

typedef struct dak_installer_backend {
    void *context;
    dak_installer_status (*verify_source)(
        void *context, const dak_installer_image *image
    );
    dak_installer_status (*create_backup)(
        void *context, const dak_installer_disk *target,
        const char *backup_disk_id
    );
    dak_installer_status (*verify_backup)(
        void *context, const char *backup_disk_id
    );
    dak_installer_status (*write_partition_table)(
        void *context, const dak_installer_disk *target,
        const dak_installer_layout *layout
    );
    dak_installer_status (*format_partitions)(
        void *context, const dak_installer_disk *target,
        const dak_installer_layout *layout
    );
    dak_installer_status (*copy_system_image)(
        void *context, const dak_installer_image *image,
        const dak_installer_layout *layout
    );
    dak_installer_status (*install_bootloader)(
        void *context, const dak_installer_disk *target,
        const dak_installer_layout *layout
    );
    dak_installer_status (*verify_installation)(
        void *context, const dak_installer_image *image,
        const dak_installer_layout *layout
    );
    dak_installer_status (*publish_boot_entry)(
        void *context, const dak_installer_disk *target,
        dak_installer_firmware firmware
    );
    dak_installer_status (*rollback)(
        void *context, const dak_installer_disk *target
    );
    dak_installer_status (*verify_rollback)(
        void *context, const dak_installer_disk *target
    );
    void (*progress)(
        void *context, dak_installer_phase phase, const char *message
    );
} dak_installer_backend;

typedef struct dak_installer_result {
    dak_installer_status status;
    dak_installer_phase phase;
    bool write_attempted;
    bool rollback_attempted;
    bool rollback_verified;
} dak_installer_result;

dak_installer_status dak_installer_storage_snapshot(
    const dak_installer_storage_provider *provider,
    dak_installer_disk *disks,
    size_t capacity,
    size_t *written
);
dak_installer_status dak_installer_disk_validate(
    const dak_installer_disk *disk
);
dak_installer_status dak_installer_inventory_validate(
    const dak_installer_inventory *inventory
);
bool dak_installer_disk_is_eligible(const dak_installer_disk *disk);
const dak_installer_disk *dak_installer_storage_find(
    const dak_installer_inventory *inventory,
    const char *stable_id
);

dak_installer_status dak_installer_build_layout(
    const dak_installer_disk *disk,
    dak_installer_firmware firmware,
    dak_installer_partition *partitions,
    size_t partition_capacity,
    dak_installer_layout *layout
);
dak_installer_status dak_installer_validate_layout(
    const dak_installer_disk *disk,
    const dak_installer_layout *layout
);
dak_installer_status dak_installer_preflight(
    const dak_installer_request *request
);
dak_installer_result dak_installer_execute(
    const dak_installer_request *request,
    const dak_installer_backend *backend
);
dak_installer_status dak_installer_frontend_step(
    dak_installer_frontend_state *state,
    dak_installer_frontend_action action
);

void dak_installer_render_text(
    const dak_installer_view_model *model,
    const dak_installer_text_sink *sink
);
void dak_installer_render_graphical(
    const dak_installer_view_model *model,
    const dak_installer_canvas *canvas
);
const char *dak_installer_status_name(dak_installer_status status);
const char *dak_installer_phase_name(dak_installer_phase phase);

#ifdef __cplusplus
}
#endif

#endif
