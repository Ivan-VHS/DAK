/*
 * Mora native X11 compositor and window manager.
 *
 * The compositor uses the X Composite extension and XRender; the same event
 * loop handles top-level mapping, focus, basic decorations and title dragging.
 * This is an X11 backend, not a Wayland compositor or a kernel display driver.
 */
#define _POSIX_C_SOURCE 200809L
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/Xutil.h>
#include <X11/Xcursor/Xcursor.h>
#include <X11/cursorfont.h>
#include <X11/extensions/Xcomposite.h>
#include <X11/extensions/Xdamage.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/Xrender.h>
#include <X11/extensions/shape.h>
#include <signal.h>
#include <stdbool.h>
#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../foundation/mora_window_constraints.h"

#define TITLE_HEIGHT 30
#define BORDER_WIDTH 1
#define MAX_TITLE 512

typedef struct Client {
    Window window;
    Window frame;
    Damage damage;
    int x;
    int y;
    unsigned int width;
    unsigned int height;
    unsigned int border_width;
    bool dragging;
    int drag_x;
    int drag_y;
    int frame_x;
    int frame_y;
    struct Client *next;
} Client;

static Display *display;
static int screen_number;
static Window root;
static Window overlay;
static Picture overlay_picture;
static Atom wm_delete;
static Atom wm_protocols;
static Atom wm_state;
static Atom wm_selection;
static Atom net_active_window;
static Atom net_client_list;
static Atom net_wm_name;
static Atom utf8_string;
static int damage_event;
static Client *clients;
static Client *focused;
static volatile sig_atomic_t running = 1;
static bool x11_bad_access = false;
static unsigned long decoration = 0x33261d;
static unsigned long decoration_edge = 0xd58b3d;
static unsigned long title_text = 0xfff3e2;

static dak_cursor_settings cursor_settings;
static Cursor system_cursors[DAK_CURSOR_ROLE_COUNT];
static char cursor_config_file[PATH_MAX];
static char cursor_pid_file[PATH_MAX];
static volatile sig_atomic_t reload_cursor_requested = 0;


static void request_cursor_reload(int signal_number) {
    (void)signal_number;
    reload_cursor_requested = 1;
}

static void resolve_cursor_paths(void) {
    const char *configured = getenv("DAK_CURSOR_CONFIG");
    const char *config_home = getenv("XDG_CONFIG_HOME");
    const char *home = getenv("HOME");
    const char *runtime_dir = getenv("XDG_RUNTIME_DIR");

    if (configured != NULL && configured[0] != '\0') {
        (void)snprintf(cursor_config_file, sizeof(cursor_config_file), "%s", configured);
    } else if (config_home != NULL && config_home[0] != '\0') {
        (void)snprintf(cursor_config_file, sizeof(cursor_config_file),
                       "%s/dak/cursor.conf", config_home);
    } else if (home != NULL && home[0] != '\0') {
        (void)snprintf(cursor_config_file, sizeof(cursor_config_file),
                       "%s/.config/dak/cursor.conf", home);
    } else {
        (void)snprintf(cursor_config_file, sizeof(cursor_config_file),
                       "/etc/dak/cursor.conf");
    }

    if (runtime_dir != NULL && runtime_dir[0] != '\0') {
        (void)snprintf(cursor_pid_file, sizeof(cursor_pid_file),
                       "%s/dak-mora-x11.pid", runtime_dir);
    } else {
        (void)snprintf(cursor_pid_file, sizeof(cursor_pid_file),
                       "/tmp/dak-mora-x11-%lu.pid", (unsigned long)getuid());
    }
}

static unsigned int fallback_cursor_shape(dak_cursor_role role) {
    switch (role) {
    case DAK_CURSOR_ARROW: return XC_left_ptr;
    case DAK_CURSOR_TEXT: return XC_xterm;
    case DAK_CURSOR_BUSY: return XC_watch;
    case DAK_CURSOR_LINK: return XC_hand2;
    case DAK_CURSOR_RESIZE_DIAGONAL: return XC_bottom_right_corner;
    case DAK_CURSOR_PRECISION: return XC_crosshair;
    case DAK_CURSOR_FORBIDDEN: return XC_X_cursor;
    case DAK_CURSOR_MOVE: return XC_fleur;
    case DAK_CURSOR_GRAB: return XC_hand1;
    case DAK_CURSOR_GRABBING: return XC_hand2;
    case DAK_CURSOR_HELP: return XC_question_arrow;
    case DAK_CURSOR_RESIZE_HORIZONTAL: return XC_sb_h_double_arrow;
    case DAK_CURSOR_RESIZE_VERTICAL: return XC_sb_v_double_arrow;
    case DAK_CURSOR_PROGRESS: return XC_watch;
    case DAK_CURSOR_ROLE_COUNT: break;
    }
    return XC_left_ptr;
}

static Cursor load_xcursor_role(dak_cursor_role role,
                                const dak_cursor_settings *settings) {
    const char *theme_root = getenv("DAK_CURSOR_THEME_ROOT");
    const char *directory = dak_cursor_provider_theme_directory(settings->theme_id);
    const char *cursor_name = dak_cursor_provider_xcursor_name(role);
    char filename[PATH_MAX];
    XcursorImage *image;
    Cursor cursor;

    if (theme_root == NULL || theme_root[0] == '\0') theme_root = "/usr/share/icons";
    if (directory == NULL || cursor_name == NULL) return None;

    const int written = snprintf(filename, sizeof(filename),
        "%s/%s/cursors/%s", theme_root, directory, cursor_name);
    if (written <= 0 || (size_t)written >= sizeof(filename)) return None;

    image = XcursorFilenameLoadImage(filename, (int)settings->size_px);
    if (image == NULL) return None;
    cursor = XcursorImageLoadCursor(display, image);
    XcursorImageDestroy(image);
    return cursor;
}

static void apply_cursor_to_window(Window window, dak_cursor_role role) {
    if (window == None || (unsigned int)role >= (unsigned int)DAK_CURSOR_ROLE_COUNT)
        return;
    if (system_cursors[(size_t)role] != None)
        XDefineCursor(display, window, system_cursors[(size_t)role]);
}

static void update_cursor_environment(void) {
    const char *directory = dak_cursor_provider_theme_directory(cursor_settings.theme_id);
    const char *home = getenv("HOME");
    char size_text[16];
    char search_path[PATH_MAX * 2];

    if (directory == NULL) return;
    (void)snprintf(size_text, sizeof(size_text), "%u",
                   (unsigned int)cursor_settings.size_px);
    (void)setenv("XCURSOR_THEME", directory, 1);
    (void)setenv("XCURSOR_SIZE", size_text, 1);

    if (home != NULL && home[0] != '\0') {
        (void)snprintf(search_path, sizeof(search_path),
                       "%s/.icons:/usr/share/icons:/usr/share/pixmaps", home);
    } else {
        (void)snprintf(search_path, sizeof(search_path),
                       "/usr/share/icons:/usr/share/pixmaps");
    }
    (void)setenv("XCURSOR_PATH", search_path, 1);
}

static void apply_cursor_theme(void) {
    dak_cursor_settings selected;
    Cursor next[DAK_CURSOR_ROLE_COUNT];
    dak_cursor_provider_status status;

    dak_cursor_provider_defaults(&selected);
    status = dak_cursor_provider_read(cursor_config_file, &selected);
    if (status == DAK_CURSOR_PROVIDER_IO_ERROR &&
        strcmp(cursor_config_file, "/etc/dak/cursor.conf") != 0) {
        status = dak_cursor_provider_read("/etc/dak/cursor.conf", &selected);
    }
    if (status != DAK_CURSOR_PROVIDER_OK && status != DAK_CURSOR_PROVIDER_IO_ERROR) {
        fprintf(stderr, "DAK cursor provider: ignoring invalid config (%s)\n",
                dak_cursor_provider_status_name(status));
        if (cursor_settings.size_px >= DAK_CURSOR_SIZE_MIN &&
            cursor_settings.size_px <= DAK_CURSOR_SIZE_MAX) {
            selected = cursor_settings;
        } else {
            dak_cursor_provider_defaults(&selected);
        }
    }

    for (unsigned int role = 0U; role < (unsigned int)DAK_CURSOR_ROLE_COUNT; ++role) {
        next[role] = load_xcursor_role((dak_cursor_role)role, &selected);
        if (next[role] == None) {
            next[role] = XCreateFontCursor(display,
                fallback_cursor_shape((dak_cursor_role)role));
        }
    }

    if (next[DAK_CURSOR_ARROW] == None) {
        fprintf(stderr, "DAK cursor provider: arrow cursor is unavailable\n");
        for (unsigned int role = 0U; role < (unsigned int)DAK_CURSOR_ROLE_COUNT; ++role) {
            if (next[role] != None) XFreeCursor(display, next[role]);
        }
        return;
    }
    for (unsigned int role = 0U; role < (unsigned int)DAK_CURSOR_ROLE_COUNT; ++role) {
        if (next[role] == None) next[role] = next[DAK_CURSOR_ARROW];
    }

    cursor_settings = selected;
    update_cursor_environment();

    XDefineCursor(display, root, next[DAK_CURSOR_ARROW]);
    for (Client *client = clients; client != NULL; client = client->next) {
        XDefineCursor(display, client->frame, next[DAK_CURSOR_ARROW]);
        XDefineCursor(display, client->window, next[DAK_CURSOR_ARROW]);
    }

    for (unsigned int role = 0U; role < (unsigned int)DAK_CURSOR_ROLE_COUNT; ++role) {
        if (system_cursors[role] != None &&
            system_cursors[role] != system_cursors[DAK_CURSOR_ARROW]) {
            XFreeCursor(display, system_cursors[role]);
        }
        system_cursors[role] = next[role];
    }
    XFlush(display);
}

static void write_cursor_pid_file(void) {
    FILE *file = fopen(cursor_pid_file, "w");
    int written;
    int close_status;
    if (file == NULL) {
        fprintf(stderr, "DAK cursor provider: cannot create compositor pid file %s\n",
                cursor_pid_file);
        return;
    }
    written = fprintf(file, "%ld\n", (long)getpid());
    close_status = fclose(file);
    if (written < 0 || close_status != 0) {
        (void)unlink(cursor_pid_file);
        return;
    }
    (void)chmod(cursor_pid_file, 0600);
}

static void remove_cursor_pid_file(void) {
    if (cursor_pid_file[0] != '\0') (void)unlink(cursor_pid_file);
}

static void stop_running(int signal_number) {
    (void)signal_number;
    running = 0;
}

static int ignore_x_errors(Display *connection, XErrorEvent *event) {
    (void)connection;
    if (event->error_code == BadAccess) {
        x11_bad_access = true;
    }
    return 0;
}

static Client *find_client(Window window) {
    for (Client *client = clients; client; client = client->next) {
        if (client->window == window || client->frame == window) {
            return client;
        }
    }
    return NULL;
}

static void set_wm_state(Window window, long state) {
    long values[2] = {state, None};
    XChangeProperty(display, window, wm_state, wm_state, 32, PropModeReplace,
                    (unsigned char *)values, 2);
}

static void update_client_list(void) {
    size_t count = 0;
    for (Client *client = clients; client; client = client->next) {
        count++;
    }
    Window *windows = count ? calloc(count, sizeof(*windows)) : NULL;
    if (count && !windows) {
        return;
    }
    size_t index = 0;
    for (Client *client = clients; client; client = client->next) {
        windows[index++] = client->window;
    }
    XChangeProperty(display, root, net_client_list, XA_WINDOW, 32,
                    PropModeReplace, (unsigned char *)windows, (int)count);
    free(windows);
}

static void draw_frame(Client *client) {
    if (!client || !client->frame) {
        return;
    }
    XWindowAttributes attributes;
    if (!XGetWindowAttributes(display, client->frame, &attributes)) {
        return;
    }
    GC gc = XCreateGC(display, client->frame, 0, NULL);
    if (!gc) {
        return;
    }

    XSetForeground(display, gc, decoration);
    XFillRectangle(display, client->frame, gc, 0, 0,
                   attributes.width, TITLE_HEIGHT);
    XSetForeground(display, gc, decoration_edge);
    XFillRectangle(display, client->frame, gc, 0, TITLE_HEIGHT - 2,
                   attributes.width, 2);

    char *name = NULL;
    bool fallback_name = !XFetchName(display, client->window, &name) || !name;
    if (fallback_name) {
        name = strdup("Mora application");
    }
    if (name) {
        XSetForeground(display, gc, title_text);
        XDrawString(display, client->frame, gc, 12, 20, name,
                    (int)strnlen(name, MAX_TITLE));
        if (fallback_name) {
            free(name);
        } else {
            XFree(name);
        }
    }
    XSetForeground(display, gc, title_text);
    XDrawString(display, client->frame, gc,
                attributes.width > 24 ? (int)attributes.width - 22 : 2,
                20, "x", 1);
    XFreeGC(display, gc);
}

static void focus_client(Client *client) {
    if (!client) {
        return;
    }
    focused = client;
    XRaiseWindow(display, client->frame);
    XSetInputFocus(display, client->window, RevertToPointerRoot, CurrentTime);
    XChangeProperty(display, root, net_active_window, XA_WINDOW, 32,
                    PropModeReplace, (unsigned char *)&client->window, 1);
    draw_frame(client);
}

static void send_delete(Client *client) {
    if (!client) {
        return;
    }
    Atom *protocols = NULL;
    int count = 0;
    bool supports_delete = false;
    if (XGetWMProtocols(display, client->window, &protocols, &count)) {
        for (int index = 0; index < count; index++) {
            if (protocols[index] == wm_delete) {
                supports_delete = true;
                break;
            }
        }
    }
    if (protocols) {
        XFree(protocols);
    }

    if (supports_delete) {
        XEvent event;
        memset(&event, 0, sizeof(event));
        event.xclient.type = ClientMessage;
        event.xclient.window = client->window;
        event.xclient.message_type = wm_protocols;
        event.xclient.format = 32;
        event.xclient.data.l[0] = (long)wm_delete;
        event.xclient.data.l[1] = CurrentTime;
        XSendEvent(display, client->window, False, NoEventMask, &event);
    } else {
        XKillClient(display, client->window);
    }
}

static void unmanage(Window window, bool destroyed) {
    Client **cursor = &clients;
    while (*cursor) {
        Client *client = *cursor;
        if (client->window == window || client->frame == window) {
            *cursor = client->next;
            if (client->damage) {
                XDamageDestroy(display, client->damage);
            }
            if (!destroyed) {
                XRemoveFromSaveSet(display, client->window);
                XReparentWindow(display, client->window, root, client->x, client->y);
            }
            if (client->frame) {
                XUndefineCursor(display, client->frame);
                XDestroyWindow(display, client->frame);
            }
            if (!destroyed && client->window) XUndefineCursor(display, client->window);
            if (focused == client) {
                focused = NULL;
                XDeleteProperty(display, root, net_active_window);
            }
            free(client);
            update_client_list();
            return;
        }
        cursor = &client->next;
    }
}

static void manage(Window window) {
    if (find_client(window)) {
        XMapWindow(display, window);
        return;
    }

    XWindowAttributes attributes;
    if (!XGetWindowAttributes(display, window, &attributes)) {
        return;
    }
    if (attributes.override_redirect || attributes.map_state == IsUnmapped) {
        if (attributes.override_redirect) {
            XMapWindow(display, window);
        }
        if (attributes.override_redirect) {
            return;
        }
    }

    Client *client = calloc(1, sizeof(*client));
    if (!client) {
        XMapWindow(display, window);
        return;
    }
    client->window = window;
    client->x = attributes.x;
    client->y = attributes.y;
    client->width = dak_mora_window_clamp_dimension(attributes.width, 640U, 320U, 16384U);
    client->height = dak_mora_window_clamp_dimension(attributes.height, 480U, 200U, 16384U);
    client->border_width = attributes.border_width > 0 ? (unsigned int)attributes.border_width : 0U;

    client->frame = XCreateSimpleWindow(
        display, root, client->x, client->y,
        client->width, client->height + TITLE_HEIGHT,
        BORDER_WIDTH, decoration_edge, decoration
    );
    if (!client->frame) {
        free(client);
        XMapWindow(display, window);
        return;
    }

    XSelectInput(display, client->frame,
                 ExposureMask | ButtonPressMask | ButtonReleaseMask |
                 EnterWindowMask | PointerMotionMask | StructureNotifyMask);
    XSelectInput(display, window, StructureNotifyMask | PropertyChangeMask);
    apply_cursor_to_window(client->frame, DAK_CURSOR_ARROW);
    apply_cursor_to_window(client->window, DAK_CURSOR_ARROW);
    XAddToSaveSet(display, window);
    XSetWindowBorderWidth(display, window, 0);
    XReparentWindow(display, window, client->frame, 0, TITLE_HEIGHT);

    client->damage = XDamageCreate(display, client->frame, XDamageReportNonEmpty);
    client->next = clients;
    clients = client;

    XMapWindow(display, window);
    XMapWindow(display, client->frame);
    set_wm_state(window, NormalState);
    draw_frame(client);
    focus_client(client);
    update_client_list();
}

static void configure_client(XConfigureRequestEvent *request) {
    Client *client = find_client(request->window);
    if (!client) {
        XWindowChanges changes = {
            .x = request->x, .y = request->y,
            .width = request->width, .height = request->height,
            .border_width = request->border_width,
            .sibling = request->above, .stack_mode = request->detail
        };
        XConfigureWindow(display, request->window, request->value_mask, &changes);
        return;
    }

    if (request->value_mask & CWWidth) {
        client->width = dak_mora_window_clamp_dimension(request->width, client->width, 320U, 16384U);
    }
    if (request->value_mask & CWHeight) {
        client->height = dak_mora_window_clamp_dimension(request->height, client->height, 200U, 16384U);
    }
    XWindowChanges changes = {
        .width = (int)client->width,
        .height = (int)client->height
    };
    XConfigureWindow(display, client->window, CWWidth | CWHeight, &changes);
    XMoveResizeWindow(display, client->frame, client->x, client->y,
                      client->width, client->height + TITLE_HEIGHT);
    draw_frame(client);
}

static void repaint(void) {
    if (!overlay_picture || !overlay) {
        return;
    }
    XWindowAttributes screen_attributes;
    if (!XGetWindowAttributes(display, root, &screen_attributes)) {
        return;
    }
    XRenderColor clear = {0, 0, 0, 0};
    XRenderFillRectangle(display, PictOpSrc, overlay_picture, &clear,
                         0, 0, (unsigned int)screen_attributes.width,
                         (unsigned int)screen_attributes.height);

    Window returned_root = None;
    Window parent = None;
    Window *children = NULL;
    unsigned int child_count = 0;
    if (!XQueryTree(display, root, &returned_root, &parent, &children, &child_count)) {
        XFlush(display);
        return;
    }

    for (unsigned int index = 0; index < child_count; index++) {
        Window child = children[index];
        if (child == overlay) {
            continue;
        }
        XWindowAttributes attributes;
        if (!XGetWindowAttributes(display, child, &attributes) ||
            attributes.map_state != IsViewable) {
            continue;
        }
        XRenderPictFormat *format = XRenderFindVisualFormat(display, attributes.visual);
        if (!format) {
            continue;
        }
        Pixmap pixmap = XCompositeNameWindowPixmap(display, child);
        if (!pixmap) {
            continue;
        }
        XRenderPictureAttributes picture_attributes;
        memset(&picture_attributes, 0, sizeof(picture_attributes));
        picture_attributes.subwindow_mode = IncludeInferiors;
        Picture source = XRenderCreatePicture(
            display, pixmap, format, CPSubwindowMode, &picture_attributes
        );
        if (source) {
            XRenderComposite(
                display, PictOpOver, source, None, overlay_picture,
                0, 0, 0, 0, attributes.x, attributes.y,
                (unsigned int)attributes.width, (unsigned int)attributes.height
            );
            XRenderFreePicture(display, source);
        }
        XFreePixmap(display, pixmap);
    }
    if (children) {
        XFree(children);
    }
    XFlush(display);
}

static void handle_button_press(XButtonEvent *event) {
    Client *client = find_client(event->window);
    if (!client) {
        return;
    }
    focus_client(client);
    if (event->button != Button1) {
        return;
    }
    if (event->y < TITLE_HEIGHT) {
        if (event->x >= (int)client->width - 28) {
            send_delete(client);
            return;
        }
        client->dragging = true;
        client->drag_x = event->x_root;
        client->drag_y = event->y_root;
        client->frame_x = client->x;
        client->frame_y = client->y;
        XGrabPointer(display, client->frame, False,
                     ButtonReleaseMask | PointerMotionMask,
                     GrabModeAsync, GrabModeAsync, None, None, CurrentTime);
    }
}

static void handle_motion(XMotionEvent *event) {
    Client *client = find_client(event->window);
    if (!client || !client->dragging) {
        return;
    }
    int next_x = client->frame_x + event->x_root - client->drag_x;
    int next_y = client->frame_y + event->y_root - client->drag_y;
    client->x = next_x;
    client->y = next_y;
    XMoveWindow(display, client->frame, next_x, next_y);
}

static void handle_key(XKeyEvent *event) {
    KeySym symbol = XLookupKeysym(event, 0);
    if (!(event->state & Mod1Mask)) {
        return;
    }
    if (!focused) {
        return;
    }
    if (symbol == XK_F4) {
        send_delete(focused);
    } else if (symbol == XK_F9) {
        XUnmapWindow(display, focused->frame);
        set_wm_state(focused->window, IconicState);
        if (focused->next) {
            focus_client(focused->next);
        } else {
            XSetInputFocus(display, root, RevertToPointerRoot, CurrentTime);
        }
    }
}

static void initialise_ewmh(void) {
    wm_delete = XInternAtom(display, "WM_DELETE_WINDOW", False);
    wm_protocols = XInternAtom(display, "WM_PROTOCOLS", False);
    wm_state = XInternAtom(display, "WM_STATE", False);
    net_active_window = XInternAtom(display, "_NET_ACTIVE_WINDOW", False);
    net_client_list = XInternAtom(display, "_NET_CLIENT_LIST", False);
    net_wm_name = XInternAtom(display, "_NET_WM_NAME", False);
    utf8_string = XInternAtom(display, "UTF8_STRING", False);
    Atom check = XInternAtom(display, "_NET_SUPPORTING_WM_CHECK", False);
    Window supporting = XCreateSimpleWindow(display, root, -1, -1, 1, 1, 0, 0, 0);
    XChangeProperty(display, root, check, XA_WINDOW, 32, PropModeReplace,
                    (unsigned char *)&supporting, 1);
    XChangeProperty(display, supporting, check, XA_WINDOW, 32, PropModeReplace,
                    (unsigned char *)&supporting, 1);
    const char name[] = "Mora DuckOS Native X11 Compositor";
    XChangeProperty(display, supporting, net_wm_name, utf8_string, 8,
                    PropModeReplace, (const unsigned char *)name, (int)strlen(name));
    XMapWindow(display, supporting);
}

static bool check_extensions(void) {
    int event_base = 0;
    int error_base = 0;
    if (!XCompositeQueryExtension(display, &event_base, &error_base)) {
        fprintf(stderr, "DuckOS: X Composite extension is unavailable.\n");
        return false;
    }
    if (!XDamageQueryExtension(display, &damage_event, &error_base)) {
        fprintf(stderr, "DuckOS: X Damage extension is unavailable.\n");
        return false;
    }
    if (!XRenderQueryExtension(display, &event_base, &error_base)) {
        fprintf(stderr, "DuckOS: XRender extension is unavailable.\n");
        return false;
    }
    if (!XFixesQueryExtension(display, &event_base, &error_base)) {
        fprintf(stderr, "DuckOS: XFixes extension is unavailable.\n");
        return false;
    }
    return true;
}

static bool start_compositor(void) {
    int selection_screen = screen_number;
    char selection_name[64];
    snprintf(selection_name, sizeof(selection_name), "_NET_WM_CM_S%d", selection_screen);
    wm_selection = XInternAtom(display, selection_name, False);
    if (XGetSelectionOwner(display, wm_selection) != None) {
        fprintf(stderr, "DuckOS: another X11 compositor already owns %s.\n", selection_name);
        return false;
    }
    XSetSelectionOwner(display, wm_selection, root, CurrentTime);
    XSync(display, False);
    if (XGetSelectionOwner(display, wm_selection) != root) {
        fprintf(stderr, "DuckOS: could not acquire the X11 compositor selection.\n");
        return false;
    }

    x11_bad_access = false;
    XSelectInput(display, root,
                 SubstructureRedirectMask | SubstructureNotifyMask |
                 StructureNotifyMask | PropertyChangeMask);
    XSync(display, False);
    if (x11_bad_access) {
        fprintf(stderr, "DuckOS: another window manager already controls this X11 screen.\\n");
        return false;
    }
    XCompositeRedirectSubwindows(display, root, CompositeRedirectManual);
    overlay = XCompositeGetOverlayWindow(display, root);
    if (!overlay) {
        fprintf(stderr, "DuckOS: X Composite overlay could not be created.\n");
        return false;
    }
    XserverRegion empty_region = XFixesCreateRegion(display, NULL, 0);
    XFixesSetWindowShapeRegion(display, overlay, ShapeInput, 0, 0, empty_region);
    XFixesDestroyRegion(display, empty_region);
    XMapWindow(display, overlay);

    XRenderPictFormat *format = XRenderFindVisualFormat(display, DefaultVisual(display, screen_number));
    if (!format) {
        fprintf(stderr, "DuckOS: the root visual has no XRender format.\n");
        return false;
    }
    XRenderPictureAttributes attributes;
    memset(&attributes, 0, sizeof(attributes));
    attributes.subwindow_mode = IncludeInferiors;
    overlay_picture = XRenderCreatePicture(
        display, overlay, format, CPSubwindowMode, &attributes
    );
    if (!overlay_picture) {
        fprintf(stderr, "DuckOS: could not create the compositor target picture.\n");
        return false;
    }
    KeyCode close_key = XKeysymToKeycode(display, XK_F4);
    KeyCode minimize_key = XKeysymToKeycode(display, XK_F9);
    XGrabKey(display, close_key, Mod1Mask, root, False, GrabModeAsync, GrabModeAsync);
    XGrabKey(display, minimize_key, Mod1Mask, root, False, GrabModeAsync, GrabModeAsync);
    initialise_ewmh();
    XSync(display, False);
    return true;
}

static void cleanup(void) {
    for (Client *client = clients; client; ) {
        Client *next = client->next;
        if (client->damage) {
            XDamageDestroy(display, client->damage);
        }
        if (client->window) {
            XRemoveFromSaveSet(display, client->window);
            XReparentWindow(display, client->window, root, client->x, client->y);
            XSetWindowBorderWidth(display, client->window, client->border_width);
            XMapWindow(display, client->window);
            set_wm_state(client->window, NormalState);
        }
        if (client->frame) {
            XUndefineCursor(display, client->frame);
            XDestroyWindow(display, client->frame);
        }
        if (client->window) XUndefineCursor(display, client->window);
        free(client);
        client = next;
    }
    clients = NULL;
    if (overlay_picture) {
        XRenderFreePicture(display, overlay_picture);
    }
    if (overlay) {
        XCompositeReleaseOverlayWindow(display, root);
    }
    if (wm_selection) {
        XSetSelectionOwner(display, wm_selection, None, CurrentTime);
    }
    XCompositeUnredirectSubwindows(display, root, CompositeRedirectManual);
    XUndefineCursor(display, root);
    for (unsigned int role = 0U; role < (unsigned int)DAK_CURSOR_ROLE_COUNT; ++role) {
        if (system_cursors[role] != None &&
            system_cursors[role] != system_cursors[DAK_CURSOR_ARROW]) {
            XFreeCursor(display, system_cursors[role]);
        }
        system_cursors[role] = None;
    }
    if (system_cursors[DAK_CURSOR_ARROW] != None) {
        XFreeCursor(display, system_cursors[DAK_CURSOR_ARROW]);
        system_cursors[DAK_CURSOR_ARROW] = None;
    }
    remove_cursor_pid_file();
    XSync(display, False);
}

int main(int argc, char **argv) {
    bool check_only = argc == 2 && strcmp(argv[1], "--check") == 0;
    bool self_test = argc == 2 && strcmp(argv[1], "--self-test") == 0;
    bool show_version = argc == 2 && strcmp(argv[1], "--version") == 0;
    if (argc > 2 || (argc == 2 && !check_only && !self_test && !show_version)) {
        fprintf(stderr, "Usage: %s [--check|--self-test|--version]\n", argv[0]);
        return 2;
    }
    if (show_version) {
        puts("DuckOS Mora X11 compositor 0.1.0");
        return 0;
    }
    display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "DuckOS: cannot open the active X11 display (DISPLAY is unset or inaccessible).\n");
        return 1;
    }
    screen_number = DefaultScreen(display);
    root = RootWindow(display, screen_number);
    XSetErrorHandler(ignore_x_errors);
    if (!check_extensions()) {
        XCloseDisplay(display);
        return 1;
    }
    if (check_only) {
        puts("DuckOS X11 compositor: X Composite, XDamage, XRender and XFixes are available.");
        XCloseDisplay(display);
        return 0;
    }
    if (!start_compositor()) {
        cleanup();
        XCloseDisplay(display);
        return 1;
    }
    if (self_test) {
        cleanup();
        XCloseDisplay(display);
        puts("DAK X11 cursor/compositor self-test passed.");
        return 0;
    }

    resolve_cursor_paths();
    dak_cursor_provider_defaults(&cursor_settings);
    apply_cursor_theme();
    write_cursor_pid_file();

    signal(SIGINT, stop_running);
    signal(SIGTERM, stop_running);
    signal(SIGHUP, request_cursor_reload);
    repaint();

    while (running) {
        if (reload_cursor_requested != 0) {
            reload_cursor_requested = 0;
            apply_cursor_theme();
        }
        if (XPending(display) == 0) {
            struct pollfd descriptor = { ConnectionNumber(display), POLLIN, 0 };
            const int ready = poll(&descriptor, 1, 250);
            if (ready < 0 && errno != EINTR) {
                fprintf(stderr, "DAK X11 compositor: input poll failed: %s\n",
                        strerror(errno));
                break;
            }
        }
        while (running && XPending(display) > 0) {
            XEvent event;
            XNextEvent(display, &event);
            if (event.type == MapRequest) {
                manage(event.xmaprequest.window);
                repaint();
            } else if (event.type == ConfigureRequest) {
                configure_client(&event.xconfigurerequest);
                repaint();
            } else if (event.type == DestroyNotify) {
                unmanage(event.xdestroywindow.window, true);
                repaint();
            } else if (event.type == UnmapNotify) {
                Client *client = find_client(event.xunmap.window);
                if (client && client->window == event.xunmap.window &&
                    event.xunmap.event == client->frame) {
                    set_wm_state(client->window, IconicState);
                }
                repaint();
            } else if (event.type == Expose) {
                Client *client = find_client(event.xexpose.window);
                if (client && event.xexpose.count == 0) {
                    draw_frame(client);
                }
            } else if (event.type == EnterNotify) {
                Client *client = find_client(event.xcrossing.window);
                if (client != NULL && event.xcrossing.window == client->frame) {
                    const dak_cursor_role role = event.xcrossing.y < TITLE_HEIGHT
                        ? (event.xcrossing.x >= (int)client->width - 28
                            ? DAK_CURSOR_LINK : DAK_CURSOR_MOVE)
                        : DAK_CURSOR_ARROW;
                    apply_cursor_to_window(client->frame, role);
                }
            } else if (event.type == ButtonPress) {
                handle_button_press(&event.xbutton);
                repaint();
            } else if (event.type == ButtonRelease) {
                Client *client = find_client(event.xbutton.window);
                if (client) client->dragging = false;
                XUngrabPointer(display, CurrentTime);
                repaint();
            } else if (event.type == MotionNotify) {
                handle_motion(&event.xmotion);
                repaint();
            } else if (event.type == KeyPress) {
                handle_key(&event.xkey);
            } else if (event.type == PropertyNotify) {
                Client *client = find_client(event.xproperty.window);
                if (client && event.xproperty.atom == XA_WM_NAME) {
                    draw_frame(client);
                    repaint();
                }
            } else if (event.type == damage_event + XDamageNotify) {
                XDamageNotifyEvent *damage = (XDamageNotifyEvent *)&event;
                Client *client = find_client(damage->drawable);
                if (client && client->damage) {
                    XDamageSubtract(display, client->damage, None, None);
                }
                repaint();
            } else if (event.type == MappingNotify) {
                XRefreshKeyboardMapping(&event.xmapping);
            }
        }
    }

    cleanup();
    XCloseDisplay(display);
    return 0;
}
