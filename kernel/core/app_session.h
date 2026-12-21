#ifndef DAK_APP_SESSION_H
#define DAK_APP_SESSION_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_APP_SESSION_ABI_VERSION 1u
#define DAK_APP_SESSION_MAX_SESSIONS 16u
#define DAK_APP_SESSION_MAX_APPS 64u
#define DAK_APP_SESSION_EVENT_CAPACITY 64u
#define DAK_APP_SESSION_MAX_RESTARTS 8u
#define DAK_APP_SESSION_INVALID_SLOT UINT32_MAX

typedef struct dak_app_session_principal {
    uint64_t id;
    uint64_t generation;
} dak_app_session_principal;

typedef struct dak_app_session_handle {
    uint32_t slot;
    uint32_t reserved;
    uint64_t generation;
    uint64_t epoch;
} dak_app_session_handle;

typedef struct dak_app_instance_handle {
    uint32_t slot;
    uint32_t reserved;
    uint64_t generation;
    uint64_t epoch;
} dak_app_instance_handle;

typedef enum dak_app_session_state {
    DAK_APP_SESSION_UNUSED = 0u,
    DAK_APP_SESSION_ACTIVE = 1u,
    DAK_APP_SESSION_CLOSING = 2u,
    DAK_APP_SESSION_CLOSED = 3u
} dak_app_session_state;

typedef enum dak_app_instance_state {
    DAK_APP_INSTANCE_UNUSED = 0u,
    DAK_APP_INSTANCE_STARTING = 1u,
    DAK_APP_INSTANCE_RUNNING = 2u,
    DAK_APP_INSTANCE_BACKGROUND = 3u,
    DAK_APP_INSTANCE_SUSPENDED = 4u,
    DAK_APP_INSTANCE_STOPPING = 5u,
    DAK_APP_INSTANCE_EXITED = 6u,
    DAK_APP_INSTANCE_CRASHED = 7u,
    DAK_APP_INSTANCE_FAILED = 8u
} dak_app_instance_state;

typedef enum dak_app_session_event_type {
    DAK_APP_EVENT_SESSION_OPENED = 1u,
    DAK_APP_EVENT_SESSION_CLOSING = 2u,
    DAK_APP_EVENT_SESSION_CLOSED = 3u,
    DAK_APP_EVENT_APP_ATTACHED = 4u,
    DAK_APP_EVENT_APP_RUNNING = 5u,
    DAK_APP_EVENT_APP_FOCUSED = 6u,
    DAK_APP_EVENT_APP_BACKGROUNDED = 7u,
    DAK_APP_EVENT_APP_SUSPENDED = 8u,
    DAK_APP_EVENT_APP_RESUMED = 9u,
    DAK_APP_EVENT_APP_STOPPING = 10u,
    DAK_APP_EVENT_APP_EXITED = 11u,
    DAK_APP_EVENT_APP_CRASHED = 12u,
    DAK_APP_EVENT_APP_FAILED = 13u,
    DAK_APP_EVENT_APP_RESTARTED = 14u
} dak_app_session_event_type;

typedef enum dak_app_session_status {
    DAK_APP_SESSION_OK = 0,
    DAK_APP_SESSION_INVALID_ARGUMENT = -1,
    DAK_APP_SESSION_NOT_INITIALIZED = -2,
    DAK_APP_SESSION_ACCESS_DENIED = -3,
    DAK_APP_SESSION_STALE_HANDLE = -4,
    DAK_APP_SESSION_TABLE_FULL = -5,
    DAK_APP_SESSION_BAD_STATE = -6,
    DAK_APP_SESSION_EVENT_QUEUE_FULL = -7,
    DAK_APP_SESSION_SEQUENCE_EXHAUSTED = -8,
    DAK_APP_SESSION_GENERATION_EXHAUSTED = -9,
    DAK_APP_SESSION_RESTART_LIMIT = -10,
    DAK_APP_SESSION_DUPLICATE_PROCESS = -11,
    DAK_APP_SESSION_NOT_FOUND = -12
} dak_app_session_status;

typedef uint64_t (*dak_app_session_irq_save_fn)(void *context);
typedef void (*dak_app_session_irq_restore_fn)(void *context, uint64_t state);

typedef struct dak_app_session_platform {
    void *context;
    dak_app_session_irq_save_fn irq_save;
    dak_app_session_irq_restore_fn irq_restore;
} dak_app_session_platform;

typedef struct dak_app_session_record {
    uint64_t id;
    uint64_t generation;
    dak_app_session_principal owner;
    uint64_t started_at;
    uint64_t closed_at;
    uint64_t foreground_generation;
    uint32_t foreground_slot;
    uint32_t active_apps;
    uint32_t state;
    uint32_t reserved;
} dak_app_session_record;

typedef struct dak_app_instance_record {
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t app_id;
    uint64_t app_generation;
    dak_app_session_principal process;
    uint64_t started_at;
    uint64_t changed_at;
    int64_t exit_code;
    uint32_t session_slot;
    uint32_t restart_count;
    uint32_t restart_limit;
    uint32_t state;
    uint64_t record_generation;
    uint32_t used;
    uint32_t reserved;
} dak_app_instance_record;

typedef struct dak_app_session_event {
    uint64_t sequence;
    uint64_t monotonic_ticks;
    uint64_t session_id;
    uint64_t session_generation;
    uint64_t app_id;
    uint64_t app_generation;
    uint64_t process_id;
    uint64_t process_generation;
    int64_t exit_code;
    uint32_t type;
    uint32_t state;
} dak_app_session_event;

typedef struct dak_app_session_view {
    uint64_t id;
    uint64_t generation;
    dak_app_session_principal owner;
    uint64_t started_at;
    uint64_t closed_at;
    uint64_t foreground_app_id;
    uint64_t foreground_app_generation;
    uint32_t active_apps;
    uint32_t state;
} dak_app_session_view;

typedef struct dak_app_instance_view {
    uint64_t session_id;
    uint64_t app_id;
    uint64_t app_generation;
    dak_app_session_principal process;
    uint64_t started_at;
    uint64_t changed_at;
    int64_t exit_code;
    uint32_t state;
    uint32_t restart_count;
    uint32_t restart_limit;
} dak_app_instance_view;

typedef struct dak_app_session_manager {
    atomic_flag lock;
    dak_app_session_platform platform;
    dak_app_session_principal kernel_authority;
    uint64_t epoch;
    uint64_t next_session_id;
    uint64_t next_event_sequence;
    uint64_t last_event_ticks;
    uint32_t initialized;
    uint32_t event_head;
    uint32_t event_count;
    dak_app_session_record sessions[DAK_APP_SESSION_MAX_SESSIONS];
    dak_app_instance_record apps[DAK_APP_SESSION_MAX_APPS];
    dak_app_session_event events[DAK_APP_SESSION_EVENT_CAPACITY];
} dak_app_session_manager;

/* irq callbacks are optional but must be supplied as a pair. All storage is
   embedded in the manager: this API never allocates and never overwrites events. */
dak_app_session_status dak_app_session_manager_init(
    dak_app_session_manager *manager,
    uint64_t epoch,
    dak_app_session_principal kernel_authority,
    const dak_app_session_platform *platform
);

dak_app_session_status dak_app_session_open(
    dak_app_session_manager *manager,
    dak_app_session_principal owner,
    uint64_t now,
    dak_app_session_handle *out_session
);

dak_app_session_status dak_app_session_close(
    dak_app_session_manager *manager,
    dak_app_session_handle session,
    dak_app_session_principal actor,
    uint64_t now
);

dak_app_session_status dak_app_session_get(
    dak_app_session_manager *manager,
    dak_app_session_handle session,
    dak_app_session_principal actor,
    dak_app_session_view *out_view
);

dak_app_session_status dak_app_instance_attach(
    dak_app_session_manager *manager,
    dak_app_session_handle session,
    dak_app_session_principal supervisor,
    uint64_t app_id,
    uint64_t app_generation,
    dak_app_session_principal process,
    uint32_t restart_limit,
    uint64_t now,
    dak_app_instance_handle *out_app
);

dak_app_session_status dak_app_instance_mark_running(
    dak_app_session_manager *manager,
    dak_app_instance_handle app,
    dak_app_session_principal actor,
    uint64_t now
);

dak_app_session_status dak_app_instance_focus(
    dak_app_session_manager *manager,
    dak_app_instance_handle app,
    dak_app_session_principal actor,
    uint64_t now
);

dak_app_session_status dak_app_instance_background(
    dak_app_session_manager *manager,
    dak_app_instance_handle app,
    dak_app_session_principal actor,
    uint64_t now
);

dak_app_session_status dak_app_instance_suspend(
    dak_app_session_manager *manager,
    dak_app_instance_handle app,
    dak_app_session_principal actor,
    uint64_t now
);

dak_app_session_status dak_app_instance_resume(
    dak_app_session_manager *manager,
    dak_app_instance_handle app,
    dak_app_session_principal actor,
    uint64_t now
);

dak_app_session_status dak_app_instance_request_stop(
    dak_app_session_manager *manager,
    dak_app_instance_handle app,
    dak_app_session_principal actor,
    uint64_t now
);

dak_app_session_status dak_app_instance_finish(
    dak_app_session_manager *manager,
    dak_app_instance_handle app,
    dak_app_session_principal supervisor,
    dak_app_instance_state outcome,
    int64_t exit_code,
    uint64_t now
);

dak_app_session_status dak_app_instance_restart(
    dak_app_session_manager *manager,
    dak_app_instance_handle old_app,
    dak_app_session_principal supervisor,
    dak_app_session_principal new_process,
    uint64_t now,
    dak_app_instance_handle *out_new_app
);

dak_app_session_status dak_app_instance_get(
    dak_app_session_manager *manager,
    dak_app_instance_handle app,
    dak_app_session_principal actor,
    dak_app_instance_view *out_view
);

dak_app_session_status dak_app_session_event_peek(
    dak_app_session_manager *manager,
    dak_app_session_event *out_event
);

dak_app_session_status dak_app_session_event_ack(
    dak_app_session_manager *manager,
    uint64_t expected_sequence
);

const char *dak_app_session_status_name(dak_app_session_status status);
const char *dak_app_instance_state_name(dak_app_instance_state state);

#ifdef __cplusplus
}
#endif
#endif
