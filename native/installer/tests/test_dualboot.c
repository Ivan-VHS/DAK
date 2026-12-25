#include "dak/installer/dualboot.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define DISK_ID "nvme-eui.duck-target"
#define EXTENT_ID "free-01"
#define SOURCE_ID "usb-installer"
#define BACKUP_ID "usb-backup"
#define CONFIRM "INSTALL nvme-eui.duck-target free-01"

typedef struct fixture {
    unsigned writes;
    unsigned add_entry_calls;
    unsigned restore_calls;
    unsigned remove_calls;
    bool fail_entry;
    bool fail_restore;
} fixture;

static dak_dualboot_partition parts[2];
static dak_dualboot_extent extents[1];
static dak_dualboot_os systems[1];

static dak_dualboot_disk make_disk(void) {
    dak_dualboot_disk disk;
    memset(parts, 0, sizeof(parts));
    memset(extents, 0, sizeof(extents));
    memset(systems, 0, sizeof(systems));
    memset(&disk, 0, sizeof(disk));

    (void)snprintf(disk.stable_id, sizeof(disk.stable_id), "%s", DISK_ID);
    (void)snprintf(disk.model, sizeof(disk.model), "%s", "NVMe test disk");
    disk.total_bytes = UINT64_C(128) * 1024u * 1024u * 1024u;
    disk.logical_sector_bytes = 512u;
    disk.partition_map_generation = 42u;
    disk.firmware = DAK_DUALBOOT_FIRMWARE_UEFI;
    disk.table = DAK_DUALBOOT_TABLE_GPT;
    disk.partitions = parts;
    disk.partition_count = 2u;
    disk.free_extents = extents;
    disk.free_extent_count = 1u;
    disk.existing_os = systems;
    disk.existing_os_count = 1u;

    (void)snprintf(parts[0].stable_id, sizeof(parts[0].stable_id), "%s", "esp");
    parts[0].kind = DAK_DUALBOOT_PARTITION_ESP;
    parts[0].first_lba = 2048u;
    parts[0].sector_count = UINT64_C(1048576);
    (void)snprintf(parts[1].stable_id, sizeof(parts[1].stable_id), "%s", "windows-c");
    parts[1].kind = DAK_DUALBOOT_PARTITION_WINDOWS;
    parts[1].first_lba = UINT64_C(1050624);
    parts[1].sector_count = UINT64_C(100000000);
    parts[1].mounted = true;
    parts[1].contains_user_data = true;

    (void)snprintf(extents[0].stable_id, sizeof(extents[0].stable_id), "%s", EXTENT_ID);
    extents[0].first_lba = UINT64_C(101052672);
    extents[0].sector_count = UINT64_C(20971520);

    (void)snprintf(systems[0].stable_id, sizeof(systems[0].stable_id), "%s", "windows-boot-manager");
    (void)snprintf(systems[0].display_name, sizeof(systems[0].display_name), "%s", "Windows 11");
    (void)snprintf(systems[0].partition_id, sizeof(systems[0].partition_id), "%s", "windows-c");
    (void)snprintf(systems[0].bootloader_path, sizeof(systems[0].bootloader_path), "%s",
                   "\\EFI\\Microsoft\\Boot\\bootmgfw.efi");
    systems[0].kind = DAK_DUALBOOT_OS_WINDOWS;
    systems[0].bootable = true;
    return disk;
}

static dak_dualboot_image make_image(void) {
    dak_dualboot_image image;
    memset(&image, 0, sizeof(image));
    (void)snprintf(image.image_id, sizeof(image.image_id), "%s", "duckos-test");
    (void)snprintf(image.architecture, sizeof(image.architecture), "%s", "x86_64");
    (void)snprintf(image.sha256, sizeof(image.sha256), "%s",
        "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");
    image.signature_verified = true;
    return image;
}

static dak_dualboot_status verify_image(void *ctx, const char *id) {
    (void)ctx;
    assert(strcmp(id, "duckos-test") == 0);
    return DAK_DUALBOOT_OK;
}
static dak_dualboot_status revalidate(void *ctx, const dak_dualboot_plan *p) {
    (void)ctx;
    assert(p->partition_map_generation == 42u);
    return DAK_DUALBOOT_OK;
}
static dak_dualboot_status backup(void *ctx, const dak_dualboot_plan *p) {
    fixture *f = ctx; (void)p; ++f->writes; return DAK_DUALBOOT_OK;
}
static dak_dualboot_status verify_backup(void *ctx, const dak_dualboot_plan *p) {
    (void)ctx; (void)p; return DAK_DUALBOOT_OK;
}
static dak_dualboot_status create_partition(void *ctx, const dak_dualboot_plan *p,
                                             char *id, size_t capacity) {
    fixture *f = ctx; ++f->writes;
    assert(p->first_lba == extents[0].first_lba);
    (void)snprintf(id, capacity, "%s", "duck-new-partition");
    return DAK_DUALBOOT_OK;
}
static dak_dualboot_status verify_partition(void *ctx, const dak_dualboot_plan *p,
                                             const char *id) {
    (void)ctx; (void)p; assert(strcmp(id, "duck-new-partition") == 0);
    return DAK_DUALBOOT_OK;
}
static dak_dualboot_status format_partition(void *ctx, const dak_dualboot_plan *p,
                                             const char *id) {
    fixture *f = ctx; (void)p; ++f->writes;
    assert(strcmp(id, "duck-new-partition") == 0);
    return DAK_DUALBOOT_OK;
}
static dak_dualboot_status copy_image(void *ctx, const dak_dualboot_plan *p,
                                       const char *id) {
    fixture *f = ctx; (void)p; ++f->writes;
    assert(strcmp(id, "duck-new-partition") == 0);
    return DAK_DUALBOOT_OK;
}
static dak_dualboot_status install_entry(void *ctx, const dak_dualboot_plan *p,
    const char *id, const dak_dualboot_os *existing, size_t count) {
    fixture *f = ctx; (void)p;
    ++f->add_entry_calls;
    assert(strcmp(id, "duck-new-partition") == 0);
    assert(count == 1u && strcmp(existing[0].display_name, "Windows 11") == 0);
    assert(strcmp(existing[0].bootloader_path, "\\EFI\\Microsoft\\Boot\\bootmgfw.efi") == 0);
    return f->fail_entry ? DAK_DUALBOOT_BACKEND_FAILED : DAK_DUALBOOT_OK;
}
static dak_dualboot_status verify_menu(void *ctx, const dak_dualboot_plan *p,
    const char *id, const dak_dualboot_os *existing, size_t count) {
    (void)ctx; (void)p; (void)id; (void)existing; (void)count;
    return DAK_DUALBOOT_OK;
}
static dak_dualboot_status restore_boot(void *ctx, const dak_dualboot_plan *p) {
    fixture *f = ctx; (void)p; ++f->restore_calls;
    return f->fail_restore ? DAK_DUALBOOT_BACKEND_FAILED : DAK_DUALBOOT_OK;
}
static dak_dualboot_status verify_restored(void *ctx, const dak_dualboot_plan *p) {
    (void)ctx; (void)p; return DAK_DUALBOOT_OK;
}
static dak_dualboot_status remove_partition(void *ctx, const dak_dualboot_plan *p,
                                             const char *id) {
    fixture *f = ctx; (void)p; ++f->remove_calls;
    assert(strcmp(id, "duck-new-partition") == 0);
    return DAK_DUALBOOT_OK;
}
static dak_dualboot_status verify_removed(void *ctx, const dak_dualboot_plan *p,
                                          const char *id) {
    (void)ctx; (void)p; (void)id; return DAK_DUALBOOT_OK;
}

static dak_dualboot_backend make_backend(fixture *f) {
    dak_dualboot_backend b;
    memset(&b, 0, sizeof(b));
    b.context = f;
    b.verify_signed_image = verify_image;
    b.revalidate_snapshot = revalidate;
    b.backup_partition_map = backup;
    b.verify_partition_map_backup = verify_backup;
    b.backup_bootloader = backup;
    b.verify_bootloader_backup = verify_backup;
    b.create_partition_in_extent = create_partition;
    b.verify_created_partition = verify_partition;
    b.format_new_partition_only = format_partition;
    b.copy_image_to_new_partition = copy_image;
    b.verify_new_partition_image = verify_partition;
    b.install_duck_boot_entry_preserving_existing = install_entry;
    b.verify_boot_menu_preserves_existing = verify_menu;
    b.restore_bootloader_backup = restore_boot;
    b.verify_bootloader_restored = verify_restored;
    b.remove_created_partition_only = remove_partition;
    b.verify_created_partition_removed = verify_removed;
    return b;
}

static dak_dualboot_plan make_plan(
    dak_dualboot_disk *disk, dak_dualboot_image *image,
    bool reviewed, bool consent, const char *confirmation
) {
    dak_dualboot_plan plan;
    assert(dak_dualboot_build_plan(disk, EXTENT_ID, SOURCE_ID, BACKUP_ID,
        image, reviewed, consent, confirmation, &plan) == DAK_DUALBOOT_OK);
    return plan;
}

static void test_safe_plan_and_success(void) {
    dak_dualboot_disk disk = make_disk();
    dak_dualboot_image image = make_image();
    dak_dualboot_plan plan = make_plan(&disk, &image, true, true, CONFIRM);
    fixture f = {0};
    dak_dualboot_backend backend = make_backend(&f);
    dak_dualboot_result result = dak_dualboot_execute(&plan, &backend);

    assert(plan.operation_count == 7u && plan.boot_menu_count == 1u);
    assert(result.status == DAK_DUALBOOT_OK);
    assert(result.partition_map_backup_verified && result.bootloader_backup_verified);
    assert(result.new_partition_created && f.add_entry_calls == 1u);
    assert(f.restore_calls == 0u && f.remove_calls == 0u);
}

static void test_review_consent_confirmation_and_extent_gates(void) {
    dak_dualboot_disk disk = make_disk();
    dak_dualboot_image image = make_image();
    dak_dualboot_plan plan;
    fixture f = {0};
    dak_dualboot_backend backend = make_backend(&f);
    dak_dualboot_result result;

    assert(dak_dualboot_build_plan(&disk, EXTENT_ID, SOURCE_ID, BACKUP_ID,
        &image, false, false, NULL, &plan) == DAK_DUALBOOT_OK);
    result = dak_dualboot_execute(&plan, &backend);
    assert(result.status == DAK_DUALBOOT_REVIEW_REQUIRED && f.writes == 0u);

    assert(dak_dualboot_build_plan(&disk, EXTENT_ID, SOURCE_ID, BACKUP_ID,
        &image, true, false, NULL, &plan) == DAK_DUALBOOT_CONSENT_REQUIRED);
    assert(dak_dualboot_build_plan(&disk, EXTENT_ID, SOURCE_ID, BACKUP_ID,
        &image, true, true, "INSTALL disk0 free0", &plan) ==
        DAK_DUALBOOT_CONFIRMATION_MISMATCH);

    extents[0].first_lba = parts[1].first_lba;
    assert(dak_dualboot_build_plan(&disk, EXTENT_ID, SOURCE_ID, BACKUP_ID,
        &image, false, false, NULL, &plan) == DAK_DUALBOOT_EXTENT_UNSAFE);
}

static void test_bootloader_restore_on_failure(void) {
    dak_dualboot_disk disk = make_disk();
    dak_dualboot_image image = make_image();
    dak_dualboot_plan plan = make_plan(&disk, &image, true, true, CONFIRM);
    fixture f = {0};
    dak_dualboot_backend backend;
    dak_dualboot_result result;

    f.fail_entry = true;
    backend = make_backend(&f);
    result = dak_dualboot_execute(&plan, &backend);
    assert(result.status == DAK_DUALBOOT_ROLLED_BACK);
    assert(result.bootloader_restored && result.new_partition_removed);
    assert(f.restore_calls == 1u && f.remove_calls == 1u);

    memset(&f, 0, sizeof(f));
    f.fail_entry = true;
    f.fail_restore = true;
    backend = make_backend(&f);
    result = dak_dualboot_execute(&plan, &backend);
    assert(result.status == DAK_DUALBOOT_RECOVERY_REQUIRED);
}

static void test_missing_backend_and_os_detection(void) {
    dak_dualboot_disk disk = make_disk();
    dak_dualboot_image image = make_image();
    dak_dualboot_plan plan = make_plan(&disk, &image, true, true, CONFIRM);
    dak_dualboot_backend backend;
    dak_dualboot_result result;
    memset(&backend, 0, sizeof(backend));
    result = dak_dualboot_execute(&plan, &backend);
    assert(result.status == DAK_DUALBOOT_BACKEND_UNAVAILABLE);

    systems[0].bootable = false;
    assert(dak_dualboot_build_plan(&disk, EXTENT_ID, SOURCE_ID, BACKUP_ID,
        &image, false, false, NULL, &plan) == DAK_DUALBOOT_NO_EXISTING_OS);
}

int main(void) {
    test_safe_plan_and_success();
    test_review_consent_confirmation_and_extent_gates();
    test_bootloader_restore_on_failure();
    test_missing_backend_and_os_detection();
    puts("DAK dual-boot installer tests passed");
    return 0;
}