#define _GNU_SOURCE

#include "mora_ai.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <math.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/types.h>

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
    struct wl_list link;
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
    struct wl_listener new_xdg_toplevel;
    struct wl_list outputs;
    struct wl_list windows;
    mora_ai_model_v1 mora_ai;
    bool mora_ai_ready;
    char mora_ai_model_path[PATH_MAX];
    int mora_control_fd;
    bool mora_control_path_owned;
    struct wl_event_source *mora_control_source;
    char mora_control_path[sizeof(((struct sockaddr_un *)0)->sun_path)];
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
    wlr_scene_output_destroy(output->scene_output);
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
        wl_container_of(listener, server, new_xdg_toplevel);
    struct wlr_xdg_toplevel *toplevel = data;
    struct wlr_xdg_surface *surface = toplevel->base;
    struct duckos_window *window = calloc(1u, sizeof(*window));
    if (window == NULL) {
        wlr_log(WLR_ERROR, "out of memory while tracking xdg surface");
        return;
    }

    struct wlr_scene_tree *tree = wlr_scene_xdg_surface_create(&server->scene->tree, surface);
    if (tree == NULL) {
        free(window);
        wlr_log(WLR_ERROR, "could not create xdg scene subtree");
        return;
    }
    window->surface = surface;
    window->node = &tree->node;
    window->mapped = surface->mapped;
    wl_list_insert(&server->windows, &window->link);

    window->map.notify = window_map;
    wl_signal_add(&surface->events.map, &window->map);
    window->unmap.notify = window_unmap;
    wl_signal_add(&surface->events.unmap, &window->unmap);
    window->destroy.notify = window_destroy;
    wl_signal_add(&surface->events.destroy, &window->destroy);
    wlr_log(WLR_INFO, "xdg-shell surface registered with Mora window manager");
}


static bool ensure_owned_directory(const char *path)
{
    struct stat info;
    if (mkdir(path, 0700) != 0 && errno != EEXIST) return false;
    if (lstat(path, &info) != 0 || !S_ISDIR(info.st_mode) || S_ISLNK(info.st_mode) ||
        info.st_uid != getuid()) return false;
    if ((info.st_mode & 0077) != 0u && chmod(path, 0700) != 0) return false;
    return true;
}

static bool initialize_model_path(struct duckos_server *server)
{
    char directory[PATH_MAX];
    char state_directory[PATH_MAX];
    const char *state_home = getenv("XDG_STATE_HOME");
    const char *home = getenv("HOME");
    int written;

    if (state_home != NULL && state_home[0] == '/') {
        if (!ensure_owned_directory(state_home)) return false;
        written = snprintf(directory, sizeof(directory), "%s/dak", state_home);
    } else if (home != NULL && home[0] == '/') {
        written = snprintf(state_directory, sizeof(state_directory), "%s/.local", home);
        if (written < 0 || (size_t)written >= sizeof(state_directory) ||
            !ensure_owned_directory(state_directory)) return false;
        written = snprintf(state_directory, sizeof(state_directory), "%s/.local/state", home);
        if (written < 0 || (size_t)written >= sizeof(state_directory) ||
            !ensure_owned_directory(state_directory)) return false;
        written = snprintf(directory, sizeof(directory), "%s/dak", state_directory);
    } else {
        return false;
    }
    if (written < 0 || (size_t)written >= sizeof(directory) ||
        !ensure_owned_directory(directory)) return false;
    written = snprintf(server->mora_ai_model_path, sizeof(server->mora_ai_model_path),
        "%s/mora-ai-model.v1.bin", directory);
    return written >= 0 && (size_t)written < sizeof(server->mora_ai_model_path);
}

static bool write_all(int fd, const uint8_t *bytes, size_t size)
{
    size_t offset = 0u;
    while (offset < size) {
        const ssize_t written = write(fd, bytes + offset, size - offset);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) return false;
        offset += (size_t)written;
    }
    return true;
}

static bool sync_parent_directory(const char *file_path)
{
    char directory[PATH_MAX];
    const size_t length = strlen(file_path);
    if (length == 0u || length >= sizeof(directory)) return false;
    memcpy(directory, file_path, length + 1u);
    char *separator = strrchr(directory, '/');
    if (separator == NULL) return false;
    if (separator == directory) separator[1] = '\0';
    else *separator = '\0';
    const int directory_fd = open(directory, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (directory_fd < 0) return false;
    const bool synced = fsync(directory_fd) == 0;
    (void)close(directory_fd);
    return synced;
}

static bool save_mora_ai_model(struct duckos_server *server)
{
    uint8_t wire[MORA_AI_WIRE_BYTES];
    char temporary_path[PATH_MAX];
    const size_t size = mora_ai_serialize(&server->mora_ai, wire, sizeof(wire));
    if (size != sizeof(wire)) return false;
    const int path_written = snprintf(temporary_path, sizeof(temporary_path),
        "%s.tmp.XXXXXX", server->mora_ai_model_path);
    if (path_written < 0 || (size_t)path_written >= sizeof(temporary_path)) return false;

    const int fd = mkstemp(temporary_path);
    if (fd < 0) return false;
    if (fchmod(fd, 0600) != 0) {
        (void)close(fd);
        (void)unlink(temporary_path);
        return false;
    }
    const bool written = write_all(fd, wire, size) && fsync(fd) == 0;
    const int close_result = close(fd);
    if (!written || close_result != 0 || rename(temporary_path, server->mora_ai_model_path) != 0) {
        (void)unlink(temporary_path);
        return false;
    }
    return sync_parent_directory(server->mora_ai_model_path);
}

static bool load_mora_ai_model(struct duckos_server *server)
{
    uint8_t wire[MORA_AI_WIRE_BYTES];
    if (!initialize_model_path(server)) {
        wlr_log(WLR_ERROR, "Mora AI model path is unavailable; compositor will use in-memory defaults");
        return mora_ai_model_init(&server->mora_ai);
    }

    const int fd = open(server->mora_ai_model_path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd >= 0) {
        struct stat info;
        const bool safe_file = fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
            info.st_uid == getuid() && (info.st_mode & 0077) == 0 &&
            info.st_size == (off_t)sizeof(wire);
        size_t offset = 0u;
        bool read_ok = safe_file;
        while (read_ok && offset < sizeof(wire)) {
            const ssize_t count = read(fd, wire + offset, sizeof(wire) - offset);
            if (count < 0 && errno == EINTR) continue;
            if (count <= 0) { read_ok = false; break; }
            offset += (size_t)count;
        }
        (void)close(fd);
        if (read_ok && offset == sizeof(wire) &&
            mora_ai_deserialize(&server->mora_ai, wire, sizeof(wire))) {
            wlr_log(WLR_INFO, "Mora AI model loaded: %llu feedback samples",
                (unsigned long long)server->mora_ai.training_samples);
            return true;
        }
        wlr_log(WLR_ERROR, "Mora AI model failed integrity checks; rebuilding safe defaults");
    } else if (errno != ENOENT) {
        wlr_log(WLR_ERROR, "Mora AI model could not be opened: %s", strerror(errno));
    }

    if (!mora_ai_model_init(&server->mora_ai)) return false;
    if (!save_mora_ai_model(server))
        wlr_log(WLR_ERROR, "Mora AI model defaults are active in memory; persistence is unavailable");
    return true;
}

static size_t collect_mapped_windows(struct duckos_server *server,
    struct duckos_window *windows[DAK_MORA_MAX_WINDOWS])
{
    size_t count = 0u;
    struct duckos_window *window;
    wl_list_for_each(window, &server->windows, link) {
        if (!window->mapped || window->node == NULL || window->surface == NULL ||
            window->surface->toplevel == NULL) continue;
        if (count < DAK_MORA_MAX_WINDOWS) windows[count++] = window;
    }
    return count;
}

static bool screen_geometry(struct duckos_server *server, uint32_t *width, uint32_t *height)
{
    struct duckos_output *output;
    wl_list_for_each(output, &server->outputs, link) {
        if (output->wlr_output == NULL || output->wlr_output->width <= 0 ||
            output->wlr_output->height <= 0) continue;
        *width = (uint32_t)output->wlr_output->width;
        *height = (uint32_t)output->wlr_output->height;
        return true;
    }
    return false;
}

static float clamp_unit(float value)
{
    if (!isfinite(value)) return 0.0f;
    if (value < 0.0f) return 0.0f;
    if (value > 1.0f) return 1.0f;
    return value;
}

static bool current_features(struct duckos_server *server,
    struct duckos_window *windows[DAK_MORA_MAX_WINDOWS], size_t count,
    mora_ai_features_v1 *features, uint32_t *screen_width, uint32_t *screen_height)
{
    uint64_t total_area = 0u;
    uint64_t maximum_area = 0u;
    double total_aspect = 0.0;
    if (count == 0u || !screen_geometry(server, screen_width, screen_height)) return false;

    for (size_t i = 0u; i < count; ++i) {
        const int raw_width = windows[i]->surface->current.geometry.width;
        const int raw_height = windows[i]->surface->current.geometry.height;
        const uint32_t width = raw_width > 0 ? (uint32_t)(raw_width > 16384 ? 16384 : raw_width) : 640u;
        const uint32_t height = raw_height > 0 ? (uint32_t)(raw_height > 16384 ? 16384 : raw_height) : 480u;
        const uint64_t area = (uint64_t)width * (uint64_t)height;
        total_area += area;
        if (area > maximum_area) maximum_area = area;
        total_aspect += (double)width / (double)height;
    }

    const double screen_area = (double)(*screen_width) * (double)(*screen_height);
    const double screen_aspect = (double)(*screen_width) / (double)(*screen_height);
    const double average_area = (double)total_area / (double)count;
    const double average_aspect = total_aspect / (double)count;
    const double occupied = (double)total_area / screen_area;
    features->values[0] = clamp_unit((float)(screen_aspect / 2.0));
    features->values[1] = clamp_unit((float)((double)count / 16.0));
    features->values[2] = clamp_unit((float)(average_aspect / 2.0));
    features->values[3] = clamp_unit((float)(average_area / screen_area));
    features->values[4] = clamp_unit((float)((double)maximum_area / screen_area));
    features->values[5] = clamp_unit((float)((double)*screen_width / 3840.0));
    features->values[6] = clamp_unit((float)((double)*screen_height / 2160.0));
    features->values[7] = clamp_unit((float)(1.0 - occupied));
    return true;
}

static bool parse_layout(const char *name, mora_ai_layout *layout)
{
    if (strcmp(name, "grid") == 0) *layout = MORA_AI_LAYOUT_GRID;
    else if (strcmp(name, "focus") == 0) *layout = MORA_AI_LAYOUT_FOCUS;
    else if (strcmp(name, "columns") == 0) *layout = MORA_AI_LAYOUT_COLUMNS;
    else if (strcmp(name, "stack") == 0) *layout = MORA_AI_LAYOUT_STACK;
    else return false;
    return true;
}

static void position_window(struct duckos_window *window,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    if (window == NULL || window->node == NULL || window->surface == NULL ||
        window->surface->toplevel == NULL) return;
    if (width < 160) width = 160;
    if (height < 120) height = 120;
    wlr_scene_node_set_position(window->node, x, y);
    (void)wlr_xdg_toplevel_set_size(window->surface->toplevel, width, height);
}

static bool apply_layout(struct duckos_server *server, mora_ai_layout layout,
    uint32_t screen_width, uint32_t screen_height)
{
    struct duckos_window *windows[DAK_MORA_MAX_WINDOWS];
    const size_t count = collect_mapped_windows(server, windows);
    if (count == 0u || count > DAK_MORA_MAX_WINDOWS ||
        screen_width < 320u || screen_height < 240u) return false;

    if (layout == MORA_AI_LAYOUT_FOCUS) {
        const int32_t main_width = (int32_t)(screen_width * 7u / 10u);
        position_window(windows[0], 0, 0, main_width, (int32_t)screen_height);
        const size_t side_count = count > 1u ? count - 1u : 0u;
        for (size_t i = 1u; i < count; ++i) {
            const size_t side_index = i - 1u;
            const int32_t side_height = (int32_t)(screen_height / (uint32_t)(side_count ? side_count : 1u));
            position_window(windows[i], main_width,
                (int32_t)(side_index * (size_t)side_height),
                (int32_t)screen_width - main_width, side_height);
        }
    } else if (layout == MORA_AI_LAYOUT_COLUMNS) {
        const uint32_t rows = (uint32_t)((count + 1u) / 2u);
        const int32_t column_width = (int32_t)(screen_width / 2u);
        const int32_t row_height = (int32_t)(screen_height / rows);
        for (size_t i = 0u; i < count; ++i) {
            const uint32_t column = (uint32_t)i / rows;
            const uint32_t row = (uint32_t)i % rows;
            position_window(windows[i], (int32_t)column * column_width,
                (int32_t)row * row_height, column_width, row_height);
        }
    } else if (layout == MORA_AI_LAYOUT_STACK) {
        const int32_t width = (int32_t)(screen_width * 4u / 5u);
        const int32_t height = (int32_t)(screen_height * 4u / 5u);
        for (size_t i = 0u; i < count; ++i) {
            const int32_t offset = (int32_t)(i % 6u) * 22;
            position_window(windows[i], offset, offset, width, height);
        }
    } else {
        uint32_t columns = 1u;
        while (columns * columns < (uint32_t)count) ++columns;
        const uint32_t rows = ((uint32_t)count + columns - 1u) / columns;
        const int32_t cell_width = (int32_t)(screen_width / columns);
        const int32_t cell_height = (int32_t)(screen_height / rows);
        for (size_t i = 0u; i < count; ++i) {
            const uint32_t column = (uint32_t)i % columns;
            const uint32_t row = (uint32_t)i / columns;
            position_window(windows[i], (int32_t)column * cell_width,
                (int32_t)row * cell_height, cell_width, cell_height);
        }
    }
    return true;
}

static int read_control_line(int fd, char *buffer, size_t capacity)
{
    size_t used = 0u;
    while (used + 1u < capacity) {
        struct pollfd descriptor = {fd, POLLIN, 0};
        const int ready = poll(&descriptor, 1u, 400);
        if (ready <= 0) return -1;
        const ssize_t count = recv(fd, buffer + used, capacity - used - 1u, 0);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return -1;
        const size_t received = (size_t)count;
        const char *newline = memchr(buffer + used, '\n', received);
        used += received;
        if (newline != NULL) {
            const size_t line_size = (size_t)(newline - buffer);
            if (line_size + 1u < capacity && used == line_size + 1u) {
                buffer[line_size] = '\0';
                return 0;
            }
            return -1;
        }
    }
    return -1;
}

static void send_control_reply(int fd, const char *message)
{
    const char *cursor = message;
    size_t remaining = strlen(message);
    while (remaining > 0u) {
        const ssize_t sent = send(fd, cursor, remaining, MSG_NOSIGNAL);
        if (sent < 0 && errno == EINTR) continue;
        if (sent <= 0) return;
        cursor += sent;
        remaining -= (size_t)sent;
    }
}

static void handle_control_request(struct duckos_server *server, int client_fd,
    const char *request)
{
    struct duckos_window *windows[DAK_MORA_MAX_WINDOWS];
    size_t count = collect_mapped_windows(server, windows);
    uint32_t width = 0u, height = 0u;
    mora_ai_features_v1 features = {{0}};
    mora_ai_layout chosen = MORA_AI_LAYOUT_GRID;
    char reply[256];

    if (strncmp(request, "MORA/1 STATUS", 13u) == 0) {
        (void)snprintf(reply, sizeof(reply), "OK model=local-mlp-v1 samples=%llu windows=%zu\n",
            (unsigned long long)server->mora_ai.training_samples, count);
        send_control_reply(client_fd, reply);
        return;
    }
    if (count == 0u || !current_features(server, windows, count, &features, &width, &height)) {
        send_control_reply(client_fd, "ERR no-mapped-windows-or-output\n");
        return;
    }

    if (strcmp(request, "MORA/1 AUTO") == 0) {
        mora_ai_prediction_v1 prediction;
        if (!mora_ai_predict(&server->mora_ai, &features, &prediction)) {
            send_control_reply(client_fd, "ERR model-prediction-failed\n");
            return;
        }
        chosen = prediction.confidence >= 0.35f ? prediction.layout : MORA_AI_LAYOUT_GRID;
        if (!apply_layout(server, chosen, width, height)) {
            send_control_reply(client_fd, "ERR compositor-layout-apply-failed\n");
            return;
        }
        (void)snprintf(reply, sizeof(reply), "OK action=predicted-and-applied layout=%s confidence=%.3f windows=%zu samples=%llu\n",
            mora_ai_layout_name(chosen), (double)prediction.confidence, count,
            (unsigned long long)server->mora_ai.training_samples);
        send_control_reply(client_fd, reply);
        return;
    }

    if (strncmp(request, "MORA/1 APPLY ", 13u) == 0) {
        if (!parse_layout(request + 13u, &chosen) ||
            !apply_layout(server, chosen, width, height)) {
            send_control_reply(client_fd, "ERR invalid-layout-or-apply-failed\n");
            return;
        }
        (void)snprintf(reply, sizeof(reply), "OK action=applied layout=%s windows=%zu\n",
            mora_ai_layout_name(chosen), count);
        send_control_reply(client_fd, reply);
        return;
    }

    if (strncmp(request, "MORA/1 LEARN ", 13u) == 0) {
        if (!parse_layout(request + 13u, &chosen) ||
            !mora_ai_train(&server->mora_ai, &features, chosen, 64u, 0.04f)) {
            send_control_reply(client_fd, "ERR invalid-feedback-or-training-failed\n");
            return;
        }
        const bool saved = save_mora_ai_model(server);
        (void)apply_layout(server, chosen, width, height);
        (void)snprintf(reply, sizeof(reply), "OK action=feedback-learned layout=%s persisted=%s samples=%llu\n",
            mora_ai_layout_name(chosen), saved ? "yes" : "no",
            (unsigned long long)server->mora_ai.training_samples);
        send_control_reply(client_fd, reply);
        return;
    }

    send_control_reply(client_fd, "ERR unsupported-command\n");
}

static int mora_control_ready(int fd, uint32_t mask, void *data)
{
    struct duckos_server *server = data;
    if ((mask & WL_EVENT_READABLE) == 0u) return 0;
    for (;;) {
        const int client = accept(fd, NULL, NULL);
        if (client < 0) {
            if (errno == EINTR) continue;
            break;
        }
        struct ucred credentials;
        socklen_t credentials_size = sizeof(credentials);
        if (getsockopt(client, SOL_SOCKET, SO_PEERCRED, &credentials, &credentials_size) != 0 ||
            credentials.uid != getuid()) {
            close(client);
            continue;
        }
        char request[DAK_MORA_REQUEST_CAP];
        if (read_control_line(client, request, sizeof(request)) == 0)
            handle_control_request(server, client, request);
        close(client);
    }
    return 0;
}

static bool start_mora_control_socket(struct duckos_server *server)
{
    const char *runtime_directory = getenv("XDG_RUNTIME_DIR");
    struct stat info;
    struct sockaddr_un address;
    int written;

    if (runtime_directory == NULL || runtime_directory[0] != '/' ||
        lstat(runtime_directory, &info) != 0 || !S_ISDIR(info.st_mode) ||
        info.st_uid != getuid() || (info.st_mode & 0077) != 0u) return false;

    written = snprintf(server->mora_control_path, sizeof(server->mora_control_path),
        "%s/dak-mora-ai.sock", runtime_directory);
    if (written < 0 || (size_t)written >= sizeof(server->mora_control_path)) return false;

    server->mora_control_fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (server->mora_control_fd < 0) return false;
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    (void)snprintf(address.sun_path, sizeof(address.sun_path), "%s", server->mora_control_path);
    struct stat existing_socket;
    if (lstat(server->mora_control_path, &existing_socket) == 0 || errno != ENOENT) {
        (void)close(server->mora_control_fd);
        server->mora_control_fd = -1;
        return false;
    }
    if (bind(server->mora_control_fd, (struct sockaddr *)&address, sizeof(address)) != 0 ||
        chmod(server->mora_control_path, 0600) != 0 ||
        listen(server->mora_control_fd, 4) != 0) {
        (void)close(server->mora_control_fd);
        server->mora_control_fd = -1;
        (void)unlink(server->mora_control_path);
        return false;
    }
    server->mora_control_path_owned = true;
    server->mora_control_source = wl_event_loop_add_fd(
        wl_display_get_event_loop(server->display), server->mora_control_fd,
        WL_EVENT_READABLE, mora_control_ready, server);
    if (server->mora_control_source == NULL) {
        (void)close(server->mora_control_fd);
        server->mora_control_fd = -1;
        (void)unlink(server->mora_control_path);
        server->mora_control_path_owned = false;
        return false;
    }
    return true;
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

    server->new_xdg_toplevel.notify = new_xdg_toplevel;
    /* wlroots 0.19 emits new_surface before a role is assigned. Wait for
       new_toplevel so the scene tree and size requests are valid. */
    wl_signal_add(&server->xdg_shell->events.new_toplevel, &server->new_xdg_toplevel);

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
    if (server->mora_control_source != NULL) {
        wl_event_source_remove(server->mora_control_source);
        server->mora_control_source = NULL;
    }
    if (server->mora_control_fd >= 0) {
        (void)close(server->mora_control_fd);
        server->mora_control_fd = -1;
    }
    if (server->mora_control_path_owned && server->mora_control_path[0] != '\0') {
        (void)unlink(server->mora_control_path);
        server->mora_control_path_owned = false;
    }
    if (server->display != NULL) {
        wl_display_destroy_clients(server->display);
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

    setenv("WAYLAND_DISPLAY", socket_name, 1);
    wlr_log(WLR_INFO, "DuckOS compositor listening on %s", socket_name);
    wlr_log(WLR_INFO, "rendering is provided by the selected wlroots/Mesa renderer");
    wlr_log(WLR_INFO, "Mora layout control is local-user-only; AUTO predicts and applies a learned layout, LEARN stores explicit user feedback");

    wl_display_run(server.display);
    (void)unlink(server.cursor_pid_path);
    destroy_server(&server);
    return EXIT_SUCCESS;
}
