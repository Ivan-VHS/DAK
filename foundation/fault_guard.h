#ifndef DAK_FAULT_GUARD_H
#define DAK_FAULT_GUARD_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_FAULT_GUARD_VERSION 1u
#define DAK_FAULT_GUARD_HISTORY_CAPACITY 32u
#define DAK_FAULT_GUARD_MAX_WINDOW_TICKS UINT64_C(3600000)
#define DAK_FAULT_GUARD_MAX_BACKOFF_TICKS UINT64_C(300000)

/* Error namespaces stay distinct: equal numeric values may have different meanings. */
typedef enum dak_fault_code_namespace {
    DAK_FAULT_NS_UNKNOWN = 0,
    DAK_FAULT_NS_WINDOWS_BUGCHECK = 1,
    DAK_FAULT_NS_WINDOWS_HRESULT = 2,
    DAK_FAULT_NS_WINDOWS_NTSTATUS = 3,
    DAK_FAULT_NS_WINDOWS_SETUP = 4,
    DAK_FAULT_NS_POSIX_ERRNO = 5,
    DAK_FAULT_NS_POSIX_SIGNAL = 6,
    DAK_FAULT_NS_LINUX_KERNEL = 7,
    DAK_FAULT_NS_MACOS_KERNEL = 8,
    DAK_FAULT_NS_BSD_KERNEL = 9,
    DAK_FAULT_NS_FIRMWARE = 10,
    DAK_FAULT_NS_NETWORK_PROTOCOL = 11,
    DAK_FAULT_NS_HTTP = 12,
    DAK_FAULT_NS_RUNTIME = 13,
    DAK_FAULT_NS_DUCK_NATIVE = 14
} dak_fault_code_namespace;

typedef enum dak_fault_source {
    DAK_FAULT_SOURCE_UNKNOWN = 0,
    DAK_FAULT_SOURCE_FIRMWARE = 1,
    DAK_FAULT_SOURCE_BOOT = 2,
    DAK_FAULT_SOURCE_KERNEL = 3,
    DAK_FAULT_SOURCE_STORAGE = 4,
    DAK_FAULT_SOURCE_DRIVER = 5,
    DAK_FAULT_SOURCE_NETWORK = 6,
    DAK_FAULT_SOURCE_SECURITY = 7,
    DAK_FAULT_SOURCE_SERVICE = 8,
    DAK_FAULT_SOURCE_GRAPHICS = 9,
    DAK_FAULT_SOURCE_AUDIO = 10,
    DAK_FAULT_SOURCE_INPUT = 11,
    DAK_FAULT_SOURCE_PACKAGE = 12,
    DAK_FAULT_SOURCE_VIRTUALIZATION = 13,
    DAK_FAULT_SOURCE_APPLICATION = 14,
    DAK_FAULT_SOURCE_RUNTIME = 15
} dak_fault_source;

typedef enum dak_fault_domain {
    DAK_FAULT_DOMAIN_UNKNOWN = 0,
    DAK_FAULT_DOMAIN_BOOT = 1,
    DAK_FAULT_DOMAIN_MEMORY = 2,
    DAK_FAULT_DOMAIN_PROCESSOR = 3,
    DAK_FAULT_DOMAIN_STORAGE = 4,
    DAK_FAULT_DOMAIN_FILESYSTEM = 5,
    DAK_FAULT_DOMAIN_DEVICE = 6,
    DAK_FAULT_DOMAIN_NETWORK = 7,
    DAK_FAULT_DOMAIN_SECURITY = 8,
    DAK_FAULT_DOMAIN_POWER = 9,
    DAK_FAULT_DOMAIN_GRAPHICS = 10,
    DAK_FAULT_DOMAIN_AUDIO = 11,
    DAK_FAULT_DOMAIN_INPUT = 12,
    DAK_FAULT_DOMAIN_SERVICE = 13,
    DAK_FAULT_DOMAIN_PACKAGE = 14,
    DAK_FAULT_DOMAIN_VIRTUALIZATION = 15,
    DAK_FAULT_DOMAIN_RUNTIME = 16
} dak_fault_domain;

typedef enum dak_fault_severity {
    DAK_FAULT_SEVERITY_INFO = 1,
    DAK_FAULT_SEVERITY_WARNING = 2,
    DAK_FAULT_SEVERITY_ERROR = 3,
    DAK_FAULT_SEVERITY_CRITICAL = 4,
    DAK_FAULT_SEVERITY_FATAL = 5
} dak_fault_severity;

enum {
    DAK_FAULT_OBSERVATION_HAS_FAULT = 1u << 0,
    DAK_FAULT_OBSERVATION_RECOVERABLE = 1u << 1,
    DAK_FAULT_OBSERVATION_INTEGRITY_UNTRUSTED = 1u << 2,
    DAK_FAULT_OBSERVATION_ALTERNATE_BOOT_VALIDATED = 1u << 3
};

/* Early-warning inputs describe measured conditions, not guesses inferred from an error string. */
enum {
    DAK_FAULT_WARNING_MEMORY_LOW = 1u << 0,
    DAK_FAULT_WARNING_MEMORY_CRITICAL = 1u << 1,
    DAK_FAULT_WARNING_CPU_SATURATED = 1u << 2,
    DAK_FAULT_WARNING_IO_SATURATED = 1u << 3,
    DAK_FAULT_WARNING_THERMAL_NEAR_LIMIT = 1u << 4,
    DAK_FAULT_WARNING_STORAGE_MEDIA_DEGRADED = 1u << 5,
    DAK_FAULT_WARNING_FILESYSTEM_INTEGRITY = 1u << 6,
    DAK_FAULT_WARNING_DEVICE_TIMEOUTS = 1u << 7,
    DAK_FAULT_WARNING_NETWORK_FLAPPING = 1u << 8,
    DAK_FAULT_WARNING_CLOCK_UNTRUSTED = 1u << 9,
    DAK_FAULT_WARNING_CERTIFICATE_NEAR_EXPIRY = 1u << 10,
    DAK_FAULT_WARNING_QUEUE_NEAR_LIMIT = 1u << 11,
    DAK_FAULT_WARNING_POWER_LOW = 1u << 12
};

/* Recommendations for an owning manager; this policy performs no I/O or hardware reset. */
enum {
    DAK_FAULT_ACTION_RECLAIM_CLEAN_CACHE = UINT64_C(1) << 0,
    DAK_FAULT_ACTION_THROTTLE_BACKGROUND = UINT64_C(1) << 1,
    DAK_FAULT_ACTION_STOP_NONCRITICAL = UINT64_C(1) << 2,
    DAK_FAULT_ACTION_IO_BACKPRESSURE = UINT64_C(1) << 3,
    DAK_FAULT_ACTION_THERMAL_THROTTLE = UINT64_C(1) << 4,
    DAK_FAULT_ACTION_LOW_POWER_PROFILE = UINT64_C(1) << 5,
    DAK_FAULT_ACTION_STOP_NEW_WRITES = UINT64_C(1) << 6,
    DAK_FAULT_ACTION_FORCE_READ_ONLY = UINT64_C(1) << 7,
    DAK_FAULT_ACTION_NETWORK_BACKOFF = UINT64_C(1) << 8,
    DAK_FAULT_ACTION_PRESERVE_LOCAL_QUEUE = UINT64_C(1) << 9,
    DAK_FAULT_ACTION_DISABLE_DEVICE = UINT64_C(1) << 10,
    DAK_FAULT_ACTION_FALLBACK_BACKEND = UINT64_C(1) << 11,
    DAK_FAULT_ACTION_BOUNDED_RESTART = UINT64_C(1) << 12,
    DAK_FAULT_ACTION_QUARANTINE = UINT64_C(1) << 13,
    DAK_FAULT_ACTION_DENY_OPERATION = UINT64_C(1) << 14,
    DAK_FAULT_ACTION_BOOT_ROLLBACK = UINT64_C(1) << 15,
    DAK_FAULT_ACTION_PANIC_CAPTURE_AND_HALT = UINT64_C(1) << 16,
    DAK_FAULT_ACTION_REQUIRE_OPERATOR = UINT64_C(1) << 17,
    DAK_FAULT_ACTION_PRESERVE_EVIDENCE = UINT64_C(1) << 18,
    DAK_FAULT_ACTION_DEFER_WALLCLOCK_TASKS = UINT64_C(1) << 19,
    DAK_FAULT_ACTION_NOTIFY_OPERATOR = UINT64_C(1) << 20
};

typedef enum dak_fault_guard_status {
    DAK_FAULT_GUARD_OK = 0,
    DAK_FAULT_GUARD_INVALID_ARGUMENT = -1,
    DAK_FAULT_GUARD_INVALID_STATE = -2,
    DAK_FAULT_GUARD_TIME_REGRESSION = -3,
    DAK_FAULT_GUARD_SEQUENCE_EXHAUSTED = -4
} dak_fault_guard_status;

typedef struct dak_fault_observation_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint64_t observed_at_ticks;
    uint64_t subject_id;
    uint64_t raw_code;
    uint32_t code_namespace;
    uint32_t source;
    uint32_t domain;
    uint32_t severity;
    uint32_t warning_flags;
    uint32_t flags;
} dak_fault_observation_v1;

typedef struct dak_fault_history_entry {
    uint64_t observed_at_ticks;
    uint64_t subject_id;
    uint32_t source;
    uint32_t domain;
} dak_fault_history_entry;

typedef struct dak_fault_guard_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t repeat_threshold;
    uint32_t history_count;
    uint32_t history_next;
    uint32_t reserved;
    uint64_t repeat_window_ticks;
    uint64_t base_backoff_ticks;
    uint64_t max_backoff_ticks;
    uint64_t next_sequence;
    uint64_t last_observed_ticks;
    dak_fault_history_entry history[DAK_FAULT_GUARD_HISTORY_CAPACITY];
} dak_fault_guard_v1;

typedef struct dak_fault_decision_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint64_t sequence;
    uint64_t raw_code;
    uint64_t actions;
    uint64_t retry_after_ticks;
    uint32_t repeat_count;
    uint32_t severity;
    uint32_t source;
    uint32_t domain;
    uint8_t fault_recorded;
    uint8_t operator_required;
    uint8_t warning_only;
    uint8_t reserved;
} dak_fault_decision_v1;

dak_fault_guard_status dak_fault_guard_init(
    dak_fault_guard_v1 *guard,
    uint32_t repeat_threshold,
    uint64_t repeat_window_ticks,
    uint64_t base_backoff_ticks,
    uint64_t max_backoff_ticks
);

/*
 * Evaluates a measured early-warning sample or normalized fault event.
 * The raw code is preserved verbatim; namespace + source + domain carry its meaning.
 * The caller supplies monotonic ticks. No wall clock, heap, filesystem or device is used.
 * A guard instance is single-writer; concurrent callers must serialize access.
 * A guard instance is single-writer; concurrent callers must serialize access.
 */
dak_fault_guard_status dak_fault_guard_evaluate(
    dak_fault_guard_v1 *guard,
    const dak_fault_observation_v1 *observation,
    dak_fault_decision_v1 *decision
);

const char *dak_fault_guard_status_name(dak_fault_guard_status status);

#ifdef __cplusplus
}
#endif

#endif
