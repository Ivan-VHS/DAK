#define _GNU_SOURCE

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <wayland-server-core.h>
#include <wayland-server.h>
#include <wlr/backend.h>
#include <wlr/render/allocator.h>
#include <wlr/render/wlr_renderer.h>
#include <wlr/types/wlr_compositor.h>
#include <wlr/types/wlr_cursor.h>
#include <wlr/types/wlr_cursor_shape_v1.h>
#include <wlr/types/wlr_input_device.h>
#include <wlr/types/wlr_output.h>
#include <wlr/types/wlr_output_layout.h>
#include <wlr/types/wlr_pointer.h>
#include <wlr/types/wlr_scene.h>
#include <wlr/types/wlr_seat.h>
#include <wlr/types/wlr_xcursor_manager.h>
#include <wlr/types/wlr_xdg_shell.h>
#include <wlr/util/log.h>

#include "dak/desktop/cursor_provider.h"

struct duckos_server;

#define DAK_MORA_MAX_WINDOWS 64u
#define DAK_MORA_REQUEST_CAP 128u

struct duckos_window {
    struct wl_list link;
    struct wlr_xdg_surface *surface;
    struct wlr_scene_node *node;
    struct wl_listener map;
    struct wl_listener unmap;
    struct wl_listener destroy;
    bool mapped;
};

struct duckos_output {
    struct duckos_server *server;
    struct wlr_output *wlr_output;
    struct wlr_output_layout_output *layout_output;
    struct wlr_scene_output *scene_output;
    struct wl_listener frame;
    struct wl_listener destroy;
    struct wl_list link;
};

struct duckos_server {
    struct wl_display *display;
    struct wl_event_loop *event_loop;
    struct wlr_backend *backend;
    struct wlr_renderer *renderer;
    struct wlr_allocator *allocator;
    struct wlr_scene *scene;
    struct wlr_scene_output_layout *scene_layout;
    struct wlr_output_layout *output_layout;
    struct wlr_xdg_shell *xdg_shell;
    struct wlr_cursor *cursor;
    struct wlr_xcursor_manager *cursor_manager;
    struct wlr_seat *seat;
    struct wlr_cursor_shape_manager_v1 *cursor_shape_manager;
    struct wl_event_source *reload_signal;
    struct wl_listener new_output;
    struct wl_listener new_xdg_surface;
    struct wl_listener new_input;
    struct wl_listener cursor_motion;
    struct wl_listener cursor_motion_absolute;
    struct wl_listener cursor_button;
    struct wl_listener cursor_axis;
    struct wl_listener cursor_frame;
    struct wl_listener request_set_cursor;
    struct wl_listener request_set_shape;
    bool seat_listeners_attached;
    struct wl_list outputs;
    dak_cursor_settings cursor_settings;
    char cursor_config_path[PATH_MAX];
    char cursor_pid_path[PATH_MAX];
    char current_cursor_name[64];
    bool client_cursor_surface;
};

static void output_frame(struct wl_listener *listener, void *data)
{
    (void)data;
    struct duckos_output *output = wl_container_of(listener, output, frame);

    if (!wlr_scene_output_commit(output->scene_output, NULL)) {
        wlr_log(WLR_ERROR, "failed to commit output frame");
        return;
    }

    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) == 0) {
        wlr_scene_output_send_frame_done(output->scene_output, &now);
    }
}

static void output_destroy(struct wl_listener *listener, void *data)
{
    (void)data;
    struct duckos_output *output = wl_container_of(listener, output, destroy);
    struct duckos_server *server = output->server;

    wl_list_remove(&output->frame.link);
    wl_list_remove(&output->destroy.link);
    wl_list_remove(&output->link);
    if (output->scene_output != NULL) {
        wlr_scene_output_destroy(output->scene_output);
    }
    if (output->layout_output != NULL) {
        wlr_output_layout_remove(server->output_layout, output->wlr_output);
    }
    free(output);
}

static void apply_named_cursor(struct duckos_server *server, dak_cursor_role role)
{
    const char *name = dak_cursor_provider_xcursor_name(role);
    if (name == NULL || server->cursor == NULL || server->cursor_manager == NULL) return;

    (void)snprintf(server->current_cursor_name, sizeof(server->current_cursor_name),
                   "%s", name);
    wlr_cursor_set_xcursor(server->cursor, server->cursor_manager, name);
    server->client_cursor_surface = false;
}

static bool replace_cursor_manager(struct duckos_server *server,
                                   const dak_cursor_settings *settings)
{
    const char *theme = dak_cursor_provider_theme_directory(settings->theme_id);
    struct wlr_xcursor_manager *next;
    struct duckos_output *output;

    if (theme == NULL) return false;
    next = wlr_xcursor_manager_create(theme, (uint32_t)settings->size_px);
    if (next == NULL) return false;

    if (!wlr_xcursor_manager_load(next, 1.0f)) {
        wlr_xcursor_manager_destroy(next);
        return false;
    }
    wl_list_for_each(output, &server->outputs, link) {
        if (output->wlr_output != NULL &&
            !wlr_xcursor_manager_load(next, output->wlr_output->scale)) {
            wlr_xcursor_manager_destroy(next);
            return false;
        }
    }

    struct wlr_xcursor_manager *previous = server->cursor_manager;
    server->cursor_manager = next;
    server->cursor_settings = *settings;
    if (!server->client_cursor_surface) {
        dak_cursor_role active_role = DAK_CURSOR_ARROW;
        for (unsigned int role = 0U; role < (unsigned int)DAK_CURSOR_ROLE_COUNT; ++role) {
            const char *candidate = dak_cursor_provider_xcursor_name((dak_cursor_role)role);
            if (candidate != NULL &&
                strcmp(candidate, server->current_cursor_name) == 0) {
                active_role = (dak_cursor_role)role;
                break;
            }
        }
        apply_named_cursor(server, active_role);
    }
    if (previous != NULL) wlr_xcursor_manager_destroy(previous);

    wlr_log(WLR_INFO, "DAK cursor theme active: %s (%u px)",
            theme, (unsigned int)settings->size_px);
    return true;
}

static void reload_cursor_settings(struct duckos_server *server)
{
    dak_cursor_settings next;
    dak_cursor_provider_status status;

    dak_cursor_provider_defaults(&next);
    status = dak_cursor_provider_read(server->cursor_config_path, &next);
    if (status == DAK_CURSOR_PROVIDER_IO_ERROR &&
        strcmp(server->cursor_config_path, "/etc/dak/cursor.conf") != 0) {
        status = dak_cursor_provider_read("/etc/dak/cursor.conf", &next);
    }
    if (status == DAK_CURSOR_PROVIDER_IO_ERROR) {
        dak_cursor_provider_defaults(&next);
    } else if (status != DAK_CURSOR_PROVIDER_OK) {
        wlr_log(WLR_ERROR, "cursor settings rejected: %s",
                dak_cursor_provider_status_name(status));
        return;
    }

    if (dak_cursor_provider_validate(&next) != DAK_CURSOR_PROVIDER_OK) return;
    if (memcmp(&next, &server->cursor_settings, sizeof(next)) == 0) return;
    if (!replace_cursor_manager(server, &next)) {
        wlr_log(WLR_ERROR, "could not load DAK cursor theme %s", next.theme_id);
    }
}

static int reload_signal_handler(int signal_number, void *data)
{
    (void)signal_number;
    struct duckos_server *server = data;
    reload_cursor_settings(server);
    return 0;
}

static void resolve_user_paths(struct duckos_server *server)
{
    const char *configured = getenv("DAK_CURSOR_CONFIG");
    const char *config_home = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    const char *runtime_dir = getenv("XDG_RUNTIME_DIR");

    if (configured != NULL && configured[0] != '\0') {
        (void)snprintf(server->cursor_config_path, sizeof(server->cursor_config_path),
                       "%s", configured);
    } else if (config_home != NULL && config_home[0] != '\0') {
        (void)snprintf(server->cursor_config_path, sizeof(server->cursor_config_path),
                       "%s/dak/cursor.conf", config_home);
    } else if (home != NULL && home[0] != '\0') {
        (void)snprintf(server->cursor_config_path, sizeof(server->cursor_config_path),
                       "%s/.config/dak/cursor.conf", home);
    } else {
        (void)snprintf(server->cursor_config_path, sizeof(server->cursor_config_path),
                       "/etc/dak/cursor.conf");
    }

    if (runtime_dir != NULL && runtime_dir[0] != '\0') {
        (void)snprintf(server->cursor_pid_path, sizeof(server->cursor_pid_path),
                       "%s/dak-wayland-compositor.pid", runtime_dir);
    } else {
        (void)snprintf(server->cursor_pid_path, sizeof(server->cursor_pid_path),
                       "/tmp/dak-wayland-compositor-%lu.pid", (unsigned long)getuid());
    }
}

static void write_pid_file(struct duckos_server *server)
{
    FILE *file = fopen(server->cursor_pid_path, "w");
    int written;
    int close_status;
    if (file == NULL) {
        wlr_log(WLR_ERROR, "cannot create compositor pid file: %s",
                server->cursor_pid_path);
        return;
    }
    written = fprintf(file, "%ld\n", (long)getpid());
    close_status = fclose(file);
    if (written < 0 || close_status != 0) {
        (void)unlink(server->cursor_pid_path);
        return;
    }
    (void)chmod(server->cursor_pid_path, 0600);
}

static void clear_pointer_focus(struct duckos_server *server)
{
    if (server->seat != NULL) wlr_seat_pointer_clear_focus(server->seat);
    if (server->cursor_manager != NULL) apply_named_cursor(server, DAK_CURSOR_ARROW);
}

static void process_cursor_motion(struct duckos_server *server, uint32_t time_msec)
{
    double sx = 0.0;
    double sy = 0.0;
    struct wlr_scene_node *node = wlr_scene_node_at(
        &server->scene->tree.node, server->cursor->x, server->cursor->y, &sx, &sy);
    struct wlr_surface *surface = NULL;

    if (node != NULL && node->type == WLR_SCENE_NODE_BUFFER) {
        struct wlr_scene_buffer *buffer = wlr_scene_buffer_from_node(node);
        struct wlr_scene_surface *scene_surface =
            wlr_scene_surface_try_from_buffer(buffer);
        if (scene_surface != NULL) surface = scene_surface->surface;
    }

    if (surface == NULL) {
        clear_pointer_focus(server);
        return;
    }

    if (server->seat->pointer_state.focused_surface != surface) {
        apply_named_cursor(server, DAK_CURSOR_ARROW);
    }
    wlr_seat_pointer_notify_enter(server->seat, surface, sx, sy);
    wlr_seat_pointer_notify_motion(server->seat, time_msec, sx, sy);
}

static void cursor_motion(struct wl_listener *listener, void *data)
{
    struct duckos_server *server = wl_container_of(listener, server, cursor_motion);
    struct wlr_event_pointer_motion *event = data;
    wlr_cursor_move(server->cursor, event->device, event->delta_x, event->delta_y);
    process_cursor_motion(server, event->time_msec);
}

static void cursor_motion_absolute(struct wl_listener *listener, void *data)
{
    struct duckos_server *server =
        wl_container_of(listener, server, cursor_motion_absolute);
    struct wlr_event_pointer_motion_absolute *event = data;
    wlr_cursor_warp_absolute(server->cursor, event->device, event->x, event->y);
    process_cursor_motion(server, event->time_msec);
}

static void cursor_button(struct wl_listener *listener, void *data)
{
    struct duckos_server *server = wl_container_of(listener, server, cursor_button);
    struct wlr_event_pointer_button *event = data;
    (void)wlr_seat_pointer_notify_button(server->seat, event->time_msec,
                                         event->button, event->state);
}

static void cursor_axis(struct wl_listener *listener, void *data)
{
    struct duckos_server *server = wl_container_of(listener, server, cursor_axis);
    struct wlr_event_pointer_axis *event = data;
    wlr_seat_pointer_notify_axis(server->seat, event->time_msec,
        event->orientation, event->delta, event->delta_discrete, event->source);
}

static void cursor_frame(struct wl_listener *listener, void *data)
{
    (void)data;
    struct duckos_server *server = wl_container_of(listener, server, cursor_frame);
    wlr_seat_pointer_notify_frame(server->seat);
}

static void request_set_cursor(struct wl_listener *listener, void *data)
{
    struct duckos_server *server = wl_container_of(listener, server, request_set_cursor);
    struct wlr_seat_pointer_request_set_cursor_event *event = data;

    if (event->seat_client != server->seat->pointer_state.focused_client) return;
    wlr_cursor_set_surface(server->cursor, event->surface,
                           event->hotspot_x, event->hotspot_y);
    /* Even a NULL surface is an intentional hidden cursor from this client. */
    server->client_cursor_surface = true;
}

static void request_set_shape(struct wl_listener *listener, void *data)
{
    struct duckos_server *server = wl_container_of(listener, server, request_set_shape);
    struct wlr_cursor_shape_manager_v1_request_set_shape_event *event = data;
    const char *shape_name;
    int role;

    if (event->device_type != WLR_CURSOR_SHAPE_MANAGER_V1_DEVICE_TYPE_POINTER ||
        event->seat_client != server->seat->pointer_state.focused_client) {
        return;
    }

    shape_name = wlr_cursor_shape_v1_name(event->shape);
    role = dak_cursor_provider_role_from_wayland_shape(shape_name);
    if (role < 0 || role >= (int)DAK_CURSOR_ROLE_COUNT) return;

    apply_named_cursor(server, (dak_cursor_role)role);
}

static void new_input(struct wl_listener *listener, void *data)
{
    struct duckos_server *server = wl_container_of(listener, server, new_input);
    struct wlr_input_device *device = data;

    if (device->type == WLR_INPUT_DEVICE_POINTER) {
        wlr_cursor_attach_input_device(server->cursor, device);
    }

    /* The preview compositor always exposes the aggregate pointer seat. */
    wlr_seat_set_capabilities(server->seat, WL_SEAT_CAPABILITY_POINTER);
}

static void output_frame(struct wl_listener *listener, void *data)
{
    (void)data;
    struct duckos_output *output = wl_container_of(listener, output, frame);

    if (!wlr_scene_output_commit(output->scene_output, NULL)) {
        wlr_log(WLR_ERROR, "failed to commit output frame");
        return;
    }

    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) == 0) {
        wlr_scene_output_send_frame_done(output->scene_output, &now);
    }
}

static void output_destroy(struct wl_listener *listener, void *data)
{
    (void)data;
    struct duckos_output *output = wl_container_of(listener, output, destroy);
    struct duckos_server *server = output->server;

    wl_list_remove(&output->frame.link);
    wl_list_remove(&output->destroy.link);
    wl_list_remove(&output->link);
    if (output->scene_output != NULL) wlr_scene_output_destroy(output->scene_output);
    if (output->layout_output != NULL)
        wlr_output_layout_remove(server->output_layout, output->wlr_output);
    free(output);
}

static void new_output(struct wl_listener *listener, void *data)
{
    struct duckos_server *server = wl_container_of(listener, server, new_output);
    struct wlr_output *wlr_output = data;

    if (!wlr_output_init_render(wlr_output, server->allocator, server->renderer)) {
        wlr_log(WLR_ERROR, "could not initialize rendering for output");
        return;
    }

    struct wlr_output_mode *mode = wlr_output_preferred_mode(wlr_output);
    struct wlr_output_state state;
    wlr_output_state_init(&state);
    wlr_output_state_set_enabled(&state, true);
    if (mode != NULL) wlr_output_state_set_mode(&state, mode);

    const bool output_ready = wlr_output_commit_state(wlr_output, &state);
    wlr_output_state_finish(&state);
    if (!output_ready) {
        wlr_log(WLR_ERROR, "could not enable output %s", wlr_output->name);
        return;
    }

    struct duckos_output *output = calloc(1, sizeof(*output));
    if (output == NULL) {
        wlr_log(WLR_ERROR, "out of memory while adding output");
        return;
    }

    output->server = server;
    output->wlr_output = wlr_output;
    output->layout_output = wlr_output_layout_add_auto(server->output_layout, wlr_output);
    output->scene_output = wlr_scene_output_create(server->scene, wlr_output);
    if (output->layout_output == NULL || output->scene_output == NULL) {
        if (output->scene_output != NULL) wlr_scene_output_destroy(output->scene_output);
        if (output->layout_output != NULL)
            wlr_output_layout_remove(server->output_layout, wlr_output);
        free(output);
        wlr_log(WLR_ERROR, "could not create output layout/scene entry");
        return;
    }
    wlr_scene_output_layout_add_output(server->scene_layout,
                                       output->layout_output, output->scene_output);
    wl_list_insert(&server->outputs, &output->link);

    wl_list_insert(&server->outputs, &output->link);
    output->frame.notify = output_frame;
    wl_signal_add(&wlr_output->events.frame, &output->frame);
    output->destroy.notify = output_destroy;
    wl_signal_add(&wlr_output->events.destroy, &output->destroy);

    if (!wlr_xcursor_manager_load(server->cursor_manager, wlr_output->scale)) {
        wlr_log(WLR_ERROR, "could not load cursor assets for output scale %.2f",
                wlr_output->scale);
    }
    wlr_log(WLR_INFO, "output ready: %s (%dx%d)", wlr_output->name,
            wlr_output->width, wlr_output->height);
}

static void window_map(struct wl_listener *listener, void *data)
{
    (void)data;
    struct duckos_window *window = wl_container_of(listener, window, map);
    window->mapped = true;
}

static void window_unmap(struct wl_listener *listener, void *data)
{
    (void)data;
    struct duckos_window *window = wl_container_of(listener, window, unmap);
    window->mapped = false;
}

static void window_destroy(struct wl_listener *listener, void *data)
{
    (void)data;
    struct duckos_window *window = wl_container_of(listener, window, destroy);
    wl_list_remove(&window->map.link);
    wl_list_remove(&window->unmap.link);
    wl_list_remove(&window->destroy.link);
    wl_list_remove(&window->link);
    /* wlroots owns the xdg scene subtree and retires it with the xdg surface. */
    window->node = NULL;
    free(window);
}

static void new_xdg_toplevel(struct wl_listener *listener, void *data)
{
    struct duckos_server *server =
        wl_container_of(listener, server, new_xdg_surface);
    struct wlr_xdg_surface *surface = data;
    wlr_scene_xdg_surface_create(&server->scene->tree, surface);
    wlr_log(WLR_INFO, "xdg-shell surface created");
}

static bool initialize_server(struct duckos_server *server)
{
    struct wl_event_loop *loop = wl_display_get_event_loop(server->display);
    const char *theme_name = dak_cursor_provider_theme_directory(server->cursor_settings.theme_id);

    server->event_loop = loop;
    server->backend = wlr_backend_autocreate(loop, NULL);
    if (server->backend == NULL) {
        wlr_log(WLR_ERROR, "no usable backend found");
        return false;
    }

    server->renderer = wlr_renderer_autocreate(server->backend);
    if (server->renderer == NULL) {
        wlr_log(WLR_ERROR, "could not create renderer");
        return false;
    }
    if (!wlr_renderer_init_wl_display(server->renderer, server->display)) {
        wlr_log(WLR_ERROR, "could not initialize renderer globals");
        return false;
    }

    server->allocator = wlr_allocator_autocreate(server->backend, server->renderer);
    if (server->allocator == NULL) {
        wlr_log(WLR_ERROR, "could not create buffer allocator");
        return false;
    }

    server->output_layout = wlr_output_layout_create(server->display);
    server->scene = wlr_scene_create();
    if (server->scene == NULL || server->output_layout == NULL) {
        wlr_log(WLR_ERROR, "could not create scene/output layout");
        return false;
    }
    server->scene_layout = wlr_scene_attach_output_layout(server->scene,
                                                           server->output_layout);
    if (server->scene_layout == NULL) {
        wlr_log(WLR_ERROR, "could not attach scene to output layout");
        return false;
    }
    wl_list_init(&server->outputs);

    if (wlr_compositor_create(server->display, 5, server->renderer) == NULL) {
        wlr_log(WLR_ERROR, "could not create compositor global");
        return false;
    }
    server->xdg_shell = wlr_xdg_shell_create(server->display, 1);
    if (server->xdg_shell == NULL) {
        wlr_log(WLR_ERROR, "could not create xdg-shell global");
        return false;
    }

    server->cursor = wlr_cursor_create();
    server->seat = wlr_seat_create(server->display, "seat0");
    server->cursor_manager = wlr_xcursor_manager_create(
        theme_name != NULL ? theme_name : "DAK-Nexus",
        (uint32_t)server->cursor_settings.size_px);
    server->cursor_shape_manager = wlr_cursor_shape_manager_v1_create(server->display, 2);
    if (server->cursor == NULL || server->seat == NULL ||
        server->cursor_manager == NULL || server->cursor_shape_manager == NULL) {
        wlr_log(WLR_ERROR, "could not create pointer seat/cursor managers");
        return false;
    }
    if (!wlr_xcursor_manager_load(server->cursor_manager, 1.0f)) {
        wlr_log(WLR_ERROR, "could not load initial DAK cursor theme");
        return false;
    }
    wlr_cursor_attach_output_layout(server->cursor, server->output_layout);
    apply_named_cursor(server, DAK_CURSOR_ARROW);
    wlr_seat_set_capabilities(server->seat, WL_SEAT_CAPABILITY_POINTER);

    server->new_output.notify = new_output;
    wl_signal_add(&server->backend->events.new_output, &server->new_output);
    server->new_xdg_surface.notify = new_xdg_surface;
    wl_signal_add(&server->xdg_shell->events.new_surface, &server->new_xdg_surface);

    server->new_input.notify = new_input;
    wl_signal_add(&server->backend->events.new_input, &server->new_input);
    server->cursor_motion.notify = cursor_motion;
    wl_signal_add(&server->cursor->events.motion, &server->cursor_motion);
    server->cursor_motion_absolute.notify = cursor_motion_absolute;
    wl_signal_add(&server->cursor->events.motion_absolute, &server->cursor_motion_absolute);
    server->cursor_button.notify = cursor_button;
    wl_signal_add(&server->cursor->events.button, &server->cursor_button);
    server->cursor_axis.notify = cursor_axis;
    wl_signal_add(&server->cursor->events.axis, &server->cursor_axis);
    server->cursor_frame.notify = cursor_frame;
    wl_signal_add(&server->cursor->events.frame, &server->cursor_frame);
    server->request_set_cursor.notify = request_set_cursor;
    wl_signal_add(&server->seat->events.request_set_cursor, &server->request_set_cursor);
    server->request_set_shape.notify = request_set_shape;
    wl_signal_add(&server->cursor_shape_manager->events.request_set_shape,
                  &server->request_set_shape);
    server->seat_listeners_attached = true;

    server->reload_signal = wl_event_loop_add_signal(loop, SIGHUP,
                                                       reload_signal_handler, server);
    if (server->reload_signal == NULL) {
        wlr_log(WLR_ERROR, "could not install cursor reload signal");
        return false;
    }
    reload_cursor_settings(server);
    return true;
}

static void destroy_server(struct duckos_server *server)
{
    if (server->display != NULL) wl_display_destroy_clients(server->display);
    if (server->backend != NULL) wlr_backend_destroy(server->backend);
    if (server->scene != NULL) wlr_scene_node_destroy(&server->scene->tree.node);
    if (server->seat_listeners_attached) {
        wl_list_remove(&server->request_set_shape.link);
        wl_list_remove(&server->request_set_cursor.link);
        server->seat_listeners_attached = false;
    }
    if (server->seat != NULL) {
        wlr_seat_destroy(server->seat);
    }
    if (server->cursor != NULL) wlr_cursor_destroy(server->cursor);
    if (server->cursor_manager != NULL)
        wlr_xcursor_manager_destroy(server->cursor_manager);
    if (server->output_layout != NULL)
        wlr_output_layout_destroy(server->output_layout);
    if (server->allocator != NULL) wlr_allocator_destroy(server->allocator);
    if (server->renderer != NULL) wlr_renderer_destroy(server->renderer);
    if (server->display != NULL) wl_display_destroy(server->display);
}

static bool valid_socket_basename(const char *name)
{
    size_t length;
    size_t index;

    if (name == NULL || name[0] == '\0' ||
        strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return false;
    }

    length = strlen(name);
    if (length > 127U) return false;

    for (index = 0U; index < length; ++index) {
        const unsigned char value = (unsigned char)name[index];
        if (!isalnum(value) && value != (unsigned char)'-' &&
            value != (unsigned char)'_' && value != (unsigned char)'.') {
            return false;
        }
    }
    return true;
}

static const char *create_wayland_socket(struct wl_display *display)
{
    const char *requested_name = getenv("DAK_WAYLAND_SOCKET");

    if (requested_name == NULL || requested_name[0] == '\0') {
        return wl_display_add_socket_auto(display);
    }
    if (!valid_socket_basename(requested_name)) {
        wlr_log(WLR_ERROR, "DAK_WAYLAND_SOCKET must be a safe socket basename");
        return NULL;
    }
    if (wl_display_add_socket(display, requested_name) != 0) {
        wlr_log(WLR_ERROR, "could not create requested Wayland socket %s",
                requested_name);
        return NULL;
    }
    return requested_name;
}

static bool enforce_native_session_boundary(void)
{
    const char *mode = getenv("DAK_SESSION_MODE");

    if (mode == NULL || strcmp(mode, "duck-native") != 0) return true;

    if (getenv("DISPLAY") != NULL || getenv("WAYLAND_DISPLAY") != NULL ||
        getenv("WAYLAND_SOCKET") != NULL || getenv("WLR_BACKENDS") != NULL) {
        wlr_log(WLR_ERROR,
                "Duck-native compositor refuses inherited host display/backend variables");
        return false;
    }
    if (getenv("DAK_DISPLAY_OWNER") == NULL ||
        strcmp(getenv("DAK_DISPLAY_OWNER"), "duck") != 0 ||
        getenv("DAK_INPUT_OWNER") == NULL ||
        strcmp(getenv("DAK_INPUT_OWNER"), "duck") != 0 ||
        getenv("DAK_COMPOSITOR_OWNER") == NULL ||
        strcmp(getenv("DAK_COMPOSITOR_OWNER"), "duck") != 0) {
        wlr_log(WLR_ERROR,
                "Duck-native compositor requires Duck-owned display, input and compositor providers");
        return false;
    }
    if (!valid_socket_basename(getenv("DAK_WAYLAND_SOCKET"))) {
        wlr_log(WLR_ERROR,
                "Duck-native compositor requires an explicit safe DAK_WAYLAND_SOCKET");
        return false;
    }
    return true;
}

int main(void)
{
    struct duckos_server server = {0};
    server.mora_control_fd = -1;
    wl_list_init(&server.outputs);
    wl_list_init(&server.windows);

    wlr_log_init(WLR_INFO, NULL);
    if (!enforce_native_session_boundary()) return EXIT_FAILURE;
    resolve_user_paths(&server);
    dak_cursor_provider_defaults(&server.cursor_settings);

    server.display = wl_display_create();
    if (server.display == NULL) {
        fprintf(stderr, "dak-compositor: could not create Wayland display\n");
        return EXIT_FAILURE;
    }
    if (!initialize_server(&server)) {
        destroy_server(&server);
        return EXIT_FAILURE;
    }

    const char *socket_name = create_wayland_socket(server.display);
    if (socket_name == NULL) {
        wlr_log(WLR_ERROR, "could not create Wayland socket");
        destroy_server(&server);
        return EXIT_FAILURE;
    }
    if (!wlr_backend_start(server.backend)) {
        wlr_log(WLR_ERROR, "could not start backend");
        destroy_server(&server);
        return EXIT_FAILURE;
    }

    write_pid_file(&server);
    (void)setenv("WAYLAND_DISPLAY", socket_name, 1);
    wlr_log(WLR_INFO, "DAK Wayland cursor compositor listening on %s", socket_name);
    wlr_log(WLR_INFO, "pointer seat uses the shared DAK cursor provider and cursor-shape-v1");

    wl_display_run(server.display);
    (void)unlink(server.cursor_pid_path);
    destroy_server(&server);
    return EXIT_SUCCESS;
}
