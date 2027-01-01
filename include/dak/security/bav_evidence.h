#ifndef DAK_SECURITY_BAV_EVIDENCE_H
#define DAK_SECURITY_BAV_EVIDENCE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_BAV_EVIDENCE_ABI_VERSION 1u
#define DAK_BAV_EVIDENCE_REQUEST_ID_CAPACITY 64u
#define DAK_BAV_EVIDENCE_SHA256_CAPACITY 65u
#define DAK_BAV_EVIDENCE_MAX_FILES 1000000u
#define DAK_BAV_EVIDENCE_MAX_BYTES (1ull << 44)

typedef enum dak_bav_evidence_component {
    DAK_BAV_COMPONENT_ENDPOINT = 1,
    DAK_BAV_COMPONENT_REPOSITORY = 2,
    DAK_BAV_COMPONENT_DEFENDER_CONTEXT = 3,
    DAK_BAV_COMPONENT_HONEYPOT_TELEMETRY = 4
} dak_bav_evidence_component;

typedef enum dak_bav_evidence_disposition {
    DAK_BAV_DISPOSITION_UNKNOWN = 0,
    DAK_BAV_DISPOSITION_CLEAR = 1,
    DAK_BAV_DISPOSITION_REVIEW = 2,
    DAK_BAV_DISPOSITION_BLOCKED = 3,
    DAK_BAV_DISPOSITION_CONTEXT_ONLY = 4,
    DAK_BAV_DISPOSITION_TELEMETRY_ONLY = 5
} dak_bav_evidence_disposition;

typedef enum dak_bav_evidence_severity {
    DAK_BAV_SEVERITY_INFO = 0,
    DAK_BAV_SEVERITY_LOW = 1,
    DAK_BAV_SEVERITY_MEDIUM = 2,
    DAK_BAV_SEVERITY_HIGH = 3,
    DAK_BAV_SEVERITY_CRITICAL = 4
} dak_bav_evidence_severity;

typedef enum dak_bav_evidence_status {
    DAK_BAV_EVIDENCE_OK = 0,
    DAK_BAV_EVIDENCE_INVALID_ARGUMENT = -1,
    DAK_BAV_EVIDENCE_UNSUPPORTED_VERSION = -2,
    DAK_BAV_EVIDENCE_INVALID_RECORD = -3
} dak_bav_evidence_status;

/*
 * Normalized, bounded BAV evidence for DAK's native security-service boundary.
 *
 * report_sha256 is the digest of the exact serialized report supplied by the
 * caller. policy_sha256 may be empty only when that scanner has no separate
 * policy document. This record validates shape and provenance metadata only:
 * it does not authenticate the producer or verify either digest.
 *
 * Context-classifier tags and honeypot telemetry are deliberately distinct
 * from endpoint/repository malware findings. Neither may become a malware
 * verdict or authorize file/process/network actions.
 */
typedef struct dak_bav_evidence_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t component;
    uint32_t disposition;
    uint32_t severity;
    uint32_t findings_count;
    uint32_t reserved;
    uint64_t files_scanned;
    uint64_t bytes_scanned;
    char request_id[DAK_BAV_EVIDENCE_REQUEST_ID_CAPACITY];
    char report_sha256[DAK_BAV_EVIDENCE_SHA256_CAPACITY];
    char policy_sha256[DAK_BAV_EVIDENCE_SHA256_CAPACITY];
} dak_bav_evidence_v1;

dak_bav_evidence_status dak_bav_evidence_validate(
    const dak_bav_evidence_v1 *evidence
);

const char *dak_bav_evidence_status_name(dak_bav_evidence_status status);

#ifdef __cplusplus
}
#endif

#endif
