#ifndef DAK_DESKTOP_CORE_H
#define DAK_DESKTOP_CORE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DESKTOP_CORE_ABI 1u
#define DAK_DESKTOP_MAX_WINDOWS 64u
#define DAK_DESKTOP_MAX_DISPLAY_MODES 32u
#define DAK_DESKTOP_MAX_NOTIFICATIONS 64u
#define DAK_DESKTOP_MAX_ACCESSIBLE_NODES 256u
#define DAK_DESKTOP_MAX_ANIMATIONS 64u
#define DAK_DESKTOP_MAX_SETTINGS 128u
#define DAK_DESKTOP_MAX_EVENTS 128u
#define DAK_DESKTOP_KEY_BYTES 48u
#define DAK_DESKTOP_VALUE_BYTES 192u
#define DAK_DESKTOP_LABEL_BYTES 96u
#define DAK_DESKTOP_MAX_SURFACES 64u
#define DAK_DESKTOP_MAX_DIMENSION 8192u
#define DAK_DESKTOP_MAX_TEXT_GLYPHS 4096u

typedef enum dak_desktop_status {
    DAK_DESKTOP_OK = 0,
    DAK_DESKTOP_INVALID_ARGUMENT = 1,
    DAK_DESKTOP_INVALID_STATE = 2,
    DAK_DESKTOP_CAPACITY = 3,
    DAK_DESKTOP_NOT_FOUND = 4,
    DAK_DESKTOP_PERMISSION_DENIED = 5,
    DAK_DESKTOP_UNSUPPORTED = 6,
    DAK_DESKTOP_OVERFLOW = 7,
    DAK_DESKTOP_QUEUE_FULL = 8,
    DAK_DESKTOP_QUEUE_EMPTY = 9,
    DAK_DESKTOP_STALE_HANDLE = 10
} dak_desktop_status;

typedef struct dak_desktop_rect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} dak_desktop_rect;

typedef struct dak_desktop_framebuffer {
    uint32_t *pixels; /* 0xAARRGGBB */
    uint32_t width;
    uint32_t height;
    uint32_t stride_pixels;
} dak_desktop_framebuffer;

bool dak_desktop_rect_valid(const dak_desktop_rect *rect);
bool dak_desktop_rect_intersect(const dak_desktop_rect *a,
                                const dak_desktop_rect *b,
                                dak_desktop_rect *out);
dak_desktop_status dak_renderer_fill_rect(dak_desktop_framebuffer *target,
                                           dak_desktop_rect rect,
                                           uint32_t argb);
dak_desktop_status dak_renderer_blend_rect(dak_desktop_framebuffer *target,
                                            dak_desktop_rect rect,
                                            uint32_t argb);
dak_desktop_status dak_renderer_draw_line(dak_desktop_framebuffer *target,
                                           int32_t x0, int32_t y0,
                                           int32_t x1, int32_t y1,
                                           uint32_t argb);
dak_desktop_status dak_renderer_draw_triangle(dak_desktop_framebuffer *target,
                                               float x0, float y0, float z0,
                                               float x1, float y1, float z1,
                                               float x2, float y2, float z2,
                                               uint32_t argb,
                                               float *depth,
                                               uint32_t depth_stride);
dak_desktop_status dak_font_blit_glyph(dak_desktop_framebuffer *target,
                                        int32_t x, int32_t y,
                                        uint32_t width, uint32_t height,
                                        uint32_t glyph_stride,
                                        const uint8_t *coverage,
                                        uint32_t foreground_argb);

/* Surfaces are caller-owned; compose order is bottom-to-top and no ownership changes. */
typedef struct dak_desktop_surface {
    uint32_t surface_id;
    uint32_t generation;
    dak_desktop_rect bounds;
    const uint32_t *pixels;
    uint32_t stride_pixels;
    uint8_t opacity;
    bool visible;
} dak_desktop_surface;

typedef struct dak_compositor {
    uint32_t abi_version;
    uint32_t generation;
    dak_desktop_rect damage;
    uint64_t frames_composed;
    bool initialized;
} dak_compositor;

dak_desktop_status dak_compositor_init(dak_compositor *compositor);
dak_desktop_status dak_compositor_compose(dak_compositor *compositor,
                                           dak_desktop_framebuffer *target,
                                           const dak_desktop_surface *surfaces,
                                           size_t surface_count,
                                           dak_desktop_rect damage);

/* Window Manager: caller identity is checked for every mutating operation. */
typedef enum dak_window_state {
    DAK_WINDOW_NORMAL = 0,
    DAK_WINDOW_MINIMIZED = 1,
    DAK_WINDOW_MAXIMIZED = 2
} dak_window_state;

typedef struct dak_desktop_window {
    uint32_t id;
    uint32_t generation;
    uint32_t owner_process;
    uint32_t workspace;
    uint32_t z_order;
    dak_desktop_rect bounds;
    dak_window_state state;
    bool alive;
    bool focused;
} dak_desktop_window;

typedef struct dak_window_manager {
    dak_desktop_window windows[DAK_DESKTOP_MAX_WINDOWS];
    uint32_t next_id;
    uint32_t next_generation;
    uint32_t focused_id;
    uint32_t active_workspace;
    bool initialized;
} dak_window_manager;

dak_desktop_status dak_window_manager_init(dak_window_manager *manager);
dak_desktop_status dak_window_create(dak_window_manager *manager,
                                      uint32_t owner_process,
                                      uint32_t workspace,
                                      dak_desktop_rect bounds,
                                      uint32_t *window_id);
dak_desktop_status dak_window_focus(dak_window_manager *manager,
                                     uint32_t caller_process,
                                     uint32_t window_id);
dak_desktop_status dak_window_move(dak_window_manager *manager,
                                    uint32_t caller_process,
                                    uint32_t window_id,
                                    int32_t x, int32_t y);
dak_desktop_status dak_window_resize(dak_window_manager *manager,
                                      uint32_t caller_process,
                                      uint32_t window_id,
                                      uint32_t width, uint32_t height);
dak_desktop_status dak_window_set_state(dak_window_manager *manager,
                                         uint32_t caller_process,
                                         uint32_t window_id,
                                         dak_window_state state);
dak_desktop_status dak_window_close(dak_window_manager *manager,
                                     uint32_t caller_process,
                                     uint32_t window_id);
dak_desktop_status dak_window_switch_workspace(dak_window_manager *manager,
                                                uint32_t workspace);
const dak_desktop_window *dak_window_find(const dak_window_manager *manager,
                                           uint32_t window_id);

/* Display manager performs mode changes through an explicit platform callback. */
typedef struct dak_display_mode {
    uint32_t width;
    uint32_t height;
    uint32_t refresh_millihz;
    uint32_t format;
} dak_display_mode;

typedef dak_desktop_status (*dak_display_apply_mode_fn)(
    void *user_data, const dak_display_mode *mode);

typedef struct dak_display_manager {
    dak_display_mode modes[DAK_DESKTOP_MAX_DISPLAY_MODES];
    uint32_t mode_count;
    uint32_t active_mode;
    uint32_t generation;
    dak_display_apply_mode_fn apply_mode;
    void *user_data;
    bool initialized;
} dak_display_manager;

dak_desktop_status dak_display_manager_init(dak_display_manager *manager,
                                              const dak_display_mode *modes,
                                              uint32_t mode_count,
                                              uint32_t initial_mode,
                                              dak_display_apply_mode_fn apply_mode,
                                              void *user_data);
dak_desktop_status dak_display_set_mode(dak_display_manager *manager,
                                          uint32_t mode_index);
const dak_display_mode *dak_display_current_mode(const dak_display_manager *manager);

/* Single canonical semantic theme; consumers map tokens to native widgets. */
typedef struct dak_desktop_theme {
    uint32_t background;
    uint32_t surface;
    uint32_t text;
    uint32_t muted_text;
    uint32_t accent;
    uint32_t border;
    uint32_t warning;
    uint32_t error;
    uint32_t success;
    uint32_t generation;
} dak_desktop_theme;

dak_desktop_status dak_theme_validate(const dak_desktop_theme *theme);
dak_desktop_status dak_theme_init(dak_desktop_theme *active,\n                                    const dak_desktop_theme *initial);
dak_desktop_status dak_theme_apply(dak_desktop_theme *active,
                                    const dak_desktop_theme *candidate);

/* Deterministic Q16.16 animation values; tick is monotonic and allocation-free. */
typedef enum dak_animation_easing {
    DAK_ANIMATION_LINEAR = 0,
    DAK_ANIMATION_EASE_IN = 1,
    DAK_ANIMATION_EASE_OUT = 2,
    DAK_ANIMATION_EASE_IN_OUT = 3
} dak_animation_easing;

typedef struct dak_animation {
    uint32_t id;
    uint32_t generation;
    int32_t from_q16;
    int32_t to_q16;
    int32_t current_q16;
    uint32_t duration_ms;
    uint32_t elapsed_ms;
    dak_animation_easing easing;
    bool active;
    bool complete;
} dak_animation;

typedef struct dak_animation_engine {
    dak_animation animations[DAK_DESKTOP_MAX_ANIMATIONS];
    uint32_t next_id;
    uint32_t generation;
    bool initialized;
} dak_animation_engine;

dak_desktop_status dak_animation_engine_init(dak_animation_engine *engine);
dak_desktop_status dak_animation_start(dak_animation_engine *engine,
                                        int32_t from_q16, int32_t to_q16,
                                        uint32_t duration_ms,
                                        dak_animation_easing easing,
                                        uint32_t *animation_id);
dak_desktop_status dak_animation_tick(dak_animation_engine *engine,
                                       uint32_t delta_ms);
const dak_animation *dak_animation_find(const dak_animation_engine *engine,
                                         uint32_t animation_id);

/* Notification centre: fixed-size ring, IDs are monotonic and never reused. */
typedef struct dak_notification {
    uint64_t id;
    uint64_t timestamp_ms;
    uint32_t severity;
    char title[DAK_DESKTOP_LABEL_BYTES];
    char body[DAK_DESKTOP_VALUE_BYTES];
    bool occupied;
} dak_notification;

typedef struct dak_notification_center {
    dak_notification entries[DAK_DESKTOP_MAX_NOTIFICATIONS];
    uint32_t head;
    uint32_t count;
    uint64_t next_id;
    bool initialized;
} dak_notification_center;

dak_desktop_status dak_notification_center_init(dak_notification_center *center);
dak_desktop_status dak_notification_post(dak_notification_center *center,
                                          uint64_t timestamp_ms,
                                          uint32_t severity,
                                          const char *title,
                                          const char *body,
                                          uint64_t *notification_id);
dak_desktop_status dak_notification_peek(const dak_notification_center *center,
                                          uint32_t newest_offset,
                                          const dak_notification **notification);
dak_desktop_status dak_notification_dismiss(dak_notification_center *center,
                                             uint64_t notification_id);

/* Accessibility tree is a bounded semantic mirror, not a visual-only widget list. */
typedef enum dak_accessible_role {
    DAK_ACCESSIBLE_WINDOW = 1,
    DAK_ACCESSIBLE_GROUP = 2,
    DAK_ACCESSIBLE_BUTTON = 3,
    DAK_ACCESSIBLE_TEXT = 4,
    DAK_ACCESSIBLE_TEXT_INPUT = 5,
    DAK_ACCESSIBLE_CHECKBOX = 6,
    DAK_ACCESSIBLE_LIST = 7,
    DAK_ACCESSIBLE_LIST_ITEM = 8,
    DAK_ACCESSIBLE_MENU = 9,
    DAK_ACCESSIBLE_MENU_ITEM = 10,
    DAK_ACCESSIBLE_DIALOG = 11,
    DAK_ACCESSIBLE_SLIDER = 12
} dak_accessible_role;

typedef struct dak_accessible_node {
    uint32_t id;
    uint32_t parent_id;
    uint32_t child_count;
    uint32_t first_child_id;
    uint32_t next_sibling_id;
    dak_accessible_role role;
    char label[DAK_DESKTOP_LABEL_BYTES];
    bool enabled;
    bool selected;
    bool alive;
} dak_accessible_node;

typedef struct dak_accessibility_tree {
    dak_accessible_node nodes[DAK_DESKTOP_MAX_ACCESSIBLE_NODES];
    uint32_t next_id;
    uint32_t root_id;
    bool initialized;
} dak_accessibility_tree;

dak_desktop_status dak_accessibility_init(dak_accessibility_tree *tree);
dak_desktop_status dak_accessibility_add(dak_accessibility_tree *tree,
                                          uint32_t parent_id,
                                          dak_accessible_role role,
                                          const char *label,
                                          bool enabled,
                                          uint32_t *node_id);
dak_desktop_status dak_accessibility_set_state(dak_accessibility_tree *tree,
                                                uint32_t node_id,
                                                bool enabled,
                                                bool selected);
const dak_accessible_node *dak_accessibility_find(
    const dak_accessibility_tree *tree, uint32_t node_id);
dak_desktop_status dak_accessibility_remove(dak_accessibility_tree *tree,
                                             uint32_t node_id);

/* Settings centre: bounded typed key/value store; caller owns persistence. */
typedef enum dak_setting_type {
    DAK_SETTING_STRING = 1,
    DAK_SETTING_INTEGER = 2,
    DAK_SETTING_BOOLEAN = 3
} dak_setting_type;

typedef struct dak_setting {
    char key[DAK_DESKTOP_KEY_BYTES];
    char value[DAK_DESKTOP_VALUE_BYTES];
    dak_setting_type type;
    bool occupied;
} dak_setting;

typedef struct dak_settings_store {
    dak_setting entries[DAK_DESKTOP_MAX_SETTINGS];
    uint32_t count;
    uint32_t generation;
    bool initialized;
} dak_settings_store;

dak_desktop_status dak_settings_init(dak_settings_store *store);
dak_desktop_status dak_settings_set(dak_settings_store *store,
                                     const char *key,
                                     dak_setting_type type,
                                     const char *value);
dak_desktop_status dak_settings_get(const dak_settings_store *store,
                                     const char *key,
                                     const dak_setting **setting);
dak_desktop_status dak_settings_remove(dak_settings_store *store,
                                        const char *key);

/* App SDK event bus; per-process access is explicit and bounded. */
typedef struct dak_app_event {
    uint64_t sequence;
    uint32_t source_process;
    uint32_t destination_process;
    uint32_t type;
    int64_t value;
} dak_app_event;

typedef struct dak_app_event_bus {
    dak_app_event events[DAK_DESKTOP_MAX_EVENTS];
    uint32_t head;
    uint32_t count;
    uint64_t next_sequence;
    bool initialized;
} dak_app_event_bus;

dak_desktop_status dak_app_event_bus_init(dak_app_event_bus *bus);
dak_desktop_status dak_app_event_send(dak_app_event_bus *bus,
                                       uint32_t caller_process,
                                       uint32_t destination_process,
                                       uint32_t event_type,
                                       int64_t value);
dak_desktop_status dak_app_event_receive(dak_app_event_bus *bus,
                                          uint32_t caller_process,
                                          dak_app_event *event);

/* File Manager boundary: canonicalize paths before dispatching to a VFS provider. */
dak_desktop_status dak_file_manager_normalize_path(const char *input,
                                                    char *output,
                                                    size_t output_capacity);

/* The compositor, window manager and apps can all use this one status map. */
const char *dak_desktop_status_name(dak_desktop_status status);

#ifdef __cplusplus
}
#endif

#endif
