#include "dak/installer/dualboot.h"

#include <stdio.h>

static void draw_text(
    const dak_dualboot_canvas *canvas, int32_t x, int32_t y,
    const char *text, uint32_t color
) {
    if (canvas->draw_text != NULL && y < canvas->height - 12) {
        canvas->draw_text(canvas->context, x, y, text, color);
    }
}

static uint64_t size_bytes(const dak_dualboot_plan *plan) {
    if (plan->logical_sector_bytes != 0u &&
        plan->sector_count <= UINT64_MAX / (uint64_t)plan->logical_sector_bytes) {
        return plan->sector_count * (uint64_t)plan->logical_sector_bytes;
    }
    return UINT64_MAX;
}

void dak_dualboot_render_review(
    const dak_dualboot_plan *plan,
    const char *disk_label,
    const dak_dualboot_canvas *canvas
) {
    static const uint32_t background = UINT32_C(0xfff7f8fa);
    static const uint32_t white = UINT32_C(0xffffffff);
    static const uint32_t yellow = UINT32_C(0xffffd400);
    static const uint32_t ink = UINT32_C(0xff17191d);
    static const uint32_t muted = UINT32_C(0xff606773);
    static const uint32_t border = UINT32_C(0xffe2e5e9);
    char line[192];
    int32_t y = 164;
    size_t index;
    const uint64_t bytes = plan != NULL ? size_bytes(plan) : 0u;
    const uint64_t gib = bytes == UINT64_MAX ? 0u :
        bytes / (UINT64_C(1024) * 1024u * 1024u);

    if (plan == NULL || canvas == NULL || canvas->fill_rect == NULL ||
        canvas->draw_text == NULL || canvas->width < 480 || canvas->height < 500) {
        return;
    }

    canvas->fill_rect(canvas->context, 0, 0, canvas->width, canvas->height, background);
    canvas->fill_rect(canvas->context, 0, 0, canvas->width, 78, yellow);
    draw_text(canvas, 28, 48, "Duck OS  /  Secure installation", ink);
    draw_text(canvas, canvas->width - 158, 48, "DUAL BOOT", ink);

    draw_text(canvas, 28, 118, "Review your installation", ink);
    draw_text(canvas, 28, 145,
        "Only unallocated space is used. Existing partitions stay untouched.", muted);

    canvas->fill_rect(canvas->context, 24, 174, canvas->width - 48, 110, border);
    canvas->fill_rect(canvas->context, 26, 176, canvas->width - 52, 106, white);
    draw_text(canvas, 42, 202, "TARGET DISK", muted);
    draw_text(canvas, 42, 228, disk_label != NULL ? disk_label : plan->target_disk_id, ink);
    (void)snprintf(line, sizeof(line), "Free extent: %s  /  about %llu GiB",
        plan->selected_extent_id, (unsigned long long)gib);
    draw_text(canvas, 42, 258, line, ink);

    y = 316;
    draw_text(canvas, 28, y, "EXISTING SYSTEMS TO KEEP", muted);
    y += 26;
    for (index = 0u; index < plan->boot_menu_count && index < 4u; ++index) {
        (void)snprintf(line, sizeof(line), "  %s  —  %s",
            plan->boot_menu[index].display_name,
            plan->boot_menu[index].bootloader_path);
        draw_text(canvas, 36, y, line, ink);
        y += 22;
    }

    y += 8;
    draw_text(canvas, 28, y, "INSTALLATION PLAN", muted);
    y += 24;
    for (index = 0u; index < plan->operation_count && index < 7u; ++index) {
        (void)snprintf(line, sizeof(line), "%u. %s", (unsigned)(index + 1u),
            dak_dualboot_operation_name(plan->operations[index]));
        draw_text(canvas, 36, y, line, ink);
        y += 22;
    }

    canvas->fill_rect(canvas->context, 24, canvas->height - 88,
                      canvas->width - 48, 60, yellow);
    draw_text(canvas, 40, canvas->height - 64,
        "No whole-disk format  |  No Windows partition changes  |  Backup required", ink);
}
