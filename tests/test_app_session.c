#include "app_session.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { \
    if (!(expr)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expr); \
        return 0; \
    } \
} while (0)

static const dak_app_session_principal kernel = {1u, 1u};
static const dak_app_session_principal owner = {10u, 4u};
static const dak_app_session_principal stranger = {11u, 1u};

static void no_op_irq_restore(void *context, uint64_t state) {
    (void)context;
    (void)state;
}

static int test_lifecycle_focus_suspend_and_close(void) {
    dak_app_session_manager manager;
    dak_app_session_handle session;
    dak_app_instance_handle first, second;
    dak_app_session_view session_view;
    dak_app_instance_view app_view;

    CHECK(dak_app_session_manager_init(&manager, 7u, kernel, NULL) == DAK_APP_SESSION_OK);
    CHECK(dak_app_session_open(&manager, owner, 10u, &session) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_attach(&manager, session, kernel, 100u, 1u,
        (dak_app_session_principal){1000u, 1u}, 2u, 11u, &first) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_attach(&manager, session, kernel, 200u, 1u,
        (dak_app_session_principal){2000u, 1u}, 1u, 12u, &second) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_mark_running(&manager, first, owner, 13u) == DAK_APP_SESSION_ACCESS_DENIED);
    CHECK(dak_app_instance_mark_running(&manager, first, kernel, 13u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_mark_running(&manager, second, kernel, 14u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_focus(&manager, first, owner, 15u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_focus(&manager, second, owner, 16u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_get(&manager, first, owner, &app_view) == DAK_APP_SESSION_OK);
    CHECK(app_view.state == DAK_APP_INSTANCE_BACKGROUND);
    CHECK(dak_app_instance_get(&manager, second, owner, &app_view) == DAK_APP_SESSION_OK);
    CHECK(app_view.state == DAK_APP_INSTANCE_RUNNING);
    CHECK(dak_app_instance_suspend(&manager, second, owner, 17u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_resume(&manager, second, owner, 18u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_focus(&manager, second, owner, 19u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_session_get(&manager, session, owner, &session_view) == DAK_APP_SESSION_OK);
    CHECK(session_view.foreground_app_id == 200u && session_view.active_apps == 2u);
    CHECK(dak_app_session_get(&manager, session, stranger, &session_view) == DAK_APP_SESSION_ACCESS_DENIED);

    CHECK(dak_app_session_close(&manager, session, owner, 20u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_session_get(&manager, session, owner, &session_view) == DAK_APP_SESSION_OK);
    CHECK(session_view.state == DAK_APP_SESSION_CLOSING && session_view.active_apps == 2u);
    CHECK(dak_app_instance_finish(&manager, first, kernel, DAK_APP_INSTANCE_EXITED, 0, 21u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_finish(&manager, second, kernel, DAK_APP_INSTANCE_EXITED, 0, 22u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_session_get(&manager, session, owner, &session_view) == DAK_APP_SESSION_OK);
    CHECK(session_view.state == DAK_APP_SESSION_CLOSED && session_view.active_apps == 0u);
    CHECK(dak_app_instance_focus(&manager, second, owner, 23u) == DAK_APP_SESSION_BAD_STATE);
    return 1;
}

static int test_restart_generation_and_limits(void) {
    dak_app_session_manager manager;
    dak_app_session_handle session;
    dak_app_instance_handle old_app, new_app;
    dak_app_instance_view view;
    CHECK(dak_app_session_manager_init(&manager, 3u, kernel, NULL) == DAK_APP_SESSION_OK);
    CHECK(dak_app_session_open(&manager, owner, 1u, &session) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_attach(&manager, session, kernel, 501u, 8u,
        (dak_app_session_principal){5010u, 1u}, 1u, 2u, &old_app) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_mark_running(&manager, old_app, kernel, 3u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_finish(&manager, old_app, kernel, DAK_APP_INSTANCE_CRASHED, -11, 4u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_restart(&manager, old_app, kernel,
        (dak_app_session_principal){5011u, 1u}, 5u, &new_app) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_get(&manager, old_app, owner, &view) == DAK_APP_SESSION_STALE_HANDLE);
    CHECK(dak_app_instance_get(&manager, new_app, owner, &view) == DAK_APP_SESSION_OK);
    CHECK(view.app_id == 501u && view.app_generation == 9u &&
        view.restart_count == 1u && view.state == DAK_APP_INSTANCE_STARTING);
    CHECK(dak_app_instance_finish(&manager, new_app, kernel, DAK_APP_INSTANCE_FAILED, -2, 6u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_restart(&manager, new_app, kernel,
        (dak_app_session_principal){5012u, 1u}, 7u, &old_app) == DAK_APP_SESSION_RESTART_LIMIT);
    return 1;
}

static int test_event_backpressure_is_transactional(void) {
    dak_app_session_manager manager;
    dak_app_session_handle sessions[DAK_APP_SESSION_MAX_SESSIONS];
    dak_app_instance_handle apps[DAK_APP_SESSION_MAX_APPS];
    uint32_t index;
    dak_app_session_event event;
    CHECK(dak_app_session_manager_init(&manager, 1u, kernel, NULL) == DAK_APP_SESSION_OK);
    for (index = 0u; index < DAK_APP_SESSION_MAX_SESSIONS; ++index) {
        dak_app_session_principal user = {100u + index, 1u};
        CHECK(dak_app_session_open(&manager, user, (uint64_t)index + 1u,
            &sessions[index]) == DAK_APP_SESSION_OK);
    }
    for (index = 0u; index < DAK_APP_SESSION_MAX_APPS - DAK_APP_SESSION_MAX_SESSIONS; ++index) {
        uint32_t session_index = index % DAK_APP_SESSION_MAX_SESSIONS;
        CHECK(dak_app_instance_attach(&manager, sessions[session_index], kernel,
            1000u + index, 1u, (dak_app_session_principal){5000u + index, 1u},
            0u, 100u + index, &apps[index]) == DAK_APP_SESSION_OK);
    }
    CHECK(manager.event_count == DAK_APP_SESSION_EVENT_CAPACITY);
    {
        dak_app_instance_view before, after;
        CHECK(dak_app_instance_get(&manager, apps[0], kernel, &before) == DAK_APP_SESSION_OK);
        CHECK(dak_app_instance_mark_running(&manager, apps[0], kernel, 200u) ==
            DAK_APP_SESSION_EVENT_QUEUE_FULL);
        CHECK(dak_app_instance_get(&manager, apps[0], kernel, &after) == DAK_APP_SESSION_OK);
        CHECK(after.state == before.state && after.changed_at == before.changed_at);
    }
    CHECK(dak_app_session_event_peek(&manager, &event) == DAK_APP_SESSION_OK);
    CHECK(event.type == DAK_APP_EVENT_SESSION_OPENED && event.sequence == 1u);
    CHECK(dak_app_session_event_ack(&manager, event.sequence + 1u) == DAK_APP_SESSION_BAD_STATE);
    CHECK(dak_app_session_event_ack(&manager, event.sequence) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_mark_running(&manager, apps[0], kernel, 200u) == DAK_APP_SESSION_OK);
    return 1;
}

static int test_rejects_stale_duplicate_and_invalid_authority(void) {
    dak_app_session_manager manager;
    dak_app_session_handle session, replacement;
    dak_app_instance_handle app, duplicate;
    dak_app_session_view view;
    dak_app_session_platform invalid_platform = {NULL, NULL, no_op_irq_restore};
    CHECK(dak_app_session_manager_init(&manager, 1u, kernel, &invalid_platform) ==
        DAK_APP_SESSION_INVALID_ARGUMENT);
    CHECK(dak_app_session_manager_init(&manager, 1u, kernel, NULL) == DAK_APP_SESSION_OK);
    CHECK(dak_app_session_open(&manager, owner, 1u, &session) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_attach(&manager, session, stranger, 1u, 1u,
        (dak_app_session_principal){900u, 1u}, 0u, 2u, &app) == DAK_APP_SESSION_ACCESS_DENIED);
    CHECK(dak_app_instance_attach(&manager, session, kernel, 1u, 1u,
        (dak_app_session_principal){900u, 1u}, 0u, 2u, &app) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_attach(&manager, session, kernel, 2u, 1u,
        (dak_app_session_principal){900u, 1u}, 0u, 3u, &duplicate) == DAK_APP_SESSION_DUPLICATE_PROCESS);
    CHECK(dak_app_session_close(&manager, session, owner, 4u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_instance_finish(&manager, app, kernel, DAK_APP_INSTANCE_EXITED, 0, 5u) == DAK_APP_SESSION_OK);
    CHECK(dak_app_session_open(&manager, owner, 6u, &replacement) == DAK_APP_SESSION_OK);
    CHECK(replacement.generation != session.generation);
    CHECK(dak_app_session_get(&manager, session, owner, &view) == DAK_APP_SESSION_STALE_HANDLE);
    return 1;
}

static int test_monotonic_event_clock_and_state_names(void) {
    dak_app_session_manager manager;
    dak_app_session_handle session;
    CHECK(dak_app_session_manager_init(&manager, 2u, kernel, NULL) == DAK_APP_SESSION_OK);
    CHECK(dak_app_session_open(&manager, owner, 10u, &session) == DAK_APP_SESSION_OK);
    CHECK(dak_app_session_open(&manager, stranger, 9u, &session) == DAK_APP_SESSION_INVALID_ARGUMENT);
    CHECK(strcmp(dak_app_instance_state_name(DAK_APP_INSTANCE_SUSPENDED), "suspended") == 0);
    return 1;
}

int main(void) {
    if (!test_lifecycle_focus_suspend_and_close() ||
        !test_restart_generation_and_limits() ||
        !test_event_backpressure_is_transactional() ||
        !test_rejects_stale_duplicate_and_invalid_authority() ||
        !test_monotonic_event_clock_and_state_names()) return 1;
    puts("DAK kernel application session tests passed");
    return 0;
}
