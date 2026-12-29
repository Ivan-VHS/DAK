#include "evidence_record.h"

#include <string.h>

static size_t bounded_length(const char *value, size_t capacity) {
    size_t length = 0u;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int plain_text(const char *value, size_t capacity, int allow_empty) {
    size_t length = bounded_length(value, capacity);
    size_t index;
    if (value == NULL || length == capacity || (!allow_empty && length == 0u)) return 0;
    for (index = 0u; index < length; ++index) {
        unsigned char ch = (unsigned char)value[index];
        if (ch < 0x20u || ch == 0x7fu) return 0;
    }
    return 1;
}

static int hex_string(const char *value, size_t capacity, size_t expected_length) {
    size_t length = bounded_length(value, capacity);
    size_t index;
    if (length != expected_length) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') ||
              (ch >= 'A' && ch <= 'F'))) return 0;
    }
    return 1;
}

static int revision_valid(const char *value) {
    const size_t length = bounded_length(value, 65u);
    return (length == 40u || length == 64u) && hex_string(value, 65u, length);
}

static int repository_valid(const char *value) {
    size_t length = bounded_length(value, 96u);
    const char *slash;
    if (length == 0u || length >= 96u || !plain_text(value, 96u, 0)) return 0;
    slash = strchr(value, '/');
    return slash != NULL && slash != value && slash[1] != '\0' &&
           strchr(slash + 1, '/') == NULL;
}

static int relative_source_path_valid(const char *value) {
    size_t length = bounded_length(value, 768u);
    size_t segment_start = 0u;
    size_t index;
    if (length == 0u || length >= 768u || value[0] == '/' || value[0] == '\\' ||
        !plain_text(value, 768u, 0)) return 0;
    for (index = 0u; index <= length; ++index) {
        const char ch = value[index];
        if (ch == '\\' || ch == ':') return 0;
        if (ch == '/' || ch == '\0') {
            const size_t segment_length = index - segment_start;
            if (segment_length == 0u ||
                (segment_length == 1u && value[segment_start] == '.') ||
                (segment_length == 2u && value[segment_start] == '.' &&
                 value[segment_start + 1u] == '.')) return 0;
            segment_start = index + 1u;
        }
    }
    return 1;
}

static int metric_id_valid(const char *value) {
    size_t length = bounded_length(value, 64u);
    size_t index;
    if (length == 0u || length >= 64u) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-')) return 0;
    }
    return 1;
}

static int metric_valid(const pl_evidence_metric *metric) {
    if (metric == NULL || !metric_id_valid(metric->id) ||
        !plain_text(metric->unit, sizeof metric->unit, 0)) return 0;
    switch (metric->state) {
        case PL_EVIDENCE_VALUE_KNOWN:
        case PL_EVIDENCE_VALUE_APPROXIMATE:
            return plain_text(metric->value, sizeof metric->value, 0);
        case PL_EVIDENCE_VALUE_UNKNOWN:
            return plain_text(metric->value, sizeof metric->value, 1) &&
                   metric->value[0] == '\0';
        default:
            return 0;
    }
}

pl_evidence_status pl_evidence_record_v1_validate(const pl_evidence_record *record) {
    size_t index;
    size_t other;
    if (record == NULL || record->schema_version != PL_EVIDENCE_RECORD_V1 ||
        !repository_valid(record->repository) || !revision_valid(record->revision) ||
        !relative_source_path_valid(record->source_path) ||
        !hex_string(record->source_sha256, sizeof record->source_sha256, 64u) ||
        record->observed_at_ns == 0u) return PL_EVIDENCE_INVALID;
    if (record->source_size > (uint64_t)PL_EVIDENCE_MAX_SOURCE_BYTES ||
        record->metric_count > PL_EVIDENCE_MAX_METRICS) return PL_EVIDENCE_LIMIT;
    if (record->kind != PL_EVIDENCE_OBSERVED &&
        record->kind != PL_EVIDENCE_ASSUMPTION &&
        record->kind != PL_EVIDENCE_FINITE_RESULT &&
        record->kind != PL_EVIDENCE_APPROXIMATE) return PL_EVIDENCE_INVALID;
    for (index = 0u; index < record->metric_count; ++index) {
        if (!metric_valid(&record->metrics[index])) return PL_EVIDENCE_INVALID;
        for (other = 0u; other < index; ++other) {
            if (strcmp(record->metrics[index].id, record->metrics[other].id) == 0) {
                return PL_EVIDENCE_CONFLICT;
            }
        }
    }
    return PL_EVIDENCE_OK;
}

const char *pl_evidence_status_name(pl_evidence_status status) {
    switch (status) {
        case PL_EVIDENCE_OK: return "ok";
        case PL_EVIDENCE_INVALID: return "invalid";
        case PL_EVIDENCE_LIMIT: return "limit";
        case PL_EVIDENCE_CONFLICT: return "conflict";
        default: return "unknown";
    }
}
