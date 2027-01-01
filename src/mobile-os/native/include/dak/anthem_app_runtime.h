#ifndef DAK_ANTHEM_APP_RUNTIME_H
#define DAK_ANTHEM_APP_RUNTIME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ANTHEM_APP_RUNTIME_MAX_APPS 64u
#define ANTHEM_APP_ID_CAPACITY 48u
#define ANTHEM_APP_CAPABILITY_MASK UINT32_C(0x0000FFFF)

typedef enum anthem_app_result {
    ANTHEM_APP_OK = 0,
    ANTHEM_APP_ERR_NULL,
    ANTHEM_APP_ERR_INVALID_ARGUMENT,
    ANTHEM_APP_ERR_INVALID_ID,
    ANTHEM_APP_ERR_CAPACITY,
    ANTHEM_APP_ERR_DUPLICATE,
    ANTHEM_APP_ERR_NOT_FOUND,
    ANTHEM_APP_ERR_DENIED,
    ANTHEM_APP_ERR_STATE,
    ANTHEM_APP_ERR_STALE_TICKET
} anthem_app_result_t;

typedef enum anthem_app_state {
    ANTHEM_APP_STATE_EMPTY = 0,
    ANTHEM_APP_STATE_STOPPED,
    ANTHEM_APP_STATE_STARTING,
    ANTHEM_APP_STATE_RUNNING,
    ANTHEM_APP_STATE_SUSPENDED,
    ANTHEM_APP_STATE_CRASHED
} anthem_app_state_t;

typedef struct anthem_app_manifest_v1 {
    char id[ANTHEM_APP_ID_CAPACITY];
    uint32_t required_capabilities;
    uint32_t optional_capabilities;
} anthem_app_manifest_v1;

typedef struct anthem_app_slot_v1 {
    char id[ANTHEM_APP_ID_CAPACITY];
    uint32_t state;
    uint32_t generation;
    uint32_t required_capabilities;
    uint32_t optional_capabilities;
    uint32_t granted_capabilities;
    uint64_t session_epoch;
    bool occupied;
} anthem_app_slot_v1;

typedef struct anthem_app_runtime_v1 {
    anthem_app_slot_v1 slots[ANTHEM_APP_RUNTIME_MAX_APPS];
} anthem_app_runtime_v1;

typedef struct anthem_app_ticket_v1 {
    uint32_t slot;
    uint32_t generation;
    uint64_t session_epoch;
} anthem_app_ticket_v1;

typedef struct anthem_app_snapshot_v1 {
    char id[ANTHEM_APP_ID_CAPACITY];
    uint32_t state;
    uint32_t generation;
    uint32_t required_capabilities;
    uint32_t optional_capabilities;
    uint32_t granted_capabilities;
    uint64_t session_epoch;
} anthem_app_snapshot_v1;

/*
 * Fixed-capacity, allocation-free admission and lifecycle state machine.
 * The caller must serialize access with the owning kernel/service lock.
 * This module does not create processes, schedule threads or grant kernel
 * capabilities; a trusted process host must perform those operations and
 * acknowledge them through the ticketed transitions below.
 */
void anthem_app_runtime_init(anthem_app_runtime_v1 *runtime);

anthem_app_result_t anthem_app_runtime_register(
    anthem_app_runtime_v1 *runtime,
    const anthem_app_manifest_v1 *manifest,
    uint32_t *out_slot);

anthem_app_result_t anthem_app_runtime_request_launch(
    anthem_app_runtime_v1 *runtime,
    uint32_t slot,
    uint32_t granted_capabilities,
    bool user_confirmed,
    uint64_t session_epoch,
    anthem_app_ticket_v1 *out_ticket);

anthem_app_result_t anthem_app_runtime_mark_running(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket);

anthem_app_result_t anthem_app_runtime_suspend(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket);

anthem_app_result_t anthem_app_runtime_resume(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket,
    uint32_t granted_capabilities,
    uint64_t session_epoch);

anthem_app_result_t anthem_app_runtime_revoke(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket,
    uint32_t remaining_capabilities);

anthem_app_result_t anthem_app_runtime_mark_crashed(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket);

/*
 * Call stop only after the trusted process host has confirmed process exit.
 * The policy model never pretends that changing a state kills a process.
 */
anthem_app_result_t anthem_app_runtime_mark_stopped(
    anthem_app_runtime_v1 *runtime,
    anthem_app_ticket_v1 ticket);

anthem_app_result_t anthem_app_runtime_snapshot(
    const anthem_app_runtime_v1 *runtime,
    uint32_t slot,
    anthem_app_snapshot_v1 *out_snapshot);

#ifdef __cplusplus
}
#endif

#endif
