#ifndef DAK_CAPABILITY_LEDGER_H
#define DAK_CAPABILITY_LEDGER_H

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CAPABILITY_LEDGER_VERSION 1u
#define DAK_CAPABILITY_MAX_SLOTS 64u
#define DAK_CAPABILITY_MAX_RESERVATIONS 64u
#define DAK_CAPABILITY_INVALID_SLOT UINT32_MAX

#define DAK_CAP_READ       (UINT64_C(1) << 0)
#define DAK_CAP_WRITE      (UINT64_C(1) << 1)
#define DAK_CAP_EXECUTE    (UINT64_C(1) << 2)
#define DAK_CAP_DELEGATE   (UINT64_C(1) << 3)
#define DAK_CAP_MANAGE     (UINT64_C(1) << 4)
#define DAK_CAP_OBSERVE    (UINT64_C(1) << 5)
#define DAK_CAP_SUBMIT     (UINT64_C(1) << 6)
#define DAK_CAP_INTERRUPT  (UINT64_C(1) << 7)
#define DAK_CAP_CONTROL    (UINT64_C(1) << 8)
#define DAK_CAP_RIGHTS_KNOWN (DAK_CAP_READ | DAK_CAP_WRITE | DAK_CAP_EXECUTE | \
                              DAK_CAP_DELEGATE | DAK_CAP_MANAGE | DAK_CAP_OBSERVE | \
                              DAK_CAP_SUBMIT | DAK_CAP_INTERRUPT | DAK_CAP_CONTROL)

typedef enum dak_capability_resource_type {
    DAK_RESOURCE_MEMORY = 1u,
    DAK_RESOURCE_MMIO = 2u,
    DAK_RESOURCE_PORT_IO = 3u,
    DAK_RESOURCE_DMA = 4u,
    DAK_RESOURCE_IRQ = 5u,
    DAK_RESOURCE_CPU_SET = 6u,
    DAK_RESOURCE_PROCESS = 7u,
    DAK_RESOURCE_THREAD = 8u,
    DAK_RESOURCE_IPC_ENDPOINT = 9u,
    DAK_RESOURCE_STORAGE = 10u,
    DAK_RESOURCE_DEVICE = 11u,
    DAK_RESOURCE_GRAPHICS = 12u,
    DAK_RESOURCE_AUDIO = 13u,
    DAK_RESOURCE_NETWORK = 14u,
    DAK_RESOURCE_POWER = 15u,
    DAK_RESOURCE_EVENT_STREAM = 16u,
    DAK_RESOURCE_CLOCK = 17u,
    DAK_RESOURCE_SERVICE = 18u,
    DAK_RESOURCE_CONFIG = 19u,
    DAK_RESOURCE_FIRMWARE = 20u,
    DAK_RESOURCE_MODULE = 21u,
    DAK_RESOURCE_DISPLAY = 22u,
    DAK_RESOURCE_INPUT = 23u,
    DAK_RESOURCE_CLIPBOARD = 24u,
    DAK_RESOURCE_NOTIFICATION = 25u,
    DAK_RESOURCE_SENSOR = 26u,
    DAK_RESOURCE_PACKAGE = 27u,
    DAK_RESOURCE_BACKUP = 28u,
    DAK_RESOURCE_ACCESSIBILITY = 29u,
    DAK_RESOURCE_BIOMETRIC = 30u,
    DAK_RESOURCE_FONT = 31u,
    DAK_RESOURCE_VIDEO = 32u,
    DAK_RESOURCE_DEBUG = 33u,
    DAK_RESOURCE_TELEMETRY = 34u,
    DAK_RESOURCE_VIRTUAL_MACHINE = 35u,
    DAK_RESOURCE_CONTAINER = 36u,
    DAK_RESOURCE_SMARTCARD = 37u,
    DAK_RESOURCE_CRYPTO = 38u
} dak_capability_resource_type;

typedef struct dak_capability_principal {
    uint64_t id;
    uint64_t generation;
} dak_capability_principal;

/*
 * A grant describes one object and one half-open resource range [begin, end).
 * A zero byte quota is legal for operation-only resources; operation quota is
 * always non-zero. expires_at is an exclusive logical/monotonic deadline.
 */
typedef struct dak_capability_grant {
    uint32_t resource_type;
    uint32_t reserved;
    uint64_t object_id;
    uint64_t object_generation;
    uint64_t rights;
    uint64_t range_begin;
    uint64_t range_end;
    uint64_t byte_quota;
    uint64_t operation_quota;
    uint64_t expires_at;
} dak_capability_grant;

/*
 * Handles are kernel-internal references, not cryptographic bearer tokens.
 * User-facing ABI must map these through a process-owned handle table.
 */
typedef struct dak_capability_handle {
    uint32_t slot;
    uint32_t reserved;
    uint64_t generation;
    uint64_t epoch;
} dak_capability_handle;

typedef struct dak_capability_ticket {
    uint32_t slot;
    uint32_t reserved;
    uint64_t generation;
    uint64_t epoch;
    uint64_t id;
} dak_capability_ticket;

typedef uint64_t (*dak_capability_irq_save_fn)(void *context);
typedef void (*dak_capability_irq_restore_fn)(void *context, uint64_t state);

typedef struct dak_capability_platform {
    void *context;
    dak_capability_irq_save_fn irq_save;
    dak_capability_irq_restore_fn irq_restore;
} dak_capability_platform;

typedef enum dak_capability_status {
    DAK_CAPABILITY_OK = 0,
    DAK_CAPABILITY_INVALID_ARGUMENT = -1,
    DAK_CAPABILITY_NOT_INITIALIZED = -2,
    DAK_CAPABILITY_ACCESS_DENIED = -3,
    DAK_CAPABILITY_STALE_HANDLE = -4,
    DAK_CAPABILITY_EPOCH_MISMATCH = -5,
    DAK_CAPABILITY_EXPIRED = -6,
    DAK_CAPABILITY_RESOURCE_MISMATCH = -7,
    DAK_CAPABILITY_SCOPE_MISMATCH = -8,
    DAK_CAPABILITY_QUOTA_EXCEEDED = -9,
    DAK_CAPABILITY_SEQUENCE_MISMATCH = -10,
    DAK_CAPABILITY_SEQUENCE_EXHAUSTED = -11,
    DAK_CAPABILITY_TABLE_FULL = -12,
    DAK_CAPABILITY_TICKET_INVALID = -13,
    DAK_CAPABILITY_OVERFLOW = -14,
    DAK_CAPABILITY_GENERATION_EXHAUSTED = -15
} dak_capability_status;

typedef enum dak_capability_slot_state {
    DAK_CAPABILITY_SLOT_EMPTY = 0u,
    DAK_CAPABILITY_SLOT_ACTIVE = 1u,
    DAK_CAPABILITY_SLOT_REVOKED = 2u,
    DAK_CAPABILITY_SLOT_RETIRED = 3u
} dak_capability_slot_state;

typedef struct dak_capability_slot {
    dak_capability_principal owner;
    dak_capability_grant grant;
    uint64_t generation;
    uint64_t epoch;
    uint64_t bytes_remaining;
    uint64_t bytes_reserved;
    uint64_t operations_remaining;
    uint64_t operations_reserved;
    uint64_t next_sequence;
    uint64_t parent_generation;
    uint32_t parent_slot;
    uint32_t state;
} dak_capability_slot;

typedef struct dak_capability_reservation {
    uint64_t id;
    uint64_t epoch;
    uint64_t generation;
    uint64_t bytes;
    uint32_t slot;
    uint32_t active;
} dak_capability_reservation;

typedef struct dak_capability_ledger {
    atomic_flag lock;
    dak_capability_platform platform;
    dak_capability_principal authority;
    uint64_t epoch;
    uint64_t next_ticket_id;
    uint32_t initialized;
    dak_capability_slot slots[DAK_CAPABILITY_MAX_SLOTS];
    dak_capability_reservation reservations[DAK_CAPABILITY_MAX_RESERVATIONS];
} dak_capability_ledger;

typedef struct dak_capability_view {
    dak_capability_principal owner;
    dak_capability_grant grant;
    uint64_t generation;
    uint64_t epoch;
    uint64_t bytes_remaining;
    uint64_t bytes_reserved;
    uint64_t operations_remaining;
    uint64_t operations_reserved;
    uint64_t next_sequence;
    uint32_t parent_slot;
    uint32_t active_children;
    uint32_t pending_reservations;
} dak_capability_view;

typedef struct dak_capability_ledger_stats {
    uint64_t epoch;
    uint64_t next_ticket_id;
    uint32_t active_slots;
    uint32_t active_reservations;
} dak_capability_ledger_stats;

/* irq_save/irq_restore must be supplied together or omitted together. */
dak_capability_status dak_capability_ledger_init(
    dak_capability_ledger *ledger,
    uint64_t initial_epoch,
    dak_capability_principal kernel_authority,
    const dak_capability_platform *platform
);

/* Root issuance is a kernel-only operation authenticated by kernel_authority. */
dak_capability_status dak_capability_issue_root(
    dak_capability_ledger *ledger,
    dak_capability_principal caller,
    dak_capability_principal owner,
    const dak_capability_grant *grant,
    uint64_t now,
    dak_capability_handle *out_handle
);

/* Delegation escrows child quotas from the parent and can only attenuate scope. */
dak_capability_status dak_capability_delegate(
    dak_capability_ledger *ledger,
    dak_capability_handle parent,
    dak_capability_principal delegator,
    dak_capability_principal child_owner,
    const dak_capability_grant *child_grant,
    uint64_t now,
    dak_capability_handle *out_handle
);

/*
 * Reserve is the admission point. sequence must equal the handle's next
 * sequence; a successful reserve advances it exactly once. range_bytes is
 * checked against the grant's half-open address range with overflow-safe math.
 */
dak_capability_status dak_capability_reserve(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_principal caller,
    uint64_t required_rights,
    uint32_t resource_type,
    uint64_t object_id,
    uint64_t object_generation,
    uint64_t range_begin,
    uint64_t range_bytes,
    uint64_t sequence,
    uint64_t now,
    dak_capability_ticket *out_ticket
);

/* Commit consumes actual_bytes and refunds unused reserved bytes. */
dak_capability_status dak_capability_commit(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket,
    dak_capability_principal caller,
    uint64_t actual_bytes
);

/* Abort restores the entire byte and operation reservation. */
dak_capability_status dak_capability_abort(
    dak_capability_ledger *ledger,
    dak_capability_ticket ticket,
    dak_capability_principal caller
);


/* One-shot bounded use. The ticket sequence is still consumed at reserve time. */
dak_capability_status dak_capability_consume(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_principal caller,
    uint64_t required_rights,
    uint32_t resource_type,
    uint64_t object_id,
    uint64_t object_generation,
    uint64_t range_begin,
    uint64_t reserved_bytes,
    uint64_t actual_bytes,
    uint64_t sequence,
    uint64_t now
);

/* The owner may revoke its own capability; descendants are revoked atomically. */
dak_capability_status dak_capability_revoke(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_principal caller,
    uint64_t now,
    uint32_t *revoked_count
);

dak_capability_status dak_capability_revoke_as_authority(
    dak_capability_ledger *ledger,
    dak_capability_principal caller,
    dak_capability_handle handle,
    uint64_t now,
    uint32_t *revoked_count
);

/* Expiry prevents new admission and reaps the entire affected delegation subtree. */
dak_capability_status dak_capability_reap_expired(
    dak_capability_ledger *ledger,
    uint64_t now,
    uint32_t *reaped_count
);

/* Only kernel authority may advance the epoch; all old handles/tickets die. */
dak_capability_status dak_capability_advance_epoch(
    dak_capability_ledger *ledger,
    dak_capability_principal caller,
    uint64_t expected_epoch,
    uint64_t next_epoch
);

/* Owner-only observation; this is not an authorization operation. */
dak_capability_status dak_capability_query(
    dak_capability_ledger *ledger,
    dak_capability_handle handle,
    dak_capability_principal caller,
    dak_capability_view *out_view
);

dak_capability_status dak_capability_ledger_get_stats(
    dak_capability_ledger *ledger,
    dak_capability_ledger_stats *out_stats
);

const char *dak_capability_status_name(dak_capability_status status);

#ifdef __cplusplus
}
#endif

#endif
