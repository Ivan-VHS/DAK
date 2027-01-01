#include "dak/security/bav_evidence.h"

#include <stddef.h>

static size_t bounded_length(const char *value, size_t capacity)
{
    size_t length = 0u;

    if (value == NULL) {
        return capacity;
    }
    while (length < capacity && value[length] != '\0') {
        ++length;
    }
    return length;
}

static int identifier_is_valid(const char *value, size_t capacity)
{
    const size_t length = bounded_length(value, capacity);

    if (length == 0u || length >= capacity) {
        return 0;
    }
    for (size_t index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        const int alpha = (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
                          (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z');
        const int digit = ch >= (unsigned char)'0' && ch <= (unsigned char)'9';
        if (!alpha && !digit && ch != (unsigned char)'.' &&
            ch != (unsigned char)'_' && ch != (unsigned char)'-' &&
            ch != (unsigned char)':') {
            return 0;
        }
    }
    return 1;
}

static int sha256_is_valid(const char *value, size_t capacity, int allow_empty)
{
    const size_t length = bounded_length(value, capacity);

    if (allow_empty && length == 0u) {
        return 1;
    }
    if (length != 64u || capacity < 65u) {
        return 0;
    }
    for (size_t index = 0u; index < 64u; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        const int digit = ch >= (unsigned char)'0' && ch <= (unsigned char)'9';
        const int lower_hex = ch >= (unsigned char)'a' && ch <= (unsigned char)'f';
        if (!digit && !lower_hex) {
            return 0;
        }
    }
    return value[64] == '\0';
}

static int component_is_valid(uint32_t component)
{
    return component == (uint32_t)DAK_BAV_COMPONENT_ENDPOINT ||
           component == (uint32_t)DAK_BAV_COMPONENT_REPOSITORY ||
           component == (uint32_t)DAK_BAV_COMPONENT_DEFENDER_CONTEXT ||
           component == (uint32_t)DAK_BAV_COMPONENT_HONEYPOT_TELEMETRY;
}

static int disposition_is_valid(uint32_t disposition)
{
    return disposition <= (uint32_t)DAK_BAV_DISPOSITION_TELEMETRY_ONLY;
}

static int malware_disposition_is_valid(const dak_bav_evidence_v1 *evidence)
{
    switch (evidence->disposition) {
        case (uint32_t)DAK_BAV_DISPOSITION_UNKNOWN:
            return evidence->findings_count == 0u &&
                   evidence->severity == (uint32_t)DAK_BAV_SEVERITY_INFO;
        case (uint32_t)DAK_BAV_DISPOSITION_CLEAR:
            return evidence->findings_count == 0u &&
                   evidence->severity == (uint32_t)DAK_BAV_SEVERITY_INFO;
        case (uint32_t)DAK_BAV_DISPOSITION_REVIEW:
            return evidence->findings_count > 0u &&
                   evidence->severity >= (uint32_t)DAK_BAV_SEVERITY_LOW;
        case (uint32_t)DAK_BAV_DISPOSITION_BLOCKED:
            return evidence->findings_count > 0u &&
                   evidence->severity == (uint32_t)DAK_BAV_SEVERITY_CRITICAL;
        default:
            return 0;
    }
}

dak_bav_evidence_status dak_bav_evidence_validate(
    const dak_bav_evidence_v1 *evidence
)
{
    if (evidence == NULL) {
        return DAK_BAV_EVIDENCE_INVALID_ARGUMENT;
    }
    if (evidence->struct_size != (uint32_t)sizeof(*evidence) ||
        evidence->version != DAK_BAV_EVIDENCE_ABI_VERSION) {
        return DAK_BAV_EVIDENCE_UNSUPPORTED_VERSION;
    }
    if (!component_is_valid(evidence->component) ||
        !disposition_is_valid(evidence->disposition) ||
        evidence->severity > (uint32_t)DAK_BAV_SEVERITY_CRITICAL ||
        evidence->reserved != 0u ||
        evidence->findings_count > DAK_BAV_EVIDENCE_MAX_FILES ||
        evidence->files_scanned > DAK_BAV_EVIDENCE_MAX_FILES ||
        evidence->bytes_scanned > DAK_BAV_EVIDENCE_MAX_BYTES ||
        !identifier_is_valid(evidence->request_id,
                             sizeof(evidence->request_id)) ||
        !sha256_is_valid(evidence->report_sha256,
                         sizeof(evidence->report_sha256), 0) ||
        !sha256_is_valid(evidence->policy_sha256,
                         sizeof(evidence->policy_sha256), 1)) {
        return DAK_BAV_EVIDENCE_INVALID_RECORD;
    }

    if (evidence->component ==
        (uint32_t)DAK_BAV_COMPONENT_DEFENDER_CONTEXT) {
        if ((evidence->disposition !=
                 (uint32_t)DAK_BAV_DISPOSITION_CONTEXT_ONLY &&
             evidence->disposition !=
                 (uint32_t)DAK_BAV_DISPOSITION_UNKNOWN) ||
            evidence->findings_count != 0u ||
            evidence->severity != (uint32_t)DAK_BAV_SEVERITY_INFO) {
            return DAK_BAV_EVIDENCE_INVALID_RECORD;
        }
        return DAK_BAV_EVIDENCE_OK;
    }

    if (evidence->component ==
        (uint32_t)DAK_BAV_COMPONENT_HONEYPOT_TELEMETRY) {
        if ((evidence->disposition !=
                 (uint32_t)DAK_BAV_DISPOSITION_TELEMETRY_ONLY &&
             evidence->disposition !=
                 (uint32_t)DAK_BAV_DISPOSITION_UNKNOWN) ||
            evidence->findings_count != 0u ||
            evidence->severity != (uint32_t)DAK_BAV_SEVERITY_INFO) {
            return DAK_BAV_EVIDENCE_INVALID_RECORD;
        }
        return DAK_BAV_EVIDENCE_OK;
    }

    if (evidence->disposition ==
            (uint32_t)DAK_BAV_DISPOSITION_CONTEXT_ONLY ||
        evidence->disposition ==
            (uint32_t)DAK_BAV_DISPOSITION_TELEMETRY_ONLY ||
        !malware_disposition_is_valid(evidence)) {
        return DAK_BAV_EVIDENCE_INVALID_RECORD;
    }
    return DAK_BAV_EVIDENCE_OK;
}

const char *dak_bav_evidence_status_name(dak_bav_evidence_status status)
{
    switch (status) {
        case DAK_BAV_EVIDENCE_OK:
            return "ok";
        case DAK_BAV_EVIDENCE_INVALID_ARGUMENT:
            return "invalid argument";
        case DAK_BAV_EVIDENCE_UNSUPPORTED_VERSION:
            return "unsupported BAV evidence version or size";
        case DAK_BAV_EVIDENCE_INVALID_RECORD:
            return "invalid BAV evidence record";
        default:
            return "unknown BAV evidence status";
    }
}
