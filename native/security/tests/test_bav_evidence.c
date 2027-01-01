#include "dak/security/bav_evidence.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static dak_bav_evidence_v1 make_evidence(
    uint32_t component,
    uint32_t disposition,
    uint32_t severity,
    uint32_t findings
)
{
    dak_bav_evidence_v1 evidence;
    (void)memset(&evidence, 0, sizeof(evidence));
    evidence.struct_size = (uint32_t)sizeof(evidence);
    evidence.version = DAK_BAV_EVIDENCE_ABI_VERSION;
    evidence.component = component;
    evidence.disposition = disposition;
    evidence.severity = severity;
    evidence.findings_count = findings;
    evidence.files_scanned = 12u;
    evidence.bytes_scanned = 4096u;
    (void)snprintf(evidence.request_id, sizeof(evidence.request_id), "%s",
                   "bav-ci-2026.12.09");
    (void)snprintf(evidence.report_sha256, sizeof(evidence.report_sha256),
                   "%s",
                   "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef");
    (void)snprintf(evidence.policy_sha256, sizeof(evidence.policy_sha256),
                   "%s",
                   "abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789");
    return evidence;
}

static void test_endpoint_evidence(void)
{
    dak_bav_evidence_v1 evidence = make_evidence(
        DAK_BAV_COMPONENT_ENDPOINT,
        DAK_BAV_DISPOSITION_REVIEW,
        DAK_BAV_SEVERITY_HIGH,
        1u
    );
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_OK);

    evidence.disposition = DAK_BAV_DISPOSITION_BLOCKED;
    evidence.severity = DAK_BAV_SEVERITY_CRITICAL;
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_OK);

    evidence.severity = DAK_BAV_SEVERITY_HIGH;
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_INVALID_RECORD);
}

static void test_context_and_honeypot_are_not_malware_verdicts(void)
{
    dak_bav_evidence_v1 evidence = make_evidence(
        DAK_BAV_COMPONENT_DEFENDER_CONTEXT,
        DAK_BAV_DISPOSITION_CONTEXT_ONLY,
        DAK_BAV_SEVERITY_INFO,
        0u
    );
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_OK);

    evidence.disposition = DAK_BAV_DISPOSITION_BLOCKED;
    evidence.findings_count = 1u;
    evidence.severity = DAK_BAV_SEVERITY_CRITICAL;
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_INVALID_RECORD);

    evidence = make_evidence(
        DAK_BAV_COMPONENT_HONEYPOT_TELEMETRY,
        DAK_BAV_DISPOSITION_TELEMETRY_ONLY,
        DAK_BAV_SEVERITY_INFO,
        0u
    );
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_OK);

    evidence.disposition = DAK_BAV_DISPOSITION_REVIEW;
    evidence.findings_count = 2u;
    evidence.severity = DAK_BAV_SEVERITY_HIGH;
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_INVALID_RECORD);
}

static void test_clear_state_and_resource_bounds(void)
{
    dak_bav_evidence_v1 evidence = make_evidence(
        DAK_BAV_COMPONENT_REPOSITORY,
        DAK_BAV_DISPOSITION_CLEAR,
        DAK_BAV_SEVERITY_INFO,
        0u
    );
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_OK);

    evidence.findings_count = 1u;
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_INVALID_RECORD);

    evidence.findings_count = 0u;
    evidence.files_scanned = DAK_BAV_EVIDENCE_MAX_FILES + 1u;
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_INVALID_RECORD);

    evidence.files_scanned = 1u;
    evidence.bytes_scanned = DAK_BAV_EVIDENCE_MAX_BYTES + 1u;
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_INVALID_RECORD);
}

static void test_identifiers_hashes_and_abi(void)
{
    dak_bav_evidence_v1 evidence = make_evidence(
        DAK_BAV_COMPONENT_ENDPOINT,
        DAK_BAV_DISPOSITION_CLEAR,
        DAK_BAV_SEVERITY_INFO,
        0u
    );
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_OK);

    evidence.report_sha256[4] = 'Z';
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_INVALID_RECORD);
    evidence = make_evidence(
        DAK_BAV_COMPONENT_ENDPOINT,
        DAK_BAV_DISPOSITION_CLEAR,
        DAK_BAV_SEVERITY_INFO,
        0u
    );
    evidence.request_id[3] = '/';
    assert(dak_bav_evidence_validate(&evidence) == DAK_BAV_EVIDENCE_INVALID_RECORD);

    evidence = make_evidence(
        DAK_BAV_COMPONENT_ENDPOINT,
        DAK_BAV_DISPOSITION_CLEAR,
        DAK_BAV_SEVERITY_INFO,
        0u
    );
    evidence.version = 2u;
    assert(dak_bav_evidence_validate(&evidence) ==
           DAK_BAV_EVIDENCE_UNSUPPORTED_VERSION);
    assert(dak_bav_evidence_validate(NULL) ==
           DAK_BAV_EVIDENCE_INVALID_ARGUMENT);
}

int main(void)
{
    test_endpoint_evidence();
    test_context_and_honeypot_are_not_malware_verdicts();
    test_clear_state_and_resource_bounds();
    test_identifiers_hashes_and_abi();
    return 0;
}
