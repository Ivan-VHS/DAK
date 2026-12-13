#include "phantom_mesh.h"
#include "crypto_fabric.h"
#include "splinter.h"
#include "power_governor.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <string.h>

static int trusted_key(void *context, const char *key_id) {
    (void)context;
    return strcmp(key_id, "release-key") == 0;
}

static int verify_signature(void *context, const char *key_id,
                            const void *message, size_t message_length,
                            const uint8_t *signature, size_t signature_length) {
    (void)context;
    (void)message;
    (void)message_length;
    return strcmp(key_id, "release-key") == 0 &&
        signature != NULL && signature_length == 6u &&
        memcmp(signature, "signed", 6u) == 0;
}

static void test_mesh_register_and_pn_counter(void) {
    dak_mesh_lww_register left = {2u, "alpha", 10, 0u};
    dak_mesh_lww_register right = {2u, "beta", 20, 0u};
    dak_mesh_lww_register merged;
    dak_mesh_lww_register replay;
    dak_mesh_pn_counter a = {0};
    dak_mesh_pn_counter b = {0};
    dak_mesh_pn_counter result;
    dak_mesh_pn_counter alias;
    dak_mesh_pn_counter other;
    int64_t value = 0;

    assert(dak_mesh_lww_merge(&left, &right, &merged) == DAK_MESH_OK);
    assert(merged.value == 20 && strcmp(merged.replica_id, "beta") == 0);
    assert(dak_mesh_lww_merge(&merged, &right, &replay) == DAK_MESH_OK);
    assert(replay.value == merged.value);
    right.value = 21;
    assert(dak_mesh_lww_merge(&merged, &right, &replay) == DAK_MESH_CONFLICT);

    a.count = 1u;
    (void)strcpy(a.components[0].replica_id, "replica-a");
    a.components[0].positive = 5u;
    a.components[0].negative = 1u;
    b.count = 2u;
    (void)strcpy(b.components[0].replica_id, "replica-a");
    b.components[0].positive = 7u;
    b.components[0].negative = 1u;
    (void)strcpy(b.components[1].replica_id, "replica-b");
    b.components[1].positive = 2u;
    assert(dak_mesh_pn_counter_merge(&a, &b, &result) == DAK_MESH_OK);
    assert(result.count == 2u);
    assert(dak_mesh_pn_counter_value(&result, &value) == DAK_MESH_OK);
    assert(value == 8);

    alias = a;
    other = b;
    assert(dak_mesh_pn_counter_merge(&alias, &other, &alias) == DAK_MESH_OK);
    assert(alias.count == 2u);
    assert(dak_mesh_pn_counter_value(&alias, &value) == DAK_MESH_OK);
    assert(value == 8);

    result.components[0].positive = (uint64_t)INT64_MAX;
    result.components[1].positive = (uint64_t)INT64_MAX;
    assert(dak_mesh_pn_counter_value(&result, &value) == DAK_MESH_OVERFLOW);
}

static void test_crypto_fabric(void) {
    static const char expected_abc[] =
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    const uint8_t signature[] = {'s','i','g','n','e','d'};
    uint8_t digest[DAK_CRYPTO_SHA256_BYTES];
    char hex[DAK_CRYPTO_SHA256_HEX_CAPACITY];
    char object_id[DAK_CRYPTO_SHA256_HEX_CAPACITY];
    dak_crypto_provider provider = {NULL, trusted_key, verify_signature};
    char invalid_digest[DAK_CRYPTO_SHA256_HEX_CAPACITY] = "short";

    assert(dak_crypto_sha256("abc", 3u, digest) == DAK_CRYPTO_OK);
    dak_crypto_sha256_hex(digest, hex);
    assert(strcmp(hex, expected_abc) == 0);
    assert(dak_crypto_object_id("abc", 3u, object_id) == DAK_CRYPTO_OK);
    assert(strcmp(object_id, expected_abc) != 0);

    assert(dak_crypto_verify_attestation(&provider, "release-key",
        "abc", 3u, hex, signature, sizeof signature) == DAK_CRYPTO_OK);
    assert(dak_crypto_verify_attestation(&provider, "unknown-key",
        "abc", 3u, hex, signature, sizeof signature) == DAK_CRYPTO_UNTRUSTED_KEY);
    assert(dak_crypto_verify_attestation(NULL, "release-key",
        "abc", 3u, hex, signature, sizeof signature) == DAK_CRYPTO_PROVIDER_UNAVAILABLE);
    assert(dak_crypto_verify_attestation(&provider, "release-key",
        "changed", 7u, hex, signature, sizeof signature) == DAK_CRYPTO_DIGEST_MISMATCH);
    assert(dak_crypto_verify_attestation(&provider, "release-key",
        "abc", 3u, invalid_digest, signature, sizeof signature) == DAK_CRYPTO_INVALID_ARGUMENT);
}

static void test_splinter_ledger(void) {
    dak_splinter_entry storage[4];
    dak_splinter_ledger ledger;
    dak_splinter_resolution_evidence evidence = {
        1u, 1u, 1u,
        "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    };
    const char *dependencies[] = {"storage"};
    uint64_t sequence = 0u;

    assert(dak_splinter_init(&ledger, storage, 4u) == DAK_SPLINTER_OK);
    assert(dak_splinter_open(&ledger, "SPL-LOW", "docs", DAK_SPLINTER_MEDIUM,
        "non-blocking documentation debt", &sequence) == DAK_SPLINTER_OK);
    assert(!dak_splinter_module_blocked(&ledger, "docs", NULL, 0u));
    assert(dak_splinter_open(&ledger, "SPL-1", "network", DAK_SPLINTER_HIGH,
        "offline replay has no durable receipt", &sequence) == DAK_SPLINTER_OK);
    assert(sequence == 2u);
    assert(dak_splinter_module_blocked(&ledger, "network", NULL, 0u));
    assert(dak_splinter_module_blocked(&ledger, "desktop", dependencies, 1u) == 0);
    assert(dak_splinter_resolve(&ledger, "SPL-1", &evidence) == DAK_SPLINTER_OK);
    assert(!dak_splinter_module_blocked(&ledger, "network", NULL, 0u));

    assert(dak_splinter_open(&ledger, "SPL-2", "storage", DAK_SPLINTER_CRITICAL,
        "journal recovery path unverified", &sequence) == DAK_SPLINTER_OK);
    assert(dak_splinter_module_blocked(&ledger, "desktop", dependencies, 1u));
    assert(dak_splinter_deploy_blocked(&ledger));
    evidence.contract_updated = 0u;
    assert(dak_splinter_resolve(&ledger, "SPL-2", &evidence) ==
        DAK_SPLINTER_EVIDENCE_REQUIRED);
    evidence.contract_updated = 1u;
    assert(dak_splinter_resolve(&ledger, "SPL-2", &evidence) == DAK_SPLINTER_OK);
    assert(!dak_splinter_deploy_blocked(&ledger));
}

static void test_power_governor(void) {
    dak_power_input_v1 input = {0};
    dak_power_decision_v1 decision;

    input.struct_size = (uint32_t)sizeof input;
    input.version = DAK_POWER_GOVERNOR_ABI_VERSION;
    assert(dak_power_governor_decide(&input, &decision) == DAK_POWER_OK);
    assert(decision.mode == DAK_POWER_UNKNOWN);
    assert(decision.telemetry_complete == 0u);

    input.valid_flags = DAK_POWER_TEMP_VALID | DAK_POWER_BATTERY_VALID;
    input.temperature_centi_c = 9200;
    input.battery_permille = 700u;
    assert(dak_power_governor_decide(&input, &decision) == DAK_POWER_OK);
    assert(decision.mode == DAK_POWER_THERMAL_HOLD);
    assert(decision.defer_background == 1u);

    input.temperature_centi_c = 5500;
    input.battery_permille = 50u;
    assert(dak_power_governor_decide(&input, &decision) == DAK_POWER_OK);
    assert(decision.mode == DAK_POWER_CONSERVE);

    input.deadline_critical = 1u;
    assert(dak_power_governor_decide(&input, &decision) == DAK_POWER_OK);
    assert(decision.mode == DAK_POWER_CRITICAL_WORK);
    assert(decision.keep_critical_runnable == 1u);

    input.battery_permille = 1001u;
    assert(dak_power_governor_decide(&input, &decision) == DAK_POWER_INVALID_TELEMETRY);
}

int main(void) {
    test_mesh_register_and_pn_counter();
    test_crypto_fabric();
    test_splinter_ledger();
    test_power_governor();
    return 0;
}
