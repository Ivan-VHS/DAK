#define _POSIX_C_SOURCE 200809L

#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shell_layout.h"
#include "mora_visual_profile.h"
#include <wayland-client.h>
#include <wayland-egl.h>
#include "xdg-shell-client-protocol.h"

struct dak_shell {
    struct wl_display *display;
    struct wl_registry *registry;
    struct wl_compositor *compositor;
    struct xdg_wm_base *wm_base;
    struct wl_surface *surface;
    struct xdg_surface *xdg_surface;
    struct xdg_toplevel *toplevel;
    struct wl_callback *frame_callback;

    struct wl_egl_window *egl_window;
    EGLDisplay egl_display;
    EGLConfig egl_config;
    EGLContext egl_context;
    EGLSurface egl_surface;

    int width;
    int height;
    bool configured;
    bool frame_ready;
    bool running;
};

static void registry_global(void *data, struct wl_registry *registry,
                            uint32_t name, const char *interface,
                            uint32_t version)
{
    struct dak_shell *shell = data;

    if (strcmp(interface, wl_compositor_interface.name) == 0) {
        uint32_t bind_version = version < 4 ? version : 4;
        shell->compositor = wl_registry_bind(
            registry, name, &wl_compositor_interface, bind_version);
    } else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
        uint32_t bind_version = version < 1 ? version : 1;
        shell->wm_base = wl_registry_bind(
            registry, name, &xdg_wm_base_interface, bind_version);
    }
}

static void registry_global_remove(void *data, struct wl_registry *registry,
                                  uint32_t name)
{
    (void)data;
    (void)registry;
    (void)name;
}

static const struct wl_registry_listener registry_listener = {
    .global = registry_global,
    .global_remove = registry_global_remove
};

static void wm_base_ping(void *data, struct xdg_wm_base *wm_base,
                         uint32_t serial)
{
    (void)data;
    xdg_wm_base_pong(wm_base, serial);
}

static const struct xdg_wm_base_listener wm_base_listener = {
    .ping = wm_base_ping
};

static void xdg_surface_configure(void *data, struct xdg_surface *xdg_surface,
                                  uint32_t serial)
{
    struct dak_shell *shell = data;
    xdg_surface_ack_configure(xdg_surface, serial);
    shell->configured = true;
}

static const struct xdg_surface_listener surface_listener = {
    .configure = xdg_surface_configure
};

static void toplevel_configure(void *data, struct xdg_toplevel *toplevel,
                               int32_t width, int32_t height,
                               struct wl_array *states)
{
    (void)toplevel;
    (void)states;
    struct dak_shell *shell = data;

    if (width > 0) {
        shell->width = width;
    }
    if (height > 0) {
        shell->height = height;
    }

    if (shell->egl_window != NULL) {
        wl_egl_window_resize(shell->egl_window, shell->width, shell->height, 0, 0);
    }
}

static void toplevel_close(void *data, struct xdg_toplevel *toplevel)
{
    (void)toplevel;
    struct dak_shell *shell = data;
    shell->running = false;
}

static const struct xdg_toplevel_listener toplevel_listener = {
    .configure = toplevel_configure,
    .close = toplevel_close
};

static void frame_done(void *data, struct wl_callback *callback, uint32_t time)
{
    (void)time;
    struct dak_shell *shell = data;
    shell->frame_ready = true;
    shell->frame_callback = NULL;
    wl_callback_destroy(callback);
}

static const struct wl_callback_listener frame_listener = {
    .done = frame_done
};

static bool connect_wayland(struct dak_shell *shell)
{
    shell->display = wl_display_connect(NULL);
    if (shell->display == NULL) {
        fprintf(stderr, "dak-shell: cannot connect to Wayland display\n");
        return false;
    }

    shell->registry = wl_display_get_registry(shell->display);
    if (shell->registry == NULL ||
        wl_registry_add_listener(shell->registry, &registry_listener, shell) < 0 ||
        wl_display_roundtrip(shell->display) < 0) {
        fprintf(stderr, "dak-shell: cannot read Wayland globals\n");
        return false;
    }

    if (shell->compositor == NULL || shell->wm_base == NULL) {
        fprintf(stderr, "dak-shell: compositor or xdg-shell global is missing\n");
        return false;
    }

    if (xdg_wm_base_add_listener(shell->wm_base, &wm_base_listener, shell) < 0) {
        return false;
    }

    shell->surface = wl_compositor_create_surface(shell->compositor);
    if (shell->surface == NULL) {
        return false;
    }

    shell->xdg_surface = xdg_wm_base_get_xdg_surface(shell->wm_base, shell->surface);
    if (shell->xdg_surface == NULL ||
        xdg_surface_add_listener(shell->xdg_surface, &surface_listener, shell) < 0) {
        return false;
    }

    shell->toplevel = xdg_surface_get_toplevel(shell->xdg_surface);
    if (shell->toplevel == NULL ||
        xdg_toplevel_add_listener(shell->toplevel, &toplevel_listener, shell) < 0) {
        return false;
    }

    xdg_toplevel_set_title(shell->toplevel, "Mora · DAK Native Shell");
    xdg_toplevel_set_app_id(shell->toplevel, "org.ivanvhs.dak.mora");
    xdg_toplevel_set_min_size(shell->toplevel, 800, 520);
    wl_surface_commit(shell->surface);

    while (!shell->configured && shell->running) {
        if (wl_display_dispatch(shell->display) < 0) {
            fprintf(stderr, "dak-shell: connection closed before configure\n");
            return false;
        }
    }

    return shell->running;
}

static bool create_egl_context(struct dak_shell *shell)
{
    shell->egl_display = eglGetDisplay((EGLNativeDisplayType)shell->display);
    if (shell->egl_display == EGL_NO_DISPLAY) {
        fprintf(stderr, "dak-shell: eglGetDisplay failed (0x%x)\n", eglGetError());
        return false;
    }

    EGLint major = 0;
    EGLint minor = 0;
    if (!eglInitialize(shell->egl_display, &major, &minor)) {
        fprintf(stderr, "dak-shell: eglInitialize failed (0x%x)\n", eglGetError());
        return false;
    }

    if (!eglBindAPI(EGL_OPENGL_ES_API)) {
        fprintf(stderr, "dak-shell: eglBindAPI failed (0x%x)\n", eglGetError());
        return false;
    }

    const EGLint config_attributes[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };

    EGLint config_count = 0;
    if (!eglChooseConfig(shell->egl_display, config_attributes,
                         &shell->egl_config, 1, &config_count) ||
        config_count == 0) {
        fprintf(stderr, "dak-shell: no suitable EGL config (0x%x)\n", eglGetError());
        return false;
    }

    const EGLint context_attributes[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2,
        EGL_NONE
    };

    shell->egl_context = eglCreateContext(
        shell->egl_display, shell->egl_config, EGL_NO_CONTEXT, context_attributes);
    if (shell->egl_context == EGL_NO_CONTEXT) {
        fprintf(stderr, "dak-shell: eglCreateContext failed (0x%x)\n", eglGetError());
        return false;
    }

    shell->egl_window = wl_egl_window_create(shell->surface, shell->width, shell->height);
    if (shell->egl_window == NULL) {
        fprintf(stderr, "dak-shell: could not create Wayland EGL window\n");
        return false;
    }

    shell->egl_surface = eglCreateWindowSurface(
        shell->egl_display, shell->egl_config,
        (EGLNativeWindowType)shell->egl_window, NULL);
    if (shell->egl_surface == EGL_NO_SURFACE) {
        fprintf(stderr, "dak-shell: eglCreateWindowSurface failed (0x%x)\n", eglGetError());
        return false;
    }

    if (!eglMakeCurrent(shell->egl_display, shell->egl_surface,
                        shell->egl_surface, shell->egl_context)) {
        fprintf(stderr, "dak-shell: eglMakeCurrent failed (0x%x)\n", eglGetError());
        return false;
    }

    eglSwapInterval(shell->egl_display, 1);

    const char *vendor = (const char *)glGetString(GL_VENDOR);
    const char *renderer = (const char *)glGetString(GL_RENDERER);
    const char *version = (const char *)glGetString(GL_VERSION);

    printf("DAK GL vendor: %s\n", vendor != NULL ? vendor : "unknown");
    printf("DAK GL renderer: %s\n", renderer != NULL ? renderer : "unknown");
    printf("DAK GL version: %s\n", version != NULL ? version : "unknown");

    if (renderer != NULL &&
        (strstr(renderer, "llvmpipe") != NULL ||
         strstr(renderer, "softpipe") != NULL ||
         strstr(renderer, "swrast") != NULL ||
         strstr(renderer, "SwiftShader") != NULL ||
         strstr(renderer, "Software Rasterizer") != NULL)) {
        puts("DAK graphics mode: software renderer");
    } else {
        puts("DAK graphics mode: EGL/GLES renderer active; verify device driver for hardware status");
    }

    return true;
}

static void draw_rect(int x, int y, int width, int height, uint32_t color)
{
    const float red = (float)((color >> 16U) & UINT32_C(0xFF)) / 255.0f;
    const float green = (float)((color >> 8U) & UINT32_C(0xFF)) / 255.0f;
    const float blue = (float)(color & UINT32_C(0xFF)) / 255.0f;

    if (width <= 0 || height <= 0) {
        return;
    }

    glScissor(x, y, width, height);
    glClearColor(red, green, blue, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

/* Three restrained elevations: contact shadow, material face and neutral top bevel. */
static void draw_material_rect(int x, int y, int width, int height,
                               uint32_t color, const DakMoraVisualProfile *theme)
{
    const uint32_t shadow = dak_mora_visual_blend(
        color, UINT32_C(0x000000), theme->shadow_opacity_percent);
    const uint32_t highlight = dak_mora_visual_blend(
        color, UINT32_C(0xFFFFFF), theme->top_highlight_percent);

    draw_rect(x, y - 3, width, height, shadow);
    draw_rect(x, y, width, height, color);
    draw_rect(x, y + height - 2, width, 2, highlight);
}

static void draw_shell(struct dak_shell *shell)
{
    const DakMoraVisualProfile *theme = dak_mora_visual_profile_default();
    const int width = shell->width;
    const int height = shell->height;
    dak_shell_layout layout;
    const int right = width > 0 ? width : 1;
    const int safe_height = height > 0 ? height : 1;

    glViewport(0, 0, right, safe_height);
    if (dak_mora_visual_profile_validate(theme) != 0U
        || !dak_shell_layout_resolve(width, height, &layout)) {
        glDisable(GL_SCISSOR_TEST);
        glClearColor(0.02f, 0.02f, 0.02f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        return;
    }

    glEnable(GL_SCISSOR_TEST);

    /* The preview and Qt shell consume the exact same versioned MORA tokens. */
    draw_rect(0, 0, width, height, theme->canvas);
    draw_rect(0, 0, layout.sidebar_width, height, theme->page);
    draw_material_rect(layout.sidebar_width, height - layout.header_height,
                      width - layout.sidebar_width, layout.header_height,
                      theme->surface, theme);

    draw_rect(24, height - 42, 112, 4, theme->accent_strong);
    draw_material_rect(24, height - 112, layout.sidebar_width - 48, 34,
                       theme->selection, theme);
    for (int i = 1; i < 5; ++i) {
        const int y = height - 158 - (i - 1) * 38;
        draw_material_rect(24, y, layout.sidebar_width - 48, 26,
                           theme->surface, theme);
    }

    draw_material_rect(layout.content_x, layout.hero_y, layout.content_width,
                       layout.hero_height, theme->elevated, theme);
    draw_rect(layout.content_x + 20, layout.hero_y + 82,
              170, 5, theme->accent);
    draw_rect(layout.content_x + 20, layout.hero_y + 58,
              layout.content_width / 3, 4, theme->secondary);
    draw_rect(layout.content_x + 20, layout.hero_y + 38,
              layout.content_width / 4, 4, theme->muted);
    draw_material_rect(layout.content_x + layout.content_width - 98,
                       layout.hero_y + 24, 72, 72, theme->raised, theme);

    for (int i = 0; i < layout.card_count; ++i) {
        const int x = layout.content_x + i * (layout.card_width + layout.card_gap);
        draw_material_rect(x, layout.cards_y, layout.card_width, layout.card_height,
                           theme->surface, theme);
        draw_rect(x + 14, layout.cards_y + 78, 34, 4, theme->accent_strong);
        draw_rect(x + 14, layout.cards_y + 46, layout.card_width / 2, 12,
                  theme->secondary);
        draw_rect(x + 14, layout.cards_y + 22, layout.card_width - 28, 4,
                  theme->muted);
    }

    if (layout.panel_height > 52) {
        const int second_panel_x = layout.content_x + layout.panel_width + layout.panel_gap;
        draw_material_rect(layout.content_x, layout.panel_y,
                           layout.panel_width, layout.panel_height,
                           theme->raised, theme);
        draw_material_rect(second_panel_x, layout.panel_y,
                           layout.panel_width, layout.panel_height,
                           theme->raised, theme);
        draw_rect(layout.content_x + 16, layout.panel_y + layout.panel_height - 26,
                  layout.panel_width / 3, 4, theme->accent);
        draw_rect(second_panel_x + 16, layout.panel_y + layout.panel_height - 26,
                  layout.panel_width / 3, 4, theme->accent_strong);
    }

    draw_material_rect(width / 2 - 118, 12, 236, 8, theme->surface, theme);
    glDisable(GL_SCISSOR_TEST);
}

static bool run_shell(struct dak_shell *shell)
{
    while (shell->running) {
        shell->frame_ready = false;
        shell->frame_callback = wl_surface_frame(shell->surface);

        if (shell->frame_callback != NULL) {
            wl_callback_add_listener(shell->frame_callback, &frame_listener, shell);
        }

        draw_shell(shell);

        if (!eglSwapBuffers(shell->egl_display, shell->egl_surface)) {
            fprintf(stderr, "dak-shell: eglSwapBuffers failed (0x%x)\n", eglGetError());
            return false;
        }

        if (wl_display_flush(shell->display) < 0 && errno != EAGAIN) {
            fprintf(stderr, "dak-shell: Wayland flush failed\n");
            return false;
        }

        while (shell->running && !shell->frame_ready &&
               shell->frame_callback != NULL) {
            if (wl_display_dispatch(shell->display) < 0) {
                shell->running = false;
                break;
            }
        }
    }

    return true;
}

static void destroy_shell(struct dak_shell *shell)
{
    if (shell->egl_display != EGL_NO_DISPLAY) {
        eglMakeCurrent(shell->egl_display, EGL_NO_SURFACE, EGL_NO_SURFACE,
                       EGL_NO_CONTEXT);
        if (shell->egl_surface != EGL_NO_SURFACE) {
            eglDestroySurface(shell->egl_display, shell->egl_surface);
        }
        if (shell->egl_context != EGL_NO_CONTEXT) {
            eglDestroyContext(shell->egl_display, shell->egl_context);
        }
        eglTerminate(shell->egl_display);
    }

    if (shell->egl_window != NULL) {
        wl_egl_window_destroy(shell->egl_window);
    }
    if (shell->toplevel != NULL) {
        xdg_toplevel_destroy(shell->toplevel);
    }
    if (shell->xdg_surface != NULL) {
        xdg_surface_destroy(shell->xdg_surface);
    }
    if (shell->surface != NULL) {
        wl_surface_destroy(shell->surface);
    }
    if (shell->wm_base != NULL) {
        xdg_wm_base_destroy(shell->wm_base);
    }
    if (shell->compositor != NULL) {
        wl_compositor_destroy(shell->compositor);
    }
    if (shell->registry != NULL) {
        wl_registry_destroy(shell->registry);
    }
    if (shell->display != NULL) {
        wl_display_disconnect(shell->display);
    }
}

int main(void)
{
    struct dak_shell shell = {
        .width = 1280,
        .height = 800,
        .egl_display = EGL_NO_DISPLAY,
        .egl_context = EGL_NO_CONTEXT,
        .egl_surface = EGL_NO_SURFACE,
        .running = true
    };

    if (!connect_wayland(&shell)) {
        destroy_shell(&shell);
        return EXIT_FAILURE;
    }

    if (!create_egl_context(&shell)) {
        destroy_shell(&shell);
        return EXIT_FAILURE;
    }

    puts("DAK native shell preview is using a Wayland EGL/GLES surface.");
    const bool success = run_shell(&shell);
    destroy_shell(&shell);
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
}
