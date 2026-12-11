#include "desktop_core.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define USER_RIGHTS (DAK_DESKTOP_RIGHT_WINDOW_CREATE | \
                     DAK_DESKTOP_RIGHT_WINDOW_CONTROL_OWN | \
                     DAK_DESKTOP_RIGHT_WINDOW_FOCUS | \
                     DAK_DESKTOP_RIGHT_WORKSPACE_CONTROL | \
                     DAK_DESKTOP_RIGHT_SESSION_LOCK | \
                     DAK_DESKTOP_RIGHT_SESSION_UNLOCK | \
                     DAK_DESKTOP_RIGHT_NOTIFICATION_POST | \
                     DAK_DESKTOP_RIGHT_OBSERVE)

static DakDesktopBounds make_bounds(void) {
    DakDesktopBounds bounds = {0, 0, 1920U, 1080U};
    return bounds;
}

static DakDesktopPrincipal make_user(uint64_t id, uint64_t rights) {
    DakDesktopPrincipal principal = {id, 1U, rights};
    return principal;
}

static DakDesktopWindowSpec make_window(
    uint16_t workspace,
    DakDesktopWindowMode mode,
    const char *title
) {
    DakDesktopWindowSpec spec = {0};
    size_t index = 0U;
    spec.workspace = workspace;
    spec.mode = (uint8_t)mode;
    spec.visible = 1U;
    spec.focusable = 1U;
    spec.x = 40;
    spec.y = 40;
    spec.width = 800U;
    spec.height = 600U;
    while (index + 1U < sizeof(spec.title) && title[index] != '\0') {
        spec.title[index] = title[index];
        index += 1U;
    }
    spec.title[index] = '\0';
    return spec;
}

static int verify_unlock(
    void *context,
    uint64_t principal_id,
    uint64_t principal_generation
) {
    const uint64_t *expected_id = (const uint64_t *)context;
    return expected_id != NULL && *expected_id == principal_id &&
           principal_generation == 1U;
}

static int reject_unlock(
    void *context,
    uint64_t principal_id,
    uint64_t principal_generation
) {
    (void)context;
    (void)principal_id;
    (void)principal_generation;
    return 0;
}

static void test_initialization_and_window_lifecycle(void) {
    DakDesktopCore core = {0};
    DakDesktopBounds bounds = make_bounds();
    DakDesktopPrincipal user = make_user(42U, USER_RIGHTS);
    DakDesktopPrincipal stranger = make_user(
        99U, DAK_DESKTOP_RIGHT_WINDOW_CONTROL_OWN |
             DAK_DESKTOP_RIGHT_WINDOW_FOCUS
    );
    DakDesktopWindowSpec spec = make_window(
        0U, DAK_DESKTOP_WINDOW_FLOATING, "MORA Terminal"
    );
    uint64_t window_id = 0U;
    uint64_t dialog_id = 0U;
    DakDesktopEvent event;
    DakDesktopWindow snapshot;

    assert(dak_desktop_window_create(&core, &user, &spec, &window_id) ==
           DAK_DESKTOP_NOT_INITIALIZED);
    assert(dak_desktop_core_init(&core, 1U, 1U, 4U, &bounds) ==
           DAK_DESKTOP_OK);
    assert(core.initialized == 1U);
    assert(core.workspace_count == 4U);
    assert(core.active_workspace == 0U);

    assert(dak_desktop_window_create(&core, &user, &spec, &window_id) ==
           DAK_DESKTOP_OK);
    assert(window_id == 1U);
    assert(core.windows[0].active == 1U);
    assert(core.windows[0].owner.id == 42U);
    assert(core.windows[0].width == 800U);
    assert(dak_desktop_window_at(&core, &stranger, 0U, &snapshot) ==
           DAK_DESKTOP_ACCESS_DENIED);

    assert(dak_desktop_window_configure(
        &core, &stranger, window_id, 50, 50, 700U, 500U
    ) == DAK_DESKTOP_ACCESS_DENIED);
    assert(dak_desktop_window_configure(
        &core, &user, window_id, 1800, 50, 700U, 500U
    ) == DAK_DESKTOP_OUT_OF_BOUNDS);
    assert(dak_desktop_window_configure(
        &core, &user, window_id, 80, 70, 900U, 650U
    ) == DAK_DESKTOP_OK);
    assert(core.windows[0].x == 80);
    assert(core.windows[0].height == 650U);

    assert(dak_desktop_window_set_mode(
        &core, &user, window_id, DAK_DESKTOP_WINDOW_MAXIMIZED
    ) == DAK_DESKTOP_OK);
    assert(core.windows[0].x == bounds.x);
    assert(core.windows[0].y == bounds.y);
    assert(core.windows[0].width == bounds.width);
    assert(core.windows[0].height == bounds.height);

    assert(dak_desktop_window_focus(&core, &user, window_id) ==
           DAK_DESKTOP_OK);
    assert(core.focused_window_id == window_id);

    assert(dak_desktop_window_set_visible(&core, &user, window_id, 0) ==
           DAK_DESKTOP_OK);
    assert(core.windows[0].visible == 0U);
    assert(core.focused_window_id == 0U);
    assert(dak_desktop_window_focus(&core, &user, window_id) ==
           DAK_DESKTOP_INVALID_STATE);
    assert(dak_desktop_window_set_visible(&core, &user, window_id, 1) ==
           DAK_DESKTOP_OK);
    assert(dak_desktop_window_minimize(&core, &user, window_id) ==
           DAK_DESKTOP_OK);
    assert(core.windows[0].minimized == 1U);
    assert(core.windows[0].visible == 0U);
    assert(dak_desktop_window_at(&core, &user, 0U, &snapshot) ==
           DAK_DESKTOP_OK);
    assert(snapshot.id == window_id && snapshot.minimized == 1U);
    assert(snapshot.owner.rights == 0U);
    assert(dak_desktop_window_restore(&core, &user, window_id) ==
           DAK_DESKTOP_OK);
    assert(core.windows[0].minimized == 0U);
    assert(core.windows[0].visible == 1U);

    spec = make_window(0U, DAK_DESKTOP_WINDOW_DIALOG, "Confirm");
    assert(dak_desktop_window_create(&core, &user, &spec, &dialog_id) ==
           DAK_DESKTOP_OK);
    assert(dak_desktop_window_focus(&core, &user, window_id) ==
           DAK_DESKTOP_INVALID_STATE);
    assert(dak_desktop_window_focus(&core, &user, dialog_id) ==
           DAK_DESKTOP_OK);
    assert(dak_desktop_window_close(&core, &user, dialog_id) ==
           DAK_DESKTOP_OK);
    assert(core.active_modal_window_id == 0U);
    assert(dak_desktop_window_focus(&core, &user, window_id) ==
           DAK_DESKTOP_OK);

    assert(dak_desktop_workspace_switch(&core, &user, 1U) ==
           DAK_DESKTOP_OK);
    assert(core.active_workspace == 1U);
    assert(core.focused_window_id == 0U);
    assert(dak_desktop_window_focus(&core, &user, window_id) ==
           DAK_DESKTOP_INVALID_STATE);
    assert(dak_desktop_workspace_switch(&core, &user, 4U) ==
           DAK_DESKTOP_ACCESS_DENIED);

    assert(dak_desktop_event_pop(&core, &stranger, &event) ==
           DAK_DESKTOP_ACCESS_DENIED);
    assert(dak_desktop_event_pop(&core, &user, &event) == DAK_DESKTOP_OK);
    assert(event.sequence == 1U);
    assert(event.type == DAK_DESKTOP_EVENT_WINDOW_CREATED);
    assert(event.object_id == window_id);

    assert(dak_desktop_window_close(&core, &user, window_id) ==
           DAK_DESKTOP_OK);
    assert(dak_desktop_window_close(&core, &user, window_id) ==
           DAK_DESKTOP_NOT_FOUND);
}

static void test_session_lock_and_authenticated_unlock(void) {
    DakDesktopCore core;
    DakDesktopBounds bounds = make_bounds();
    DakDesktopPrincipal user = make_user(7U, USER_RIGHTS);
    DakDesktopWindowSpec spec = make_window(
        0U, DAK_DESKTOP_WINDOW_FLOATING, "Settings"
    );
    uint64_t window_id = 0U;
    uint64_t expected_id = 7U;

    assert(dak_desktop_core_init(&core, 2U, 9U, 2U, &bounds) ==
           DAK_DESKTOP_OK);
    assert(dak_desktop_window_create(&core, &user, &spec, &window_id) ==
           DAK_DESKTOP_OK);
    assert(dak_desktop_session_lock(&core, &user) == DAK_DESKTOP_OK);
    assert(core.session_locked == 1U);
    assert(core.focused_window_id == 0U);
    assert(dak_desktop_window_close(&core, &user, window_id) ==
           DAK_DESKTOP_LOCKED);
    assert(dak_desktop_session_unlock(
        &core, &user, reject_unlock, NULL
    ) == DAK_DESKTOP_VERIFICATION_FAILED);
    assert(core.session_locked == 1U);
    assert(dak_desktop_session_unlock(
        &core, &user, verify_unlock, &expected_id
    ) == DAK_DESKTOP_OK);
    assert(core.session_locked == 0U);
    assert(dak_desktop_window_close(&core, &user, window_id) ==
           DAK_DESKTOP_OK);
}

static void test_notification_ownership_and_capacity(void) {
    DakDesktopCore core;
    DakDesktopBounds bounds = make_bounds();
    DakDesktopPrincipal user = make_user(15U, USER_RIGHTS);
    DakDesktopPrincipal other = make_user(
        16U, DAK_DESKTOP_RIGHT_NOTIFICATION_POST | DAK_DESKTOP_RIGHT_OBSERVE
    );
    DakDesktopPrincipal auditor = make_user(
        17U, DAK_DESKTOP_RIGHT_NOTIFICATION_ANY | DAK_DESKTOP_RIGHT_OBSERVE
    );
    uint64_t ids[DAK_DESKTOP_MAX_NOTIFICATIONS];
    uint64_t extra_id = 0U;
    size_t index;

    assert(dak_desktop_core_init(&core, 3U, 1U, 1U, &bounds) ==
           DAK_DESKTOP_OK);
    assert(dak_desktop_notification_post(
        &core, &user, "Build complete", "Kernel contracts passed",
        100U, 200U, &ids[0]
    ) == DAK_DESKTOP_OK);
    {
        DakDesktopNotification snapshot;
        assert(dak_desktop_notification_at(&core, &user, 0U, &snapshot) ==
               DAK_DESKTOP_OK);
        assert(snapshot.id == ids[0]);
        assert(snapshot.unread == 1U);
        assert(snapshot.owner.rights == 0U);
        assert(dak_desktop_notification_at(&core, &other, 0U, &snapshot) ==
               DAK_DESKTOP_NOT_FOUND);
        assert(dak_desktop_notification_at(&core, &auditor, 0U, &snapshot) ==
               DAK_DESKTOP_OK);
    }
    assert(dak_desktop_notification_dismiss(&core, &other, ids[0]) ==
           DAK_DESKTOP_ACCESS_DENIED);
    assert(dak_desktop_notification_dismiss(&core, &user, ids[0]) ==
           DAK_DESKTOP_OK);
    for (index = 0U; index < DAK_DESKTOP_MAX_NOTIFICATIONS; ++index) {
        assert(dak_desktop_notification_post(
            &core, &user, "Notice", "Bounded queue item",
            300U + (uint64_t)index, 0U, &ids[index]
        ) == DAK_DESKTOP_OK);
    }
    assert(dak_desktop_notification_post(
        &core, &user, "Overflow", "Must not replace an earlier notice",
        500U, 0U, &extra_id
    ) == DAK_DESKTOP_CAPACITY);
    assert(core.notifications[0].active == 1U);
    assert(dak_desktop_notification_dismiss(
        &core, &user, ids[0]
    ) == DAK_DESKTOP_OK);
}

static void test_event_queue_backpressure_is_atomic(void) {
    DakDesktopCore core;
    DakDesktopBounds bounds = make_bounds();
    DakDesktopPrincipal user = make_user(21U, USER_RIGHTS);
    DakDesktopWindowSpec spec = make_window(
        0U, DAK_DESKTOP_WINDOW_FLOATING, "Queue test"
    );
    uint64_t window_id = 0U;
    unsigned int index;

    assert(dak_desktop_core_init(&core, 4U, 1U, 1U, &bounds) ==
           DAK_DESKTOP_OK);
    assert(dak_desktop_window_create(&core, &user, &spec, &window_id) ==
           DAK_DESKTOP_OK);

    for (index = 0U; index < DAK_DESKTOP_MAX_EVENTS - 1U; ++index) {
        const int visible = (index % 2U) == 0U ? 0 : 1;
        assert(dak_desktop_window_set_visible(
            &core, &user, window_id, visible
        ) == DAK_DESKTOP_OK);
    }
    assert(core.event_count == DAK_DESKTOP_MAX_EVENTS);
    assert(core.windows[0].visible == 0U);
    assert(dak_desktop_window_set_visible(
        &core, &user, window_id, 1
    ) == DAK_DESKTOP_QUEUE_FULL);
    assert(core.windows[0].visible == 0U);
    assert(core.event_count == DAK_DESKTOP_MAX_EVENTS);
}

static void test_invalid_inputs_fail_closed(void) {
    DakDesktopCore core;
    DakDesktopBounds bounds = make_bounds();
    DakDesktopPrincipal user = make_user(31U, USER_RIGHTS);
    DakDesktopPrincipal forged = make_user(32U, UINT64_C(1) << 63U);
    DakDesktopWindowSpec spec = make_window(
        0U, DAK_DESKTOP_WINDOW_FLOATING, "Invalid"
    );
    uint64_t window_id = 0U;

    assert(dak_desktop_core_init(&core, 0U, 1U, 1U, &bounds) ==
           DAK_DESKTOP_INVALID_ARGUMENT);
    assert(dak_desktop_core_init(&core, 1U, 1U, 0U, &bounds) ==
           DAK_DESKTOP_INVALID_ARGUMENT);
    assert(dak_desktop_core_init(&core, 1U, 1U, 17U, &bounds) ==
           DAK_DESKTOP_INVALID_ARGUMENT);
    bounds.width = 200U;
    assert(dak_desktop_core_init(&core, 1U, 1U, 1U, &bounds) ==
           DAK_DESKTOP_INVALID_ARGUMENT);
    bounds = make_bounds();
    assert(dak_desktop_core_init(&core, 1U, 1U, 1U, &bounds) ==
           DAK_DESKTOP_OK);

    spec.workspace = 1U;
    assert(dak_desktop_window_create(&core, &user, &spec, &window_id) ==
           DAK_DESKTOP_INVALID_ARGUMENT);
    spec.workspace = 0U;
    spec.x = 1900;
    assert(dak_desktop_window_create(&core, &user, &spec, &window_id) ==
           DAK_DESKTOP_INVALID_ARGUMENT);
    spec = make_window(0U, DAK_DESKTOP_WINDOW_FLOATING, "");
    assert(dak_desktop_window_create(&core, &user, &spec, &window_id) ==
           DAK_DESKTOP_INVALID_ARGUMENT);
    spec = make_window(0U, DAK_DESKTOP_WINDOW_FLOATING, "Valid");
    assert(dak_desktop_window_create(&core, &forged, &spec, &window_id) ==
           DAK_DESKTOP_INVALID_ARGUMENT);
    spec = make_window(0U, DAK_DESKTOP_WINDOW_DIALOG, "Hidden modal");
    spec.visible = 0U;
    assert(dak_desktop_window_create(&core, &user, &spec, &window_id) ==
           DAK_DESKTOP_INVALID_ARGUMENT);

    assert(strcmp(dak_desktop_status_name(DAK_DESKTOP_QUEUE_FULL),
                  "queue-full") == 0);
}

int main(void) {
    test_initialization_and_window_lifecycle();
    test_session_lock_and_authenticated_unlock();
    test_notification_ownership_and_capacity();
    test_event_queue_backpressure_is_atomic();
    test_invalid_inputs_fail_closed();
    puts("DAK desktop core tests passed");
    return 0;
}
