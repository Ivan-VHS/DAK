#include "dak/installer/installer.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_installer_disk make_disk(void) {
    dak_installer_disk disk;
    memset(&disk, 0, sizeof(disk));
    (void)snprintf(disk.stable_id, sizeof(disk.stable_id), "%s",
                   "nvme-eui.0011223344556677");
    (void)snprintf(disk.model, sizeof(disk.model), "%s", "Test NVMe");
    disk.total_bytes = UINT64_C(64) * 1024u * 1024u * 1024u;
    disk.logical_sector_bytes = 512u;
    return disk;
}

static dak_installer_image make_image(void) {
    dak_installer_image image;
    memset(&image, 0, sizeof(image));
    (void)snprintf(image.image_id, sizeof(image.image_id), "%s", "dak-release-test");
    (void)snprintf(image.architecture, sizeof(image.architecture), "%s", "x86_64");
    (void)snprintf(image.sha256, sizeof(image.sha256), "%s",
        "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");
    image.image_bytes = UINT64_C(2) * 1024u * 1024u * 1024u;
    image.signature_verified = true;
    return image;
}

static dak_installer_request make_request(
    dak_installer_disk *disk,
    dak_installer_image *image,
    dak_installer_layout *layout
) {
    dak_installer_request request;
    memset(&request, 0, sizeof(request));
    request.target = disk;
    request.image = image;
    request.layout = layout;
    (void)snprintf(request.backup_disk_id, sizeof(request.backup_disk_id),
                   "%s", "usb-backup-8899");
    (void)snprintf(request.confirmation_id, sizeof(request.confirmation_id),
                   "%s", disk->stable_id);
    request.backup_destination_ready = true;
    request.recovery_environment_ready = true;
    request.explicit_consent = true;
    return request;
}

static void build_test_layout(
    dak_installer_disk *disk,
    dak_installer_partition *parts,
    dak_installer_layout *layout
) {
    assert(dak_installer_build_layout(disk, DAK_INSTALLER_FIRMWARE_UEFI,
        parts, 8u, layout) == DAK_INSTALLER_OK);
    assert(layout->partition_count >= 4u);
}

typedef struct provider_fixture {
    dak_installer_disk *source;
    size_t count;
} provider_fixture;

static dak_installer_status provider_enumerate(
    void *context, dak_installer_disk *disks, size_t capacity, size_t *written
) {
    const provider_fixture *fixture = context;
    size_t index;
    if (fixture == NULL || written == NULL) {
        return DAK_INSTALLER_INVALID_ARGUMENT;
    }
    *written = fixture->count;
    if (fixture->count > capacity) {
        return DAK_INSTALLER_BUFFER_TOO_SMALL;
    }
    if (fixture->count != 0u && disks == NULL) {
        return DAK_INSTALLER_INVALID_ARGUMENT;
    }
    for (index = 0u; index < fixture->count; ++index) {
        disks[index] = fixture->source[index];
    }
    return DAK_INSTALLER_OK;
}

static void test_storage_provider_and_inventory(void) {
    dak_installer_disk source[2];
    dak_installer_disk snapshot[2];
    provider_fixture fixture;
    dak_installer_storage_provider provider;
    dak_installer_inventory inventory;
    size_t written = 0u;

    source[0] = make_disk();
    source[1] = make_disk();
    (void)snprintf(source[1].stable_id, sizeof(source[1].stable_id), "%s",
                   "sata-wwn.8899");
    fixture.source = source;
    fixture.count = 2u;
    provider.context = &fixture;
    provider.enumerate = provider_enumerate;

    assert(dak_installer_storage_snapshot(&provider, snapshot, 2u,
        &written) == DAK_INSTALLER_OK);
    assert(written == 2u);
    inventory.disks = snapshot;
    inventory.disk_count = written;
    assert(dak_installer_storage_find(&inventory, "sata-wwn.8899") ==
           &snapshot[1]);

    assert(dak_installer_storage_snapshot(&provider, snapshot, 1u,
        &written) == DAK_INSTALLER_BUFFER_TOO_SMALL);

    (void)snprintf(source[1].stable_id, sizeof(source[1].stable_id), "%s",
                   source[0].stable_id);
    assert(dak_installer_storage_snapshot(&provider, snapshot, 2u,
        &written) == DAK_INSTALLER_DUPLICATE_DISK);
}

static void test_disk_eligibility_and_invalid_sector_size(void) {
    dak_installer_disk disk = make_disk();
    assert(dak_installer_disk_validate(&disk) == DAK_INSTALLER_OK);
    assert(dak_installer_disk_is_eligible(&disk));

    disk.read_only = true;
    assert(!dak_installer_disk_is_eligible(&disk));
    disk = make_disk();
    disk.boot_media = true;
    assert(!dak_installer_disk_is_eligible(&disk));
    disk = make_disk();
    disk.has_mounted_filesystems = true;
    assert(!dak_installer_disk_is_eligible(&disk));
    disk = make_disk();
    disk.contains_running_system = true;
    assert(!dak_installer_disk_is_eligible(&disk));
    disk = make_disk();
    disk.logical_sector_bytes = 1024u;
    assert(dak_installer_disk_validate(&disk) == DAK_INSTALLER_INVALID_DISK);
}

static void test_layouts_for_both_firmware_modes_and_4k_sector(void) {
    dak_installer_disk disk = make_disk();
    dak_installer_partition parts[8];
    dak_installer_layout layout;

    assert(dak_installer_build_layout(&disk, DAK_INSTALLER_FIRMWARE_UEFI,
        parts, 8u, &layout) == DAK_INSTALLER_OK);
    assert(parts[0].kind == DAK_INSTALLER_PARTITION_EFI);
    assert(dak_installer_validate_layout(&disk, &layout) == DAK_INSTALLER_OK);

    assert(dak_installer_build_layout(&disk, DAK_INSTALLER_FIRMWARE_BIOS,
        parts, 8u, &layout) == DAK_INSTALLER_OK);
    assert(parts[0].kind == DAK_INSTALLER_PARTITION_BIOS_BOOT);
    assert(dak_installer_validate_layout(&disk, &layout) == DAK_INSTALLER_OK);

    disk = make_disk();
    disk.logical_sector_bytes = 4096u;
    assert(dak_installer_build_layout(&disk, DAK_INSTALLER_FIRMWARE_UEFI,
        parts, 8u, &layout) == DAK_INSTALLER_OK);
    assert(parts[0].first_lba * 4096u == UINT64_C(1048576));
}

static void test_alignment_overlap_and_capacity_rejection(void) {
    dak_installer_disk disk = make_disk();
    dak_installer_partition parts[8];
    dak_installer_layout layout;

    assert(dak_installer_build_layout(&disk, DAK_INSTALLER_FIRMWARE_UEFI,
        parts, 3u, &layout) == DAK_INSTALLER_BUFFER_TOO_SMALL);
    build_test_layout(&disk, parts, &layout);

    parts[1].first_lba = parts[0].first_lba;
    assert(dak_installer_validate_layout(&disk, &layout) ==
           DAK_INSTALLER_INVALID_LAYOUT);

    disk.total_bytes = UINT64_C(4) * 1024u * 1024u * 1024u;
    assert(dak_installer_build_layout(&disk, DAK_INSTALLER_FIRMWARE_UEFI,
        parts, 8u, &layout) == DAK_INSTALLER_INSUFFICIENT_CAPACITY);
}

static void test_preflight_requires_exact_target_trust_and_recovery(void) {
    dak_installer_disk disk = make_disk();
    dak_installer_image image = make_image();
    dak_installer_partition parts[8];
    dak_installer_layout layout;
    dak_installer_request request;

    build_test_layout(&disk, parts, &layout);
    request = make_request(&disk, &image, &layout);
    assert(dak_installer_preflight(&request) == DAK_INSTALLER_OK);

    request.confirmation_id[0] = 'x';
    assert(dak_installer_preflight(&request) ==
           DAK_INSTALLER_CONFIRMATION_MISMATCH);
    request = make_request(&disk, &image, &layout);
    image.signature_verified = false;
    assert(dak_installer_preflight(&request) ==
           DAK_INSTALLER_UNTRUSTED_IMAGE);
    image = make_image();
    request = make_request(&disk, &image, &layout);
    request.backup_destination_ready = false;
    assert(dak_installer_preflight(&request) ==
           DAK_INSTALLER_BACKUP_REQUIRED);
    request = make_request(&disk, &image, &layout);
    request.explicit_consent = false;
    assert(dak_installer_preflight(&request) ==
           DAK_INSTALLER_CONSENT_REQUIRED);
    request = make_request(&disk, &image, &layout);
    request.backup_disk_id[0] = '\0';
    assert(dak_installer_preflight(&request) ==
           DAK_INSTALLER_BACKUP_REQUIRED);
}

typedef struct mock_backend {
    dak_installer_phase fail_at;
    bool fail_rollback;
    bool fail_rollback_verify;
    unsigned writes;
    unsigned rollbacks;
} mock_backend;

static dak_installer_status mock_result(
    mock_backend *mock, dak_installer_phase phase
) {
    return mock->fail_at == phase
        ? DAK_INSTALLER_BACKEND_FAILED : DAK_INSTALLER_OK;
}

static dak_installer_status mock_verify_source(
    void *context, const dak_installer_image *image
) {
    (void)image;
    return mock_result(context, DAK_INSTALLER_PHASE_VERIFYING_SOURCE);
}

static dak_installer_status mock_backup(
    void *context, const dak_installer_disk *disk,
    const char *backup_disk_id
) {
    (void)disk;
    assert(backup_disk_id != NULL && backup_disk_id[0] != '\0');
    return mock_result(context, DAK_INSTALLER_PHASE_BACKING_UP);
}

static dak_installer_status mock_verify_backup(
    void *context, const char *backup_id
) {
    (void)backup_id;
    return mock_result(context, DAK_INSTALLER_PHASE_BACKUP_VERIFICATION);
}

static dak_installer_status mock_write_layout(
    void *context, const dak_installer_disk *disk,
    const dak_installer_layout *layout
) {
    mock_backend *mock = context;
    (void)disk;
    (void)layout;
    ++mock->writes;
    return mock_result(mock, DAK_INSTALLER_PHASE_WRITING_LAYOUT);
}

static dak_installer_status mock_format(
    void *context, const dak_installer_disk *disk,
    const dak_installer_layout *layout
) {
    (void)disk;
    (void)layout;
    return mock_result(context, DAK_INSTALLER_PHASE_FORMATTING);
}

static dak_installer_status mock_copy(
    void *context, const dak_installer_image *image,
    const dak_installer_layout *layout
) {
    (void)image;
    (void)layout;
    return mock_result(context, DAK_INSTALLER_PHASE_COPYING);
}

static dak_installer_status mock_boot(
    void *context, const dak_installer_disk *disk,
    const dak_installer_layout *layout
) {
    (void)disk;
    (void)layout;
    return mock_result(context, DAK_INSTALLER_PHASE_INSTALLING_BOOT);
}

static dak_installer_status mock_verify_install(
    void *context, const dak_installer_image *image,
    const dak_installer_layout *layout
) {
    (void)image;
    (void)layout;
    return mock_result(context, DAK_INSTALLER_PHASE_VERIFYING_INSTALL);
}

static dak_installer_status mock_publish(
    void *context, const dak_installer_disk *disk,
    dak_installer_firmware firmware
) {
    (void)disk;
    (void)firmware;
    return mock_result(context, DAK_INSTALLER_PHASE_PUBLISHING_BOOT);
}

static dak_installer_status mock_rollback(
    void *context, const dak_installer_disk *disk
) {
    mock_backend *mock = context;
    (void)disk;
    ++mock->rollbacks;
    return mock->fail_rollback ? DAK_INSTALLER_BACKEND_FAILED : DAK_INSTALLER_OK;
}

static dak_installer_status mock_verify_rollback(
    void *context, const dak_installer_disk *disk
) {
    mock_backend *mock = context;
    (void)disk;
    return mock->fail_rollback_verify
        ? DAK_INSTALLER_BACKEND_FAILED : DAK_INSTALLER_OK;
}

static dak_installer_backend make_backend(mock_backend *mock) {
    dak_installer_backend backend;
    memset(&backend, 0, sizeof(backend));
    backend.context = mock;
    backend.verify_source = mock_verify_source;
    backend.create_backup = mock_backup;
    backend.verify_backup = mock_verify_backup;
    backend.write_partition_table = mock_write_layout;
    backend.format_partitions = mock_format;
    backend.copy_system_image = mock_copy;
    backend.install_bootloader = mock_boot;
    backend.verify_installation = mock_verify_install;
    backend.publish_boot_entry = mock_publish;
    backend.rollback = mock_rollback;
    backend.verify_rollback = mock_verify_rollback;
    return backend;
}

static void test_engine_commit_rollback_and_recovery(void) {
    dak_installer_disk disk = make_disk();
    dak_installer_image image = make_image();
    dak_installer_partition parts[8];
    dak_installer_layout layout;
    dak_installer_request request;
    dak_installer_result result;
    mock_backend mock = {DAK_INSTALLER_PHASE_IDLE, false, false, 0u, 0u};
    dak_installer_backend backend;

    build_test_layout(&disk, parts, &layout);
    request = make_request(&disk, &image, &layout);

    result = dak_installer_execute(&request, NULL);
    assert(result.status == DAK_INSTALLER_BACKEND_UNAVAILABLE);
    assert(!result.write_attempted);

    backend = make_backend(&mock);
    mock.fail_at = DAK_INSTALLER_PHASE_VERIFYING_SOURCE;
    result = dak_installer_execute(&request, &backend);
    assert(result.status == DAK_INSTALLER_BACKEND_FAILED);
    assert(result.phase == DAK_INSTALLER_PHASE_VERIFYING_SOURCE);
    assert(!result.write_attempted && !result.rollback_attempted);
    assert(mock.writes == 0u);

    mock.fail_at = DAK_INSTALLER_PHASE_IDLE;
    result = dak_installer_execute(&request, &backend);
    assert(result.status == DAK_INSTALLER_OK);
    assert(result.phase == DAK_INSTALLER_PHASE_COMMITTED);
    assert(result.write_attempted);

    mock.fail_at = DAK_INSTALLER_PHASE_COPYING;
    result = dak_installer_execute(&request, &backend);
    assert(result.status == DAK_INSTALLER_ROLLED_BACK);
    assert(result.rollback_attempted && result.rollback_verified);

    mock.fail_at = DAK_INSTALLER_PHASE_FORMATTING;
    mock.fail_rollback = true;
    result = dak_installer_execute(&request, &backend);
    assert(result.status == DAK_INSTALLER_RECOVERY_REQUIRED);
    assert(result.phase == DAK_INSTALLER_PHASE_RECOVERY_REQUIRED);

    mock.fail_rollback = false;
    mock.fail_rollback_verify = true;
    result = dak_installer_execute(&request, &backend);
    assert(result.status == DAK_INSTALLER_RECOVERY_REQUIRED);
    assert(!result.rollback_verified);
}

typedef struct render_capture {
    unsigned lines;
    unsigned fills;
    unsigned labels;
} render_capture;

static void capture_line(void *context, const char *line) {
    render_capture *capture = context;
    assert(line != NULL);
    ++capture->lines;
}

static void capture_fill(
    void *context, int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t argb
) {
    render_capture *capture = context;
    (void)x;
    (void)y;
    (void)argb;
    assert(width > 0 && height > 0);
    ++capture->fills;
}

static void capture_text(
    void *context, int32_t x, int32_t y, const char *text, uint32_t argb
) {
    render_capture *capture = context;
    (void)x;
    (void)y;
    (void)argb;
    assert(text != NULL);
    ++capture->labels;
}

static void test_text_and_graphical_frontends(void) {
    render_capture capture = {0u, 0u, 0u};
    dak_installer_view_model model = {
        DAK_INSTALLER_PAGE_WELCOME,
        DAK_INSTALLER_FIRMWARE_UEFI,
        DAK_INSTALLER_PHASE_IDLE,
        2u,
        "nvme-test",
        "DAK image",
        "Preview only",
        40u,
        false,
        false,
        false,
        true
    };
    dak_installer_text_sink sink = {&capture, capture_line};
    dak_installer_canvas canvas = {
        &capture, 1280, 720, capture_fill, capture_text
    };

    dak_installer_render_text(&model, &sink);
    assert(capture.lines >= 8u);
    dak_installer_render_graphical(&model, &canvas);
    assert(capture.fills >= 4u);
    assert(capture.labels >= 5u);
}


static void test_frontend_navigation_gates(void) {
    dak_installer_frontend_state state = {
        DAK_INSTALLER_PAGE_WELCOME,
        false,
        false,
        false,
        false,
        false,
        false,
        false
    };

    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_OK);
    assert(state.page == DAK_INSTALLER_PAGE_STORAGE);
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_DISK_UNAVAILABLE);

    state.target_selected = true;
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_OK);
    assert(state.page == DAK_INSTALLER_PAGE_LAYOUT);
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_INVALID_LAYOUT);

    state.layout_valid = true;
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_OK);
    assert(state.page == DAK_INSTALLER_PAGE_SOURCE);
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_UNTRUSTED_IMAGE);

    state.source_verified = true;
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_OK);
    assert(state.page == DAK_INSTALLER_PAGE_REVIEW);
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_BACKUP_REQUIRED);

    state.backup_verified = true;
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_RECOVERY_REQUIRED);
    state.recovery_ready = true;
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_CONSENT_REQUIRED);
    state.explicit_consent = true;
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_OK);
    assert(state.page == DAK_INSTALLER_PAGE_PROGRESS);

    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_BACK) ==
           DAK_INSTALLER_INVALID_ARGUMENT);
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_QUIT) ==
           DAK_INSTALLER_CANCELLED);
    assert(state.cancelled);
    assert(dak_installer_frontend_step(&state, DAK_INSTALLER_ACTION_NEXT) ==
           DAK_INSTALLER_CANCELLED);
}

int main(void) {
    test_storage_provider_and_inventory();
    test_disk_eligibility_and_invalid_sector_size();
    test_layouts_for_both_firmware_modes_and_4k_sector();
    test_alignment_overlap_and_capacity_rejection();
    test_preflight_requires_exact_target_trust_and_recovery();
    test_engine_commit_rollback_and_recovery();
    test_text_and_graphical_frontends();
    test_frontend_navigation_gates();
    (void)puts("DAK installer contracts passed");
    return 0;
}
