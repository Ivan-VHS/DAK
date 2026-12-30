#include "dak/desktop/cursor_provider.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_theme_catalog_and_sizes(void)
{
    dak_cursor_settings settings;
    dak_cursor_provider_defaults(&settings);
    assert(dak_cursor_provider_validate(&settings) == DAK_CURSOR_PROVIDER_OK);
    assert(strcmp(settings.theme_id, "nexus") == 0);
    assert(settings.size_px == 24U);
    for (size_t index = 0U; index < DAK_CURSOR_THEME_COUNT; ++index) {
        const char *id = dak_cursor_provider_theme_id(index);
        assert(id != NULL);
        assert(dak_cursor_provider_theme_directory(id) != NULL);
    }
    assert(dak_cursor_provider_theme_id(DAK_CURSOR_THEME_COUNT) == NULL);
    assert(dak_cursor_provider_theme_directory("nexus/../evil") == NULL);
    assert(strcmp(dak_cursor_provider_theme_directory("dak-gold"), "DAK-Gold") == 0);
    settings.size_px = 15U;
    assert(dak_cursor_provider_validate(&settings) == DAK_CURSOR_PROVIDER_INVALID_SIZE);
    settings.size_px = 65U;
    assert(dak_cursor_provider_validate(&settings) == DAK_CURSOR_PROVIDER_INVALID_SIZE);
}

static void test_roles_and_wayland_shapes(void)
{
    assert(strcmp(dak_cursor_provider_role_id(DAK_CURSOR_ARROW), "arrow") == 0);
    assert(strcmp(dak_cursor_provider_xcursor_name(DAK_CURSOR_ARROW), "left_ptr") == 0);
    assert(dak_cursor_provider_role_from_wayland_shape("default") == DAK_CURSOR_ARROW);
    assert(dak_cursor_provider_role_from_wayland_shape("pointer") == DAK_CURSOR_LINK);
    assert(dak_cursor_provider_role_from_wayland_shape("text") == DAK_CURSOR_TEXT);
    assert(dak_cursor_provider_role_from_wayland_shape("wait") == DAK_CURSOR_BUSY);
    assert(dak_cursor_provider_role_from_wayland_shape("ew-resize") == DAK_CURSOR_RESIZE_HORIZONTAL);
    assert(dak_cursor_provider_role_from_wayland_shape("ns-resize") == DAK_CURSOR_RESIZE_VERTICAL);
    assert(dak_cursor_provider_role_from_wayland_shape("nwse-resize") == DAK_CURSOR_RESIZE_DIAGONAL);
    assert(dak_cursor_provider_role_from_wayland_shape("not-allowed") == DAK_CURSOR_FORBIDDEN);
    assert(dak_cursor_provider_role_from_wayland_shape("progress") == DAK_CURSOR_PROGRESS);
    assert(dak_cursor_provider_role_from_wayland_shape("made-up") == -1);
    assert(dak_cursor_provider_role_id(DAK_CURSOR_ROLE_COUNT) == NULL);
}

static void test_config_round_trip_and_rejection(void)
{
    static const char path[] = "dak-cursor-provider-test.conf";
    dak_cursor_settings source;
    dak_cursor_settings loaded;
    dak_cursor_provider_defaults(&source);
    (void)strcpy(source.theme_id, "ukraine");
    source.size_px = 48U;
    assert(dak_cursor_provider_write(path, &source) == DAK_CURSOR_PROVIDER_OK);
    dak_cursor_provider_defaults(&loaded);
    assert(dak_cursor_provider_read(path, &loaded) == DAK_CURSOR_PROVIDER_OK);
    assert(strcmp(loaded.theme_id, "ukraine") == 0);
    assert(loaded.size_px == 48U);
    (void)remove(path);

    FILE *file = fopen(path, "w");
    assert(file != NULL);
    (void)fputs("theme=../../outside\nsize=24\n", file);
    (void)fclose(file);
    assert(dak_cursor_provider_read(path, &loaded) == DAK_CURSOR_PROVIDER_INVALID_THEME);
    (void)remove(path);

    file = fopen(path, "w");
    assert(file != NULL);
    (void)fputs("theme=nexus\nsize=24\nunknown=yes\n", file);
    (void)fclose(file);
    assert(dak_cursor_provider_read(path, &loaded) == DAK_CURSOR_PROVIDER_INVALID_CONFIG);
    (void)remove(path);
}

int main(void)
{
    test_theme_catalog_and_sizes();
    test_roles_and_wayland_shapes();
    test_config_round_trip_and_rejection();
    puts("DAK cursor provider tests passed");
    return 0;
}
