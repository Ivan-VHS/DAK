#include "desktop_palette.h"

#include <assert.h>
#include <stddef.h>
#include <string.h>

static int is_hex_color(const char *value)
{
    size_t index;
    if (value == NULL || value[0] != '#' || strlen(value) != 7u) return 0;
    for (index = 1u; index < 7u; ++index) {
        const char ch = value[index];
        if (!((ch >= '0' && ch <= '9') ||
              (ch >= 'A' && ch <= 'F') ||
              (ch >= 'a' && ch <= 'f'))) return 0;
    }
    return 1;
}

int main(void)
{
    const dak_desktop_palette *palette = dak_desktop_default_palette();
    assert(palette != NULL);
    assert(is_hex_color(palette->window_background));
    assert(is_hex_color(palette->panel_background));
    assert(is_hex_color(palette->raised_background));
    assert(is_hex_color(palette->foreground));
    assert(is_hex_color(palette->muted_foreground));
    assert(is_hex_color(palette->border));
    assert(is_hex_color(palette->accent));
    assert(is_hex_color(palette->accent_hover));
    assert(is_hex_color(palette->accent_foreground));
    assert(is_hex_color(palette->danger));
    assert(is_hex_color(palette->selection));
    assert(strcmp(palette->accent, palette->danger) != 0);
    return 0;
}
