#include "security.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static duckos_security_event_v1 event_make(
    uint64_t sequence, uint64_t mono, const char *id, const char *host,
    const char *source, const char *actor, uint32_t kind
) {
    duckos_security_event_v1 e;
    (void)memset(&e, 0, sizeof(e));
    e.struct_size = (uint32_t)sizeof(e);
    e.version = DUCKOS_SECURITY_ABI_VERSION;
    e.sequence = sequence;
    e.monotonic_ns = mono;
    e.observed_at_ms = 1800000000000ull + mono / 1000000ull;
    e.kind = kind;
    e.source_trust = DUCKOS_SECURITY_TRUST_TRUSTED;
    (void)snprintf(e.event_id, sizeof(e.event_id), "%s", id);
    (void)snprintf(e.host_id, sizeof(e.host_id), "%s", host);
    (void)snprintf(e.source_id, sizeof(e.source_id), "%s", source);
    (void)snprintf(e.actor_id, sizeof(e.actor_id), "%s", actor);
    return e;
}
static void test_trust_and_validation(void) {
    duckos_security_engine engine;
    duckos_security_evaluation_v1 result;
    duckos_security_engine_init(&engine);
    duckos_security_event_v1 e = event_make(1, 10, "e1", "h1", "s1", "p1",
                                             DUCKOS_SECURITY_PROCESS_START);
    assert(duckos_security_event_validate(&e) == DUCKOS_SECURITY_OK);
    e.source_trust = DUCKOS_SECURITY_TRUST_VALIDATED;
    assert(duckos_security_ingest(&engine, &e, &result) ==
           DUCKOS_SECURITY_UNTRUSTED_SOURCE);
    e.source_trust = DUCKOS_SECURITY_TRUST_TRUSTED;
    e.flags = 0x80000000u;
    assert(duckos_security_event_validate(&e) == DUCKOS_SECURITY_INVALID_EVENT);
}
static void test_file_burst_and_causal_chain(void) {
    duckos_security_engine engine;
    duckos_security_evaluation_v1 result;
    duckos_security_engine_init(&engine);
    duckos_security_event_v1 p = event_make(1, 1000000000ull, "p", "h", "s", "pid",
                                             DUCKOS_SECURITY_PROCESS_START);
    assert(duckos_security_ingest(&engine, &p, &result) == DUCKOS_SECURITY_OK);
    for (uint64_t i = 0; i < 3; ++i) {
        char id[16];
        (void)snprintf(id, sizeof(id), "f%llu", (unsigned long long)i);
        duckos_security_event_v1 f = event_make(i + 2, 1010000000ull + i * 10000000ull,
                                                 id, "h", "s", "pid",
                                                 DUCKOS_SECURITY_FILE_MODIFY);
        (void)snprintf(f.parent_event_id, sizeof(f.parent_event_id), "%s", "p");
        f.entropy_delta_bp = 6000;
        assert(duckos_security_ingest(&engine, &f, &result) == DUCKOS_SECURITY_OK);
    }
    assert(result.risk_score >= 35);
    assert(result.risk_level == DUCKOS_SECURITY_RISK_HIGH);
    assert(result.recommendation == DUCKOS_SECURITY_ACTION_RESTRICT);
    assert(result.snapshot_recommended == 1);
    assert(result.file_mutations_in_window == 3);
    assert(result.causal_depth == 2);
    assert(strcmp(result.causal_root_event_id, "p") == 0);
    assert((result.indicators & DUCKOS_SECURITY_IND_FILE_MUTATION_BURST) != 0);
    assert((result.indicators & DUCKOS_SECURITY_IND_HIGH_ENTROPY_CHANGE) != 0);
    assert(result.advisory_only == 1);
}
static void test_credential_lolbin_and_mesh_cluster(void) {
    duckos_security_engine engine;
    duckos_security_evaluation_v1 result;
    duckos_security_engine_init(&engine);
    duckos_security_event_v1 e = event_make(1, 100, "cred", "h1", "s1", "stealer",
                                            DUCKOS_SECURITY_IDENTITY_ACCESS);
    e.flags = DUCKOS_SECURITY_FLAG_CREDENTIAL_MATERIAL;
    assert(duckos_security_ingest(&engine, &e, &result) == DUCKOS_SECURITY_OK);
    assert(result.risk_score == 60);
    assert(result.recommendation == DUCKOS_SECURITY_ACTION_ISOLATE);

    duckos_security_engine_init(&engine);
    e = event_make(1, 100, "lol", "h1", "s1", "shell", DUCKOS_SECURITY_PROCESS_START);
    (void)snprintf(e.image_name, sizeof(e.image_name), "%s", "powershell.exe");
    e.flags = DUCKOS_SECURITY_FLAG_ENCODED_COMMAND;
    assert(duckos_security_ingest(&engine, &e, &result) == DUCKOS_SECURITY_OK);
    assert(result.risk_score == 25);
    assert(result.risk_level == DUCKOS_SECURITY_RISK_MEDIUM);
    assert(result.sandbox_recommended == 1);
    assert((result.indicators & DUCKOS_SECURITY_IND_LOLBIN_CONTEXT) != 0);

    duckos_security_engine_init(&engine);
    e = event_make(1, 100, "net1", "h1", "s1", "p1", DUCKOS_SECURITY_NETWORK_CONNECT);
    (void)snprintf(e.indicator, sizeof(e.indicator), "%s", "ioc-demo");
    assert(duckos_security_ingest(&engine, &e, &result) == DUCKOS_SECURITY_OK);
    e = event_make(1, 100, "net2", "h2", "s2", "p2", DUCKOS_SECURITY_NETWORK_CONNECT);
    (void)snprintf(e.indicator, sizeof(e.indicator), "%s", "ioc-demo");
    assert(duckos_security_ingest(&engine, &e, &result) == DUCKOS_SECURITY_OK);
    assert(result.distinct_hosts_in_cluster == 2);
    assert((result.indicators & DUCKOS_SECURITY_IND_CROSS_HOST_CLUSTER) != 0);
}
static void test_event_ring_is_bounded(void) {
    duckos_security_engine engine;
    duckos_security_evaluation_v1 result;
    duckos_security_engine_init(&engine);
    for (uint64_t i = 1; i <= DUCKOS_SECURITY_EVENT_CAPACITY + 9u; ++i) {
        char id[32];
        (void)snprintf(id, sizeof(id), "ring-%llu", (unsigned long long)i);
        duckos_security_event_v1 e = event_make(
            i, i * 100u, id, "host-ring", "sensor-ring", "process-ring",
            DUCKOS_SECURITY_PROCESS_START
        );
        assert(duckos_security_ingest(&engine, &e, &result) == DUCKOS_SECURITY_OK);
        assert(engine.count <= DUCKOS_SECURITY_EVENT_CAPACITY);
    }
    assert(engine.count == DUCKOS_SECURITY_EVENT_CAPACITY);
    assert(engine.next_write == 9u);
}

static void test_sequence_and_authorization(void) {
    duckos_security_engine engine;
    duckos_security_evaluation_v1 result;
    duckos_security_engine_init(&engine);
    duckos_security_event_v1 e = event_make(1, 200, "same", "h", "s", "p",
                                             DUCKOS_SECURITY_PROCESS_START);
    assert(duckos_security_ingest(&engine, &e, &result) == DUCKOS_SECURITY_OK);
    assert(duckos_security_ingest(&engine, &e, &result) == DUCKOS_SECURITY_DUPLICATE_EVENT);
    duckos_security_event_v1 older = event_make(2, 199, "older", "h", "s", "p",
                                                 DUCKOS_SECURITY_PROCESS_STOP);
    assert(duckos_security_ingest(&engine, &older, &result) == DUCKOS_SECURITY_OUT_OF_ORDER);

    duckos_security_authorization_request_v1 r;
    (void)memset(&r, 0, sizeof(r));
    r.struct_size = (uint32_t)sizeof(r);
    r.version = DUCKOS_SECURITY_ABI_VERSION;
    r.caller_trust = DUCKOS_SECURITY_TRUST_TRUSTED;
    r.flags = DUCKOS_SECURITY_AUTH_EVIDENCE_FRESH | DUCKOS_SECURITY_AUTH_POLICY_VALID;
    r.action = DUCKOS_SECURITY_OP_OBSERVE;
    r.granted_capabilities = DUCKOS_SECURITY_CAP_OBSERVE;
    assert(duckos_security_authorize(&r));
    r.caller_trust = DUCKOS_SECURITY_TRUST_UNTRUSTED;
    assert(!duckos_security_authorize(&r));
    r.caller_trust = DUCKOS_SECURITY_TRUST_TRUSTED;
    r.action = DUCKOS_SECURITY_OP_PROCESS_TERMINATE;
    r.granted_capabilities = DUCKOS_SECURITY_CAP_PROCESS_TERMINATE;
    assert(!duckos_security_authorize(&r));
    r.flags |= DUCKOS_SECURITY_AUTH_HUMAN_APPROVED;
    assert(duckos_security_authorize(&r));
    r.action = DUCKOS_SECURITY_OP_FILE_RESTORE;
    r.granted_capabilities = DUCKOS_SECURITY_CAP_FILE_RESTORE;
    assert(!duckos_security_authorize(&r));
    r.flags |= DUCKOS_SECURITY_AUTH_SNAPSHOT_AUTHENTICATED |
               DUCKOS_SECURITY_AUTH_CONTENT_VERIFIED |
               DUCKOS_SECURITY_AUTH_TARGET_AUTHORIZED;
    assert(duckos_security_authorize(&r));

    r.action = DUCKOS_SECURITY_OP_FILE_QUARANTINE;
    r.granted_capabilities = DUCKOS_SECURITY_CAP_FILE_QUARANTINE;
    r.flags = DUCKOS_SECURITY_AUTH_EVIDENCE_FRESH |
              DUCKOS_SECURITY_AUTH_POLICY_VALID;
    assert(!duckos_security_authorize(&r));
    r.flags |= DUCKOS_SECURITY_AUTH_HUMAN_APPROVED |
               DUCKOS_SECURITY_AUTH_CONTENT_VERIFIED |
               DUCKOS_SECURITY_AUTH_TARGET_AUTHORIZED;
    assert(!duckos_security_authorize(&r));
    r.flags |= DUCKOS_SECURITY_AUTH_VERDICT_MALICIOUS;
    assert(!duckos_security_authorize(&r)); /* Partial scan evidence must not authorize quarantine. */
    r.flags |= DUCKOS_SECURITY_AUTH_SCAN_COMPLETE;
    assert(duckos_security_authorize(&r));
    r.flags |= (1u << 8);
    assert(!duckos_security_authorize(&r)); /* Unknown authorization flags fail closed. */
    r.flags &= ~(1u << 8);
    assert(duckos_security_authorize(&r));
    r.flags &= ~(uint32_t)DUCKOS_SECURITY_AUTH_HUMAN_APPROVED;
    assert(!duckos_security_authorize(&r));
    r.flags |= DUCKOS_SECURITY_AUTH_HUMAN_APPROVED;
    r.flags &= ~(uint32_t)DUCKOS_SECURITY_AUTH_CONTENT_VERIFIED;
    assert(!duckos_security_authorize(&r));
    r.flags |= DUCKOS_SECURITY_AUTH_CONTENT_VERIFIED;
    r.flags &= ~(uint32_t)DUCKOS_SECURITY_AUTH_VERDICT_MALICIOUS;
    assert(!duckos_security_authorize(&r));
    r.flags |= DUCKOS_SECURITY_AUTH_VERDICT_MALICIOUS;
    r.granted_capabilities = 0u;
    assert(!duckos_security_authorize(&r));

    r.action = 999;
    assert(!duckos_security_authorize(&r));
}

static void test_trusted_file_malware_verdict(void) {
    duckos_security_engine engine;
    duckos_security_evaluation_v1 result;
    duckos_security_engine_init(&engine);

    duckos_security_event_v1 file = event_make(
        1, 1000, "av-file-1", "host-av", "trusted-av", "pid-av",
        DUCKOS_SECURITY_FILE_MODIFY
    );
    file.flags = DUCKOS_SECURITY_FLAG_MALICIOUS_CONTENT_MATCH;
    (void)snprintf(file.indicator, sizeof(file.indicator), "%s", "BAV-TEST-001");

    assert(duckos_security_event_validate(&file) == DUCKOS_SECURITY_OK);
    assert(duckos_security_ingest(&engine, &file, &result) == DUCKOS_SECURITY_OK);
    assert((result.indicators & DUCKOS_SECURITY_IND_KNOWN_MALWARE) != 0u);
    assert(result.risk_score == 80u);
    assert(result.risk_level == DUCKOS_SECURITY_RISK_CRITICAL);
    assert(result.recommendation == DUCKOS_SECURITY_ACTION_BLOCK);
    assert(result.advisory_only == 1u);
    assert(result.snapshot_recommended == 1u);

    duckos_security_engine untrusted_engine;
    duckos_security_evaluation_v1 untrusted_result;
    duckos_security_engine_init(&untrusted_engine);
    duckos_security_event_v1 untrusted_source = file;
    (void)snprintf(untrusted_source.event_id, sizeof(untrusted_source.event_id), "%s", "av-untrusted-1");
    untrusted_source.source_trust = DUCKOS_SECURITY_TRUST_VALIDATED;
    assert(duckos_security_ingest(&untrusted_engine, &untrusted_source, &untrusted_result) ==
           DUCKOS_SECURITY_UNTRUSTED_SOURCE);

    duckos_security_event_v1 invalid_kind = event_make(
        2, 2000, "av-process-1", "host-av", "trusted-av", "pid-av",
        DUCKOS_SECURITY_PROCESS_START
    );
    invalid_kind.flags = DUCKOS_SECURITY_FLAG_MALICIOUS_CONTENT_MATCH;
    (void)snprintf(invalid_kind.indicator, sizeof(invalid_kind.indicator), "%s", "BAV-TEST-001");
    assert(duckos_security_event_validate(&invalid_kind) == DUCKOS_SECURITY_INVALID_EVENT);

    duckos_security_event_v1 missing_indicator = event_make(
        2, 2000, "av-file-2", "host-av", "trusted-av", "pid-av",
        DUCKOS_SECURITY_FILE_MODIFY
    );
    missing_indicator.flags = DUCKOS_SECURITY_FLAG_MALICIOUS_CONTENT_MATCH;
    assert(duckos_security_event_validate(&missing_indicator) == DUCKOS_SECURITY_INVALID_EVENT);
}

int main(void) {
    test_trust_and_validation();
    test_trusted_file_malware_verdict();
    test_file_burst_and_causal_chain();
    test_credential_lolbin_and_mesh_cluster();
    test_sequence_and_authorization();
    test_event_ring_is_bounded();
    return 0;
}
