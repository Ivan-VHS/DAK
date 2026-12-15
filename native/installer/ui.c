#include "dak/installer/installer.h"

#include <stdio.h>

static const char *safe_text(const char *value, const char *fallback) {
    return value != NULL && value[0] != '\0' ? value : fallback;
}

void dak_installer_render_text(
    const dak_installer_view_model *model,
    const dak_installer_text_sink *sink
) {
    char line[192];

    if (model == NULL || sink == NULL || sink->write_line == NULL) {
        return;
    }

    sink->write_line(sink->context, "DAK INSTALLER");
    sink->write_line(sink->context,
        "One installation engine serves text and graphical interfaces.");
    sink->write_line(sink->context, "------------------------------------------------------");

    (void)snprintf(line, sizeof(line), "Page: %u", (unsigned)model->page);
    sink->write_line(sink->context, line);
    (void)snprintf(line, sizeof(line), "Firmware: %s",
        model->firmware == DAK_INSTALLER_FIRMWARE_UEFI ? "UEFI" :
        model->firmware == DAK_INSTALLER_FIRMWARE_BIOS ? "Legacy BIOS" : "Unknown");
    sink->write_line(sink->context, line);
    (void)snprintf(line, sizeof(line), "Detected disks: %zu", model->disk_count);
    sink->write_line(sink->context, line);
    (void)snprintf(line, sizeof(line), "Target: %s",
        safe_text(model->selected_disk_id, "not selected"));
    sink->write_line(sink->context, line);
    (void)snprintf(line, sizeof(line), "Image: %s",
        safe_text(model->image_label, "not selected"));
    sink->write_line(sink->context, line);
    (void)snprintf(line, sizeof(line), "Phase: %s",
        dak_installer_phase_name(model->phase));
    sink->write_line(sink->context, line);
    (void)snprintf(line, sizeof(line), "Progress: %u%%",
        model->progress_percent > 100u ? 100u : model->progress_percent);
    sink->write_line(sink->context, line);

    if (!model->storage_provider_connected) {
        sink->write_line(sink->context,
            "STORAGE: provider not connected; no disks can be selected.");
    }
    if (!model->source_verified) {
        sink->write_line(sink->context,
            "IMAGE: trusted signature verification has not completed.");
    }
    if (!model->recovery_ready) {
        sink->write_line(sink->context,
            "RECOVERY: verified backup destination and recovery path required.");
    }
    if (model->destructive_confirmation_required) {
        sink->write_line(sink->context,
            "SAFETY: type the exact stable disk ID before any destructive action.");
    }
    sink->write_line(sink->context,
        safe_text(model->status_message,
                  "Preview only. No physical-disk writer is connected."));
}

void dak_installer_render_graphical(
    const dak_installer_view_model *model,
    const dak_installer_canvas *canvas
) {
    char line[192];
    const int32_t margin = 24;
    int32_t content_width;
    int32_t bar_width;
    unsigned progress;

    if (model == NULL || canvas == NULL || canvas->fill_rect == NULL ||
        canvas->draw_text == NULL || canvas->width < 320 ||
        canvas->height < 240) {
        return;
    }

    content_width = canvas->width - margin * 2;
    canvas->fill_rect(canvas->context, 0, 0, canvas->width, canvas->height,
                      UINT32_C(0xff080808));
    canvas->fill_rect(canvas->context, 0, 0, canvas->width, 72,
                      UINT32_C(0xffffd400));
    canvas->draw_text(canvas->context, margin, 44, "DAK INSTALLER",
                      UINT32_C(0xff080808));
    canvas->draw_text(canvas->context, margin, 112,
                      "Install DAK on a selected storage device",
                      UINT32_C(0xffffffff));

    (void)snprintf(line, sizeof(line), "Firmware: %s",
        model->firmware == DAK_INSTALLER_FIRMWARE_UEFI ? "UEFI" :
        model->firmware == DAK_INSTALLER_FIRMWARE_BIOS ? "Legacy BIOS" : "Unknown");
    canvas->draw_text(canvas->context, margin, 154, line, UINT32_C(0xffdddddd));

    (void)snprintf(line, sizeof(line), "Detected disks: %zu", model->disk_count);
    canvas->draw_text(canvas->context, margin, 188, line, UINT32_C(0xffdddddd));

    (void)snprintf(line, sizeof(line), "Target: %s",
        safe_text(model->selected_disk_id, "not selected"));
    canvas->draw_text(canvas->context, margin, 222, line, UINT32_C(0xffffffff));

    (void)snprintf(line, sizeof(line), "Image: %s",
        safe_text(model->image_label, "not selected"));
    canvas->draw_text(canvas->context, margin, 256, line, UINT32_C(0xffdddddd));

    canvas->fill_rect(canvas->context, margin, 288, content_width, 12,
                      UINT32_C(0xff333333));
    progress = model->progress_percent > 100u ? 100u : model->progress_percent;
    bar_width = (int32_t)(((int64_t)content_width * (int64_t)progress) / 100);
    if (bar_width > 0) {
        canvas->fill_rect(canvas->context, margin, 288, bar_width, 12,
                          UINT32_C(0xffffd400));
    }

    if (!model->storage_provider_connected) {
        canvas->fill_rect(canvas->context, margin, 320, content_width, 48,
                          UINT32_C(0xff332900));
        canvas->draw_text(canvas->context, margin + 12, 350,
            "Storage backend unavailable — preview only.",
            UINT32_C(0xffffd400));
    } else {
        canvas->draw_text(canvas->context, margin, 350,
            "Storage discovery provider connected.",
            UINT32_C(0xffdddddd));
    }

    canvas->draw_text(canvas->context, margin, 404,
        safe_text(model->status_message,
                  "No physical-disk writes are enabled in this build."),
        UINT32_C(0xffdddddd));
}
