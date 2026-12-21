#include "dak/installer/installer.h"

#include <stdio.h>
#include <string.h>

static void terminal_write(void *context, const char *line) {
    FILE *stream = context != NULL ? (FILE *)context : stdout;
    (void)fprintf(stream, "%s\n", line);
}

int main(int argc, char **argv) {
    const dak_installer_text_sink sink = {stdout, terminal_write};
    const dak_installer_view_model model = {
        DAK_INSTALLER_PAGE_WELCOME,
        DAK_INSTALLER_FIRMWARE_UEFI,
        DAK_INSTALLER_PHASE_IDLE,
        0u,
        NULL,
        NULL,
        "Preview only: connect a qualified storage provider and privileged backend before installation.",
        0u,
        false,
        false,
        false,
        true
    };

    if (argc > 1 && strcmp(argv[1], "--version") == 0) {
        (void)puts("DAK Installer 1.0.0");
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--help") == 0) {
        (void)puts("Usage: dak-installer-tui [--help|--version]");
        return 0;
    }

    dak_installer_render_text(&model, &sink);
    return 0;
}
