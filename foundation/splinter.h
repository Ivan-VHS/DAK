#ifndef DAK_SPLINTER_H
#define DAK_SPLINTER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_SPLINTER_MAX_ENTRIES 128u
#define DAK_SPLINTER_ID_CAPACITY 48u
#define DAK_SPLINTER_OWNER_CAPACITY 48u
#define DAK_SPLINTER_REASON_CAPACITY 96u

typedef enum dak_splinter_severity {
    DAK_SPLINTER_LOW = 1,
    DAK_SPLINTER_MEDIUM = 2,
    DAK_SPLINTER_HIGH = 3,
    DAK_SPLINTER_CRITICAL = 4
} dak_splinter_severity;

typedef enum dak_splinter_status {
    DAK_SPLINTER_OK = 0,
    DAK_SPLINTER_INVALID_ARGUMENT = -1,
    DAK_SPLINTER_FULL = -2,
    DAK_SPLINTER_DUPLICATE_ID = -3,
    DAK_SPLINTER_NOT_FOUND = -4,
    DAK_SPLINTER_ALREADY_RESOLVED = -5,
    DAK_SPLINTER_EVIDENCE_REQUIRED = -6,
    DAK_SPLINTER_SEQUENCE_EXHAUSTED = -7
} dak_splinter_status;

typedef struct dak_splinter_entry {
    uint64_t sequence;
    uint8_t severity;
    uint8_t resolved;
    char id[DAK_SPLINTER_ID_CAPACITY];
    char owner[DAK_SPLINTER_OWNER_CAPACITY];
    char reason[DAK_SPLINTER_REASON_CAPACITY];
} dak_splinter_entry;

typedef struct dak_splinter_ledger {
    dak_splinter_entry *entries;
    size_t count;
    size_t capacity;
    uint64_t next_sequence;
} dak_splinter_ledger;

typedef struct dak_splinter_resolution_evidence {
    uint8_t tests_passed;
    uint8_t regression_test_passed;
    uint8_t contract_updated;
    char evidence_digest[65];
} dak_splinter_resolution_evidence;

/* Fixed-capacity, caller-owned ledger. It performs no I/O or fault injection. */
dak_splinter_status dak_splinter_init(
    dak_splinter_ledger *ledger,
    dak_splinter_entry *storage,
    size_t capacity
);

dak_splinter_status dak_splinter_open(
    dak_splinter_ledger *ledger,
    const char *id,
    const char *owner,
    dak_splinter_severity severity,
    const char *reason,
    uint64_t *assigned_sequence
);

dak_splinter_status dak_splinter_resolve(
    dak_splinter_ledger *ledger,
    const char *id,
    const dak_splinter_resolution_evidence *evidence
);

/* Blocks a module when it owns an open item or depends on an affected module. */
int dak_splinter_module_blocked(
    const dak_splinter_ledger *ledger,
    const char *module_id,
    const char *const *dependency_ids,
    size_t dependency_count
);

/* A critical open item blocks deployment globally; lower severities are scoped. */
int dak_splinter_deploy_blocked(const dak_splinter_ledger *ledger);

#ifdef __cplusplus
}
#endif
#endif
