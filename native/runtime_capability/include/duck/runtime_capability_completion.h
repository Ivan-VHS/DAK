#ifndef DUCK_RUNTIME_CAPABILITY_COMPLETION_H
#define DUCK_RUNTIME_CAPABILITY_COMPLETION_H

#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
#include <atomic>
typedef std::atomic_flag duck_rcc_atomic_flag;
#else
#include <stdatomic.h>
typedef atomic_flag duck_rcc_atomic_flag;
#endif

#include "event_journal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_RCC_MAX_TASKS 128u
#define DUCK_RCC_MAX_DEVICES 256u
#define DUCK_RCC_MAX_DEVICE_OPERATIONS 32u
#define DUCK_RCC_MAX_REQUIRED_CAPABILITIES 16u
#define DUCK_RCC_MAX_MODULES 128u
#define DUCK_RCC_REQUEST_ID_CAP 64u
#define DUCK_RCC_FEATURE_ID_CAP 128u
#define DUCK_RCC_DEVICE_ID_CAP 128u
#define DUCK_RCC_NAME_CAP 96u
#define DUCK_RCC_OPERATION_CAP 80u
#define DUCK_RCC_VERSION_CAP 32u
#define DUCK_RCC_MODULE_ID_CAP 96u
#define DUCK_RCC_DIGEST_CAP 65u
#define DUCK_RCC_BACKEND_ID_CAP 64u
#define DUCK_RCC_SANDBOX_PROFILE_CAP 64u
#define DUCK_RCC_SUBSYSTEM_ID 0x524343u
#define DUCK_RCC_JOURNAL_RECORDS 512u

typedef enum duck_rcc_status {
    DUCK_RCC_OK = 0,
    DUCK_RCC_EXISTING_REQUEST,
    DUCK_RCC_INVALID_ARGUMENT,
    DUCK_RCC_INVALID_REQUEST,
    DUCK_RCC_INVALID_STATE,
    DUCK_RCC_INVALID_TRANSITION,
    DUCK_RCC_NOT_FOUND,
    DUCK_RCC_CONFLICT,
    DUCK_RCC_CAPACITY,
    DUCK_RCC_STALE_GENERATION,
    DUCK_RCC_AUDIT_FULL,
    DUCK_RCC_DEVICE_UNAVAILABLE,
    DUCK_RCC_OPERATION_UNAVAILABLE,
    DUCK_RCC_MODULE_NOT_VERIFIED,
    DUCK_RCC_MODULE_BUSY,
    DUCK_RCC_MODULE_NOT_FOUND,
    DUCK_RCC_GENERATION_EXHAUSTED
} duck_rcc_status;

typedef enum duck_rcc_layer {
    DUCK_RCC_LAYER_INVALID = 0,
    DUCK_RCC_LAYER_USERLAND = 1,
    DUCK_RCC_LAYER_KERNEL = 2,
    DUCK_RCC_LAYER_DRIVER = 3,
    DUCK_RCC_LAYER_FIRMWARE = 4,
    DUCK_RCC_LAYER_ABI = 5
} duck_rcc_layer;

typedef enum duck_rcc_task_state {
    DUCK_RCC_TASK_INVALID = 0,
    DUCK_RCC_TASK_REQUESTED,
    DUCK_RCC_TASK_RESOLVING,
    DUCK_RCC_TASK_REUSED,
    DUCK_RCC_TASK_CONTRACTING,
    DUCK_RCC_TASK_AWAITING_CLARIFICATION,
    DUCK_RCC_TASK_GENERATING,
    DUCK_RCC_TASK_BUILDING,
    DUCK_RCC_TASK_VERIFYING,
    DUCK_RCC_TASK_AWAITING_APPROVAL,
    DUCK_RCC_TASK_STAGING,
    DUCK_RCC_TASK_ACTIVE,
    DUCK_RCC_TASK_BLOCKED,
    DUCK_RCC_TASK_CANCELLED,
    DUCK_RCC_TASK_ROLLED_BACK
} duck_rcc_task_state;

typedef enum duck_rcc_device_state {
    DUCK_RCC_DEVICE_UNKNOWN = 0,
    DUCK_RCC_DEVICE_DISCOVERED,
    DUCK_RCC_DEVICE_BOUND,
    DUCK_RCC_DEVICE_DEGRADED,
    DUCK_RCC_DEVICE_OFFLINE
} duck_rcc_device_state;

typedef enum duck_rcc_device_class {
    DUCK_RCC_CLASS_UNKNOWN = 0,
    DUCK_RCC_CLASS_AUDIO,
    DUCK_RCC_CLASS_INPUT,
    DUCK_RCC_CLASS_DISPLAY,
    DUCK_RCC_CLASS_COMPUTE,
    DUCK_RCC_CLASS_NETWORK,
    DUCK_RCC_CLASS_STORAGE,
    DUCK_RCC_CLASS_POWER,
    DUCK_RCC_CLASS_SENSOR,
    DUCK_RCC_CLASS_USB,
    DUCK_RCC_CLASS_PCI,
    DUCK_RCC_CLASS_PLATFORM,
    DUCK_RCC_CLASS_APPLICATION_SERVICE
} duck_rcc_device_class;

typedef struct duck_rcc_budget {
    uint64_t max_memory_bytes;
    uint32_t max_cpu_ms;
    uint32_t deadline_ms;
    uint64_t max_output_bytes;
} duck_rcc_budget;

typedef struct duck_rcc_request {
    char request_id[DUCK_RCC_REQUEST_ID_CAP];
    char feature_id[DUCK_RCC_FEATURE_ID_CAP];
    char target_device_id[DUCK_RCC_DEVICE_ID_CAP];
    uint64_t target_device_generation;
    char contract_version[DUCK_RCC_VERSION_CAP];
    duck_rcc_layer target_layer;
    duck_rcc_budget budget;
    uint8_t required_capability_count;
    char required_capabilities[DUCK_RCC_MAX_REQUIRED_CAPABILITIES][DUCK_RCC_OPERATION_CAP];
} duck_rcc_request;

typedef struct duck_rcc_task {
    uint64_t task_id;
    uint64_t generation;
    uint64_t created_ticks;
    uint64_t updated_ticks;
    uint64_t deadline_ticks;
    duck_rcc_task_state state;
    duck_rcc_status last_status;
    duck_rcc_request request;
} duck_rcc_task;

typedef struct duck_rcc_device {
    char instance_id[DUCK_RCC_DEVICE_ID_CAP];
    char display_name[DUCK_RCC_NAME_CAP];
    char provider_id[DUCK_RCC_BACKEND_ID_CAP];
    duck_rcc_device_class device_class;
    duck_rcc_device_state state;
    uint64_t generation;
    uint64_t revision;
    uint8_t operation_count;
    char operations[DUCK_RCC_MAX_DEVICE_OPERATIONS][DUCK_RCC_OPERATION_CAP];
} duck_rcc_device;

typedef struct duck_rcc_module_receipt {
    char feature_id[DUCK_RCC_FEATURE_ID_CAP];
    char module_id[DUCK_RCC_MODULE_ID_CAP];
    char abi_version[DUCK_RCC_VERSION_CAP];
    char artifact_digest[DUCK_RCC_DIGEST_CAP];
    char backend_id[DUCK_RCC_BACKEND_ID_CAP];
    char sandbox_profile_id[DUCK_RCC_SANDBOX_PROFILE_CAP];
    uint64_t module_handle;
    uint64_t new_generation;
    uint8_t userland_only;
    uint8_t contract_verified;
    uint8_t provenance_verified;
    uint8_t sandbox_verified;
    uint8_t network_disabled;
    uint8_t tests_passed;
    uint8_t capability_grants_verified;
    uint8_t user_approved;
    uint8_t rollback_ready;
} duck_rcc_module_receipt;

/* Registered once at trusted supervisor startup; verifies artifact/provenance and sandbox evidence. */
typedef int (*duck_rcc_module_receipt_verifier)(
    const duck_rcc_module_receipt *receipt,
    void *context
);

typedef struct duck_rcc_module_slot {
    char feature_id[DUCK_RCC_FEATURE_ID_CAP];
    char active_module_id[DUCK_RCC_MODULE_ID_CAP];
    char active_digest[DUCK_RCC_DIGEST_CAP];
    uint64_t active_handle;
    uint64_t active_generation;
    uint32_t active_leases;
    char previous_module_id[DUCK_RCC_MODULE_ID_CAP];
    char previous_digest[DUCK_RCC_DIGEST_CAP];
    uint64_t previous_handle;
    uint64_t previous_generation;
    uint32_t previous_leases;
    uint8_t occupied;
} duck_rcc_module_slot;

typedef struct duck_rcc_runtime {
    duck_rcc_task tasks[DUCK_RCC_MAX_TASKS];
    size_t task_count;
    uint64_t next_task_id;
    uint64_t next_task_generation;
    duck_rcc_device devices[DUCK_RCC_MAX_DEVICES];
    size_t device_count;
    uint64_t inventory_revision;
    duck_rcc_module_slot modules[DUCK_RCC_MAX_MODULES];
    size_t module_count;
    dak_event_journal journal;
    dak_event_record journal_storage[DUCK_RCC_JOURNAL_RECORDS];
    duck_rcc_atomic_flag lock;
} duck_rcc_runtime;

/* Caller-owned storage, bounded state and audit journal; performs no I/O or allocation. */
duck_rcc_status duck_rcc_runtime_init(duck_rcc_runtime *runtime);

/* The verifier is set once, before work begins, by the trusted RCC supervisor. */
duck_rcc_status duck_rcc_runtime_set_receipt_verifier(
    duck_rcc_runtime *runtime,
    duck_rcc_module_receipt_verifier verifier,
    void *context
);

/* Stable, idempotent submission. A repeated request ID returns the existing task. */
duck_rcc_status duck_rcc_submit(
    duck_rcc_runtime *runtime,
    const duck_rcc_request *request,
    uint64_t now_ticks,
    uint64_t *task_id,
    uint64_t *task_generation
);

/* Compare-and-transition: stale state/generation updates never overwrite newer work. */
duck_rcc_status duck_rcc_transition(
    duck_rcc_runtime *runtime,
    uint64_t task_id,
    uint64_t task_generation,
    duck_rcc_task_state expected_state,
    duck_rcc_task_state next_state,
    uint64_t now_ticks,
    duck_rcc_status reason
);

duck_rcc_status duck_rcc_cancel(
    duck_rcc_runtime *runtime,
    uint64_t task_id,
    uint64_t task_generation,
    uint64_t now_ticks
);

duck_rcc_status duck_rcc_task_get(
    duck_rcc_runtime *runtime,
    uint64_t task_id,
    duck_rcc_task *task_out
);

size_t duck_rcc_task_list(
    duck_rcc_runtime *runtime,
    duck_rcc_task *tasks_out,
    size_t capacity
);

/* Only terminal tasks can be forgotten; their audit receipts remain in the journal. */
duck_rcc_status duck_rcc_task_forget(
    duck_rcc_runtime *runtime,
    uint64_t task_id,
    uint64_t task_generation
);

/* Replace inventory as one revision-checked snapshot produced by trusted platform adapters. */
duck_rcc_status duck_rcc_inventory_replace(
    duck_rcc_runtime *runtime,
    const duck_rcc_device *devices,
    size_t device_count,
    uint64_t expected_revision,
    uint64_t *new_revision
);

duck_rcc_status duck_rcc_inventory_device_get(
    duck_rcc_runtime *runtime,
    const char *instance_id,
    duck_rcc_device *device_out
);

size_t duck_rcc_inventory_list(
    duck_rcc_runtime *runtime,
    duck_rcc_device *devices_out,
    size_t capacity
);

int duck_rcc_inventory_supports(
    duck_rcc_runtime *runtime,
    const char *instance_id,
    uint64_t device_generation,
    const char *operation_id
);

/*
 * Module activation is a supervisor-only commit operation. The caller must be
 * a trusted host adapter that has actually compiled the artifact in isolation,
 * verified provenance/ABI/tests/capabilities, performed the health check and
 * obtained approval. These fields are evidence returned by that trusted
 * adapter; callers reachable by ordinary applications must not invoke this API.
 */
duck_rcc_status duck_rcc_module_activate(
    duck_rcc_runtime *runtime,
    const duck_rcc_module_receipt *receipt,
    uint64_t expected_active_generation,
    uint64_t now_ticks,
    uint64_t *retired_previous_handle
);

duck_rcc_status duck_rcc_module_acquire(
    duck_rcc_runtime *runtime,
    const char *feature_id,
    uint64_t *module_handle,
    uint64_t *module_generation
);

duck_rcc_status duck_rcc_module_release(
    duck_rcc_runtime *runtime,
    const char *feature_id,
    uint64_t module_generation
);

/* Returns the previous handle only after all users of that generation have left. */
duck_rcc_status duck_rcc_module_retire_previous(
    duck_rcc_runtime *runtime,
    const char *feature_id,
    uint64_t *retired_handle
);

/* Atomically restores the previous generation; the caller unloads the failed one later. */
duck_rcc_status duck_rcc_module_rollback(
    duck_rcc_runtime *runtime,
    const char *feature_id,
    uint64_t expected_active_generation,
    uint64_t now_ticks,
    uint64_t *failed_handle
);

duck_rcc_task_state duck_rcc_next_state(
    duck_rcc_task_state current_state,
    const char *event_name
);

const char *duck_rcc_status_name(duck_rcc_status status);
const char *duck_rcc_task_state_name(duck_rcc_task_state state);

#ifdef __cplusplus
}
#endif
#endif
