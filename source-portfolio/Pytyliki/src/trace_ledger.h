#ifndef PYTYLIKI_TRACE_LEDGER_H
#define PYTYLIKI_TRACE_LEDGER_H

#include "trace.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PL_TRACE_LEDGER_MAX_RECORDS 1024u

typedef enum {
    PL_TRACE_LEDGER_OK = 0,
    PL_TRACE_LEDGER_INVALID_ARGUMENT = -1,
    PL_TRACE_LEDGER_INVALID_RECORD = -2,
    PL_TRACE_LEDGER_DUPLICATE = -3,
    PL_TRACE_LEDGER_CONFLICT = -4,
    PL_TRACE_LEDGER_LIMIT = -5,
    PL_TRACE_LEDGER_NOT_FOUND = -6
} pl_trace_ledger_status;

typedef struct {
    uint64_t sequence;
    pl_trace_record measurement;
} pl_trace_ledger_entry;

typedef struct {
    pl_trace_ledger_entry *entries;
    size_t length;
    size_t capacity;
    uint64_t next_sequence;
} pl_trace_ledger;

/* Append-only, caller-owned storage. It never polls hardware or writes files. */
pl_trace_ledger_status pl_trace_ledger_init(
    pl_trace_ledger *ledger,
    pl_trace_ledger_entry *storage,
    size_t capacity
);
pl_trace_ledger_status pl_trace_ledger_append(
    pl_trace_ledger *ledger,
    const pl_trace_record *record,
    uint64_t *assigned_sequence
);
pl_trace_ledger_status pl_trace_ledger_read(
    const pl_trace_ledger *ledger,
    size_t index,
    pl_trace_ledger_entry *out_entry
);
/* Returns 1 when the latest pair is comparable, 0 when it is not, and -1 on invalid input. */
int pl_trace_ledger_compare_latest(
    const pl_trace_ledger *ledger,
    const char *metric_key,
    const char *context_key,
    pl_trace_comparison *out_comparison
);
const char *pl_trace_ledger_status_name(pl_trace_ledger_status status);

#ifdef __cplusplus
}
#endif
#endif
