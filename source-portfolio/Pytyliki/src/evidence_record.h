#ifndef PYTYLIKI_EVIDENCE_RECORD_H
#define PYTYLIKI_EVIDENCE_RECORD_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_EVIDENCE_RECORD_V1 1u
#define PL_EVIDENCE_MAX_METRICS 128u
#define PL_EVIDENCE_MAX_SOURCE_BYTES (512u * 1024u * 1024u)

typedef enum {
    PL_EVIDENCE_OBSERVED = 1,
    PL_EVIDENCE_ASSUMPTION = 2,
    PL_EVIDENCE_FINITE_RESULT = 3,
    PL_EVIDENCE_APPROXIMATE = 4
} pl_evidence_kind;

typedef enum {
    PL_EVIDENCE_VALUE_KNOWN = 1,
    PL_EVIDENCE_VALUE_UNKNOWN = 2,
    PL_EVIDENCE_VALUE_APPROXIMATE = 3
} pl_evidence_value_state;

typedef enum {
    PL_EVIDENCE_OK = 0,
    PL_EVIDENCE_INVALID = 1,
    PL_EVIDENCE_LIMIT = 2,
    PL_EVIDENCE_CONFLICT = 3
} pl_evidence_status;

typedef struct {
    char id[64];
    char value[96];
    char unit[32];
    pl_evidence_value_state state;
} pl_evidence_metric;

typedef struct {
    uint32_t schema_version;
    char repository[96];
    char revision[65];
    char source_path[768];
    char source_sha256[65];
    uint64_t source_size;
    uint64_t observed_at_ns;
    pl_evidence_kind kind;
    pl_evidence_metric metrics[PL_EVIDENCE_MAX_METRICS];
    size_t metric_count;
} pl_evidence_record;

/* Validates a caller-owned, read-only evidence envelope. No file, device,
 * network, process, allocation or persistence operation is performed. */
pl_evidence_status pl_evidence_record_v1_validate(const pl_evidence_record *record);
const char *pl_evidence_status_name(pl_evidence_status status);

#ifdef __cplusplus
}
#endif
#endif
