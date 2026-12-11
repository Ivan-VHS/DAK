#ifndef DAK_DESKTOP_CORE_H
#define DAK_DESKTOP_CORE_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_DESKTOP_CORE_ABI 1U
#define DAK_DESKTOP_MAX_WORKSPACES 16U
#define DAK_DESKTOP_MAX_WINDOWS 64U
#define DAK_DESKTOP_MAX_NOTIFICATIONS 32U
#define DAK_DESKTOP_MAX_EVENTS 128U
#define DAK_DESKTOP_TITLE_BYTES 64U
#define DAK_DESKTOP_NOTIFICATION_TITLE_BYTES 48U
#define DAK_DESKTOP_NOTIFICATION_BODY_BYTES 128U

#define DAK_DESKTOP_RIGHT_WINDOW_CREATE       (UINT64_C(1) << 0)
#define DAK_DESKTOP_RIGHT_WINDOW_CONTROL_OWN  (UINT64_C(1) << 1)
#define DAK_DESKTOP_RIGHT_WINDOW_CONTROL_ANY  (UINT64_C(1) << 2)
#define DAK_DESKTOP_RIGHT_WINDOW_FOCUS        (UINT64_C(1) << 3)
#define DAK_DESKTOP_RIGHT_WORKSPACE_CONTROL   (UINT64_C(1) << 4)
#define DAK_DESKTOP_RIGHT_SESSION_LOCK        (UINT64_C(1) << 5)
#define DAK_DESKTOP_RIGHT_SESSION_UNLOCK      (UINT64_C(1) << 6)
#define DAK_DESKTOP_RIGHT_NOTIFICATION_POST   (UINT64_C(1) << 7)
#define DAK_DESKTOP_RIGHT_NOTIFICATION_ANY    (UINT64_C(1) << 8)
#define DAK_DESKTOP_RIGHT_OBSERVE              (UINT64_C(1) << 9)
#define DAK_DESKTOP_RIGHT_KNOWN_MASK           ((UINT64_C(1) << 10) - UINT64_C(1))

typedef struct {
    uint64_t id;
    uint64_t generation;
    uint64_t rights;
} DakDesktopPrincipal;

typedef struct {
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
} DakDesktopBounds;

typedef enum {
    DAK_DESKTOP_WINDOW_FLOATING = 1,
    DAK_DESKTOP_WINDOW_TILED = 2,
    DAK_DESKTOP_WINDOW_MAXIMIZED = 3,
    DAK_DESKTOP_WINDOW_FULLSCREEN = 4,
    DAK_DESKTOP_WINDOW_DIALOG = 5
} DakDesktopWindowMode;

typedef struct {
    uint16_t workspace;
    uint8_t mode;
    uint8_t visible;
    uint8_t focusable;
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
    char title[DAK_DESKTOP_TITLE_BYTES];
} DakDesktopWindowSpec;

typedef struct {
    uint64_t id;
    DakDesktopPrincipal owner;
    uint64_t z_order;
    uint16_t workspace;
    uint8_t mode;
    uint8_t visible;
    uint8_t focusable;
    uint8_t active;
    uint8_t minimized;
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
    char title[DAK_DESKTOP_TITLE_BYTES];
} DakDesktopWindow;

typedef struct {
    uint64_t id;
    DakDesktopPrincipal owner;
    uint64_t created_at_ns;
    uint64_t expires_at_ns;
    uint8_t unread;
    uint8_t active;
    char title[DAK_DESKTOP_NOTIFICATION_TITLE_BYTES];
    char body[DAK_DESKTOP_NOTIFICATION_BODY_BYTES];
} DakDesktopNotification;

typedef enum {
    DAK_DESKTOP_EVENT_WINDOW_CREATED = 1,
    DAK_DESKTOP_EVENT_WINDOW_CONFIGURED,
    DAK_DESKTOP_EVENT_WINDOW_MODE_CHANGED,
    DAK_DESKTOP_EVENT_WINDOW_SHOWN,
    DAK_DESKTOP_EVENT_WINDOW_HIDDEN,
    DAK_DESKTOP_EVENT_WINDOW_FOCUSED,
    DAK_DESKTOP_EVENT_WINDOW_CLOSED,
    DAK_DESKTOP_EVENT_WORKSPACE_CHANGED,
    DAK_DESKTOP_EVENT_SESSION_LOCKED,
    DAK_DESKTOP_EVENT_SESSION_UNLOCKED,
    DAK_DESKTOP_EVENT_NOTIFICATION_POSTED,
    DAK_DESKTOP_EVENT_NOTIFICATION_DISMISSED,
    DAK_DESKTOP_EVENT_WINDOW_MINIMIZED,
    DAK_DESKTOP_EVENT_WINDOW_RESTORED
} DakDesktopEventType;

typedef struct {
    uint64_t sequence;
    uint64_t actor_id;
    uint64_t actor_generation;
    uint64_t object_id;
    uint64_t value;
    uint32_t type;
    uint32_t reserved;
} DakDesktopEvent;

typedef enum {
    DAK_DESKTOP_OK = 0,
    DAK_DESKTOP_INVALID_ARGUMENT = -1,
    DAK_DESKTOP_NOT_INITIALIZED = -2,
    DAK_DESKTOP_ACCESS_DENIED = -3,
    DAK_DESKTOP_NOT_FOUND = -4,
    DAK_DESKTOP_CAPACITY = -5,
    DAK_DESKTOP_QUEUE_FULL = -6,
    DAK_DESKTOP_QUEUE_EMPTY = -7,
    DAK_DESKTOP_LOCKED = -8,
    DAK_DESKTOP_INVALID_STATE = -9,
    DAK_DESKTOP_OUT_OF_BOUNDS = -10,
    DAK_DESKTOP_OVERFLOW = -11,
    DAK_DESKTOP_VERIFICATION_FAILED = -12
} DakDesktopStatus;

typedef int (*DakDesktopCredentialVerifier)(
    void *context,
    uint64_t principal_id,
    uint64_t principal_generation
);

typedef struct {
    atomic_uint lock;
    DakDesktopBounds bounds;
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t next_window_id;
    uint64_t next_notification_id;
    uint64_t next_z_order;
    uint64_t next_event_sequence;
    uint64_t focused_window_id;
    uint64_t active_modal_window_id;
    uint16_t workspace_count;
    uint16_t active_workspace;
    uint8_t initialized;
    uint8_t session_locked;
    uint8_t reserved[4];
    DakDesktopWindow windows[DAK_DESKTOP_MAX_WINDOWS];
    DakDesktopNotification notifications[DAK_DESKTOP_MAX_NOTIFICATIONS];
    DakDesktopEvent events[DAK_DESKTOP_MAX_EVENTS];
    uint32_t event_head;
    uint32_t event_tail;
    uint32_t event_count;
} DakDesktopCore;

/*
 * This is a kernel-internal service. The caller identity and rights must be
 * derived by the kernel from the current task and capability ledger; they must
 * never be copied directly from a user-supplied DABI64 frame.
 *
 * All mutation functions are process/syscall-context APIs. Do not call them
 * from interrupt or NMI context. The implementation is allocation-free and
 * uses bounded tables/queues; a full queue returns an error instead of losing
 * an earlier event.
 */
DakDesktopStatus dak_desktop_core_init(
    DakDesktopCore *core,
    uint64_t session_id,
    uint64_t session_generation,
    uint16_t workspace_count,
    const DakDesktopBounds *bounds
);

DakDesktopStatus dak_desktop_window_create(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    const DakDesktopWindowSpec *spec,
    uint64_t *window_id
);

DakDesktopStatus dak_desktop_window_configure(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id,
    int32_t x,
    int32_t y,
    uint32_t width,
    uint32_t height
);

DakDesktopStatus dak_desktop_window_set_mode(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id,
    DakDesktopWindowMode mode
);

DakDesktopStatus dak_desktop_window_minimize(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id
);

DakDesktopStatus dak_desktop_window_restore(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id
);

/* Snapshot enumeration is for taskbars/window switchers; caller needs OBSERVE. */
DakDesktopStatus dak_desktop_window_at(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint32_t active_index,
    DakDesktopWindow *window
);

DakDesktopStatus dak_desktop_window_set_visible(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id,
    int visible
);

DakDesktopStatus dak_desktop_window_focus(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id
);

DakDesktopStatus dak_desktop_window_close(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t window_id
);

DakDesktopStatus dak_desktop_workspace_switch(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint16_t workspace
);

DakDesktopStatus dak_desktop_session_lock(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller
);

/* The verifier must be a trusted kernel authentication service callback. */
DakDesktopStatus dak_desktop_session_unlock(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    DakDesktopCredentialVerifier verifier,
    void *verifier_context
);

DakDesktopStatus dak_desktop_notification_post(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    const char *title,
    const char *body,
    uint64_t created_at_ns,
    uint64_t expires_at_ns,
    uint64_t *notification_id
);

DakDesktopStatus dak_desktop_notification_at(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint32_t active_index,
    DakDesktopNotification *notification
);

DakDesktopStatus dak_desktop_notification_dismiss(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    uint64_t notification_id
);

DakDesktopStatus dak_desktop_event_pop(
    DakDesktopCore *core,
    const DakDesktopPrincipal *caller,
    DakDesktopEvent *event
);

const char *dak_desktop_status_name(DakDesktopStatus status);

#ifdef __cplusplus
}
#endif

#endif
