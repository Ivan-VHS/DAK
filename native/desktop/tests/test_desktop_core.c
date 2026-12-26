#include "dak/desktop/desktop_core.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", \
            __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_rectangles_and_software_renderer(void)
{
    uint32_t pixels[16u * 16u];
    float depth[16u * 16u];
    dak_desktop_framebuffer fb = {pixels, 16u, 16u, 16u};
    const dak_desktop_rect clipped = {-2, -2, 4, 4};
    uint8_t glyph[4] = {0u, 255u, 128u, 255u};

    (void)memset(pixels, 0, sizeof(pixels));
    (void)memset(depth, 0x3f, sizeof(depth)); /* quiet NaN is not relied upon */
    for (size_t i = 0u; i < 16u * 16u; ++i) depth[i] = 1.0f;

    CHECK(dak_desktop_rect_valid(&clipped));
    CHECK(dak_renderer_fill_rect(&fb, clipped, UINT32_C(0xff112233)) == DAK_DESKTOP_OK);
    CHECK(pixels[0] == UINT32_C(0xff112233));
    CHECK(pixels[1] == UINT32_C(0xff112233));
    CHECK(pixels[16] == UINT32_C(0xff112233));
    CHECK(pixels[17] == UINT32_C(0xff112233));
    CHECK(pixels[2] == 0u);

    CHECK(dak_renderer_blend_rect(&fb, (dak_desktop_rect){0, 0, 1, 1},
                                  UINT32_C(0x80ff0000)) == DAK_DESKTOP_OK);
    CHECK(((pixels[0] >> 16u) & 0xffu) >= 0x7fu);
    CHECK(((pixels[0] >> 16u) & 0xffu) <= 0x80u);

    CHECK(dak_renderer_draw_line(&fb, 0, 0, 7, 7, UINT32_C(0xffffffff)) == DAK_DESKTOP_OK);
    CHECK(pixels[7u * 16u + 7u] == UINT32_C(0xffffffff));
    CHECK(dak_renderer_draw_line(&fb, -70000, 0, 0, 0, UINT32_C(0xffffffff)) ==
          DAK_DESKTOP_INVALID_ARGUMENT);

    CHECK(dak_renderer_draw_triangle(&fb,
        1.0f, 1.0f, 0.4f,
        12.0f, 1.0f, 0.4f,
        1.0f, 12.0f, 0.4f,
        UINT32_C(0xff00ff00), depth, 16u) == DAK_DESKTOP_OK);
    CHECK(pixels[2u * 16u + 2u] == UINT32_C(0xff00ff00));
    CHECK(dak_renderer_draw_triangle(&fb,
        1.0f, 1.0f, 0.9f,
        12.0f, 1.0f, 0.9f,
        1.0f, 12.0f, 0.9f,
        UINT32_C(0xffff0000), depth, 16u) == DAK_DESKTOP_OK);
    CHECK(pixels[2u * 16u + 2u] == UINT32_C(0xff00ff00));

    CHECK(dak_font_blit_glyph(&fb, 4, 4, 2u, 2u, 2u, glyph,
                              UINT32_C(0xffffffff)) == DAK_DESKTOP_OK);
    CHECK(pixels[4u * 16u + 5u] == UINT32_C(0xffffffff));
    CHECK(dak_renderer_fill_rect(&fb, (dak_desktop_rect){0, 0, 0, 1}, 0u) ==
          DAK_DESKTOP_INVALID_ARGUMENT);
    CHECK(dak_renderer_fill_rect(NULL, clipped, 0u) == DAK_DESKTOP_INVALID_ARGUMENT);
    return 1;
}

static int test_compositor_orders_surfaces_and_limits_damage(void)
{
    uint32_t pixels[4] = {0u, 0u, 0u, 0u};
    const uint32_t bottom[4] = {
        UINT32_C(0xffff0000), UINT32_C(0xffff0000),
        UINT32_C(0xffff0000), UINT32_C(0xffff0000)
    };
    const uint32_t top[4] = {
        UINT32_C(0x800000ff), UINT32_C(0x800000ff),
        UINT32_C(0x800000ff), UINT32_C(0x800000ff)
    };
    dak_desktop_framebuffer fb = {pixels, 2u, 2u, 2u};
    dak_compositor compositor;
    const dak_desktop_surface surfaces[2] = {
        {1u, 1u, {0, 0, 2, 2}, bottom, 2u, 255u, true},
        {2u, 1u, {0, 0, 2, 2}, top, 2u, 255u, true}
    };

    CHECK(dak_compositor_init(&compositor) == DAK_DESKTOP_OK);
    CHECK(dak_compositor_compose(&compositor, &fb, surfaces, 2u,
                                 (dak_desktop_rect){0, 0, 2, 2}) == DAK_DESKTOP_OK);
    CHECK(compositor.frames_composed == 1u);
    CHECK(pixels[0] != bottom[0]);
    CHECK((pixels[0] & 0xffu) > 0x70u);
    CHECK(((pixels[0] >> 16u) & 0xffu) > 0x70u);
    CHECK(dak_compositor_compose(&compositor, &fb, surfaces, 2u,
                                 (dak_desktop_rect){0, 0, 0, 2}) ==
          DAK_DESKTOP_INVALID_ARGUMENT);
    return 1;
}

static int test_window_manager_enforces_owner_and_workspace(void)
{
    dak_window_manager manager;
    uint32_t first = 0u;
    uint32_t second = 0u;
    const dak_desktop_window *window;

    CHECK(dak_window_manager_init(&manager) == DAK_DESKTOP_OK);
    CHECK(dak_window_create(&manager, 100u, 0u,
                            (dak_desktop_rect){10, 20, 400, 300}, &first) == DAK_DESKTOP_OK);
    CHECK(dak_window_create(&manager, 200u, 1u,
                            (dak_desktop_rect){0, 0, 200, 100}, &second) == DAK_DESKTOP_OK);
    CHECK(dak_window_focus(&manager, 999u, first) == DAK_DESKTOP_PERMISSION_DENIED);
    CHECK(dak_window_focus(&manager, 100u, first) == DAK_DESKTOP_OK);
    CHECK(manager.focused_id == first);
    CHECK(dak_window_move(&manager, 100u, first, 40, 50) == DAK_DESKTOP_OK);
    CHECK(dak_window_resize(&manager, 100u, first, 800u, 600u) == DAK_DESKTOP_OK);
    window = dak_window_find(&manager, first);
    CHECK(window != NULL && window->bounds.x == 40 && window->bounds.width == 800);
    CHECK(dak_window_set_state(&manager, 100u, first, DAK_WINDOW_MINIMIZED) ==
          DAK_DESKTOP_OK);
    CHECK(manager.focused_id == 0u);
    CHECK(dak_window_switch_workspace(&manager, 1u) == DAK_DESKTOP_OK);
    CHECK(manager.focused_id == second);
    CHECK(dak_window_close(&manager, 200u, second) == DAK_DESKTOP_OK);
    CHECK(dak_window_find(&manager, second) == NULL);
    CHECK(dak_window_resize(&manager, 100u, first, 0u, 100u) ==
          DAK_DESKTOP_INVALID_ARGUMENT);
    return 1;
}

typedef struct display_fake {
    uint32_t calls;
    bool fail;
} display_fake;

static dak_desktop_status fake_apply_mode(void *user_data,
                                           const dak_display_mode *mode)
{
    display_fake *fake = (display_fake *)user_data;
    if (fake == NULL || mode == NULL) return DAK_DESKTOP_INVALID_ARGUMENT;
    ++fake->calls;
    return fake->fail ? DAK_DESKTOP_UNSUPPORTED : DAK_DESKTOP_OK;
}

static int test_display_mode_update_is_transactional(void)
{
    dak_display_manager manager;
    display_fake fake = {0u, false};
    const dak_display_mode modes[2] = {
        {1920u, 1080u, 60000u, 1u},
        {1280u, 720u, 60000u, 1u}
    };

    CHECK(dak_display_manager_init(&manager, modes, 2u, 0u,
                                    fake_apply_mode, &fake) == DAK_DESKTOP_OK);
    CHECK(fake.calls == 1u);
    fake.fail = true;
    CHECK(dak_display_set_mode(&manager, 1u) == DAK_DESKTOP_UNSUPPORTED);
    CHECK(dak_display_current_mode(&manager)->width == 1920u);
    fake.fail = false;
    CHECK(dak_display_set_mode(&manager, 1u) == DAK_DESKTOP_OK);
    CHECK(dak_display_current_mode(&manager)->width == 1280u);
    CHECK(dak_display_set_mode(&manager, 99u) == DAK_DESKTOP_NOT_FOUND);
    return 1;
}

static int test_theme_and_animation_engine(void)
{
    dak_desktop_theme active = {0};
    const dak_desktop_theme theme = {
        UINT32_C(0xff000000), UINT32_C(0xff202020),
        UINT32_C(0xffffffff), UINT32_C(0xffaaaaaa),
        UINT32_C(0xffffcc00), UINT32_C(0xff555555),
        UINT32_C(0xffffaa00), UINT32_C(0xffff3333),
        UINT32_C(0xff33cc66), 0u
    };
    dak_animation_engine engine;
    uint32_t animation_id = 0u;
    const dak_animation *animation;

    CHECK(dak_theme_init(&active, &theme) == DAK_DESKTOP_OK);
    CHECK(active.generation == 1u);
    CHECK(dak_theme_apply(&active, &theme) == DAK_DESKTOP_OK);
    CHECK(active.generation == 2u);
    {
        dak_desktop_theme invalid = theme;
        invalid.text = UINT32_C(0x80ffffff);
        CHECK(dak_theme_apply(&active, &invalid) == DAK_DESKTOP_INVALID_ARGUMENT);
        CHECK(active.generation == 2u);
    }

    CHECK(dak_animation_engine_init(&engine) == DAK_DESKTOP_OK);
    CHECK(dak_animation_start(&engine, 0, 65536, 100u,
                              DAK_ANIMATION_EASE_IN_OUT, &animation_id) == DAK_DESKTOP_OK);
    CHECK(dak_animation_tick(&engine, 50u) == DAK_DESKTOP_OK);
    animation = dak_animation_find(&engine, animation_id);
    CHECK(animation != NULL && animation->current_q16 > 0 &&
          animation->current_q16 < 65536);
    CHECK(dak_animation_tick(&engine, 50u) == DAK_DESKTOP_OK);
    animation = dak_animation_find(&engine, animation_id);
    CHECK(animation != NULL && animation->complete && animation->current_q16 == 65536);
    CHECK(dak_animation_start(&engine, 0, 1, 0u,
                              DAK_ANIMATION_LINEAR, &animation_id) ==
          DAK_DESKTOP_INVALID_ARGUMENT);
    return 1;
}

static int test_notifications_and_accessibility_tree(void)
{
    dak_notification_center center;
    dak_accessibility_tree tree;
    uint64_t first_id = 0u;
    uint64_t last_id = 0u;
    uint32_t window = 0u;
    uint32_t button = 0u;
    uint32_t label = 0u;
    const dak_notification *notification;

    CHECK(dak_notification_center_init(&center) == DAK_DESKTOP_OK);
    for (uint32_t i = 0u; i < 65u; ++i) {
        char title[32];
        (void)snprintf(title, sizeof(title), "notice-%u", i);
        CHECK(dak_notification_post(&center, (uint64_t)i + 1u, 1u,
                                    title, "message", &last_id) == DAK_DESKTOP_OK);
        if (i == 0u) first_id = last_id;
    }
    CHECK(center.count == DAK_DESKTOP_MAX_NOTIFICATIONS);
    CHECK(dak_notification_peek(&center, 63u, &notification) == DAK_DESKTOP_OK);
    CHECK(notification->id != first_id);
    CHECK(dak_notification_peek(&center, 0u, &notification) == DAK_DESKTOP_OK);
    CHECK(notification->id == last_id);
    CHECK(dak_notification_dismiss(&center, last_id) == DAK_DESKTOP_OK);
    CHECK(dak_notification_dismiss(&center, last_id) == DAK_DESKTOP_NOT_FOUND);

    CHECK(dak_accessibility_init(&tree) == DAK_DESKTOP_OK);
    CHECK(dak_accessibility_add(&tree, tree.root_id, DAK_ACCESSIBLE_WINDOW,
                                "Settings", true, &window) == DAK_DESKTOP_OK);
    CHECK(dak_accessibility_add(&tree, window, DAK_ACCESSIBLE_BUTTON,
                                "Save", true, &button) == DAK_DESKTOP_OK);
    CHECK(dak_accessibility_add(&tree, button, DAK_ACCESSIBLE_TEXT,
                                "Save changes", true, &label) == DAK_DESKTOP_OK);
    CHECK(dak_accessibility_find(&tree, label) != NULL);
    CHECK(dak_accessibility_set_state(&tree, button, false, false) == DAK_DESKTOP_OK);
    CHECK(!dak_accessibility_find(&tree, button)->enabled);
    CHECK(dak_accessibility_remove(&tree, window) == DAK_DESKTOP_OK);
    CHECK(dak_accessibility_find(&tree, window) == NULL);
    CHECK(dak_accessibility_find(&tree, label) == NULL);
    CHECK(dak_accessibility_remove(&tree, tree.root_id) == DAK_DESKTOP_PERMISSION_DENIED);
    return 1;
}

static int test_settings_app_sdk_and_file_paths(void)
{
    dak_settings_store settings;
    const dak_setting *setting = NULL;
    dak_app_event_bus bus;
    dak_app_event event;
    char normalized[128];

    CHECK(dak_settings_init(&settings) == DAK_DESKTOP_OK);
    CHECK(dak_settings_set(&settings, "mora.theme", DAK_SETTING_STRING, "noir-yellow") ==
          DAK_DESKTOP_OK);
    CHECK(dak_settings_get(&settings, "mora.theme", &setting) == DAK_DESKTOP_OK);
    CHECK(strcmp(setting->value, "noir-yellow") == 0);
    CHECK(dak_settings_set(&settings, "window.animations", DAK_SETTING_BOOLEAN, "yes") ==
          DAK_DESKTOP_INVALID_ARGUMENT);
    CHECK(dak_settings_set(&settings, "mora.scale", DAK_SETTING_INTEGER, "125") ==
          DAK_DESKTOP_OK);
    CHECK(dak_settings_remove(&settings, "mora.scale") == DAK_DESKTOP_OK);
    CHECK(dak_settings_get(&settings, "mora.scale", &setting) == DAK_DESKTOP_NOT_FOUND);

    CHECK(dak_app_event_bus_init(&bus) == DAK_DESKTOP_OK);
    CHECK(dak_app_event_send(&bus, 10u, 20u, 4u, 99) == DAK_DESKTOP_OK);
    CHECK(dak_app_event_receive(&bus, 30u, &event) == DAK_DESKTOP_QUEUE_EMPTY);
    CHECK(dak_app_event_receive(&bus, 20u, &event) == DAK_DESKTOP_OK);
    CHECK(event.source_process == 10u && event.value == 99);
    CHECK(dak_app_event_receive(&bus, 20u, &event) == DAK_DESKTOP_QUEUE_EMPTY);

    CHECK(dak_file_manager_normalize_path("/apps//mora/./theme.json",
                                           normalized, sizeof(normalized)) == DAK_DESKTOP_OK);
    CHECK(strcmp(normalized, "/apps/mora/theme.json") == 0);
    CHECK(dak_file_manager_normalize_path("/apps/../etc/passwd",
                                           normalized, sizeof(normalized)) ==
          DAK_DESKTOP_PERMISSION_DENIED);
    CHECK(dak_file_manager_normalize_path("C:\\Windows",
                                           normalized, sizeof(normalized)) ==
          DAK_DESKTOP_INVALID_ARGUMENT);
    return 1;
}

int main(void)
{
    if (!test_rectangles_and_software_renderer() ||
        !test_compositor_orders_surfaces_and_limits_damage() ||
        !test_window_manager_enforces_owner_and_workspace() ||
        !test_display_mode_update_is_transactional() ||
        !test_theme_and_animation_engine() ||
        !test_notifications_and_accessibility_tree() ||
        !test_settings_app_sdk_and_file_paths()) {
        return 1;
    }
    (void)puts("Duck native desktop core tests passed");
    return 0;
}
