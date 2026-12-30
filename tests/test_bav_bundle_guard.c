#include "bav_file_guard.h"
#include "bav_file_events.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

static const char signed_payload[] = "BAV canonical test payload v1";
static const uint8_t test_signature[] = {0x5au, 0xa5u};

static int trusted_key(void *context, const char *key_id)
{
    (void)context;
    return key_id != NULL && strcmp(key_id, "bav-test-root") == 0;
}

static int verify_test_signature(
    void *context, const char *key_id,
    const void *message, size_t message_length,
    const uint8_t *signature, size_t signature_length)
{
    (void)context;
    if (!trusted_key(NULL, key_id) || message == NULL ||
        signature == NULL || message_length != sizeof(signed_payload) - 1u ||
        signature_length != sizeof(test_signature) ||
        memcmp(message, signed_payload, message_length) != 0)
        return 0;
    return memcmp(signature, test_signature, sizeof(test_signature)) == 0;
}

static void digest_hex(const void *bytes, size_t length, char output[65])
{
    uint8_t digest[DAK_CRYPTO_SHA256_BYTES];
    assert(dak_crypto_sha256(bytes, length, digest) == DAK_CRYPTO_OK);
    dak_crypto_sha256_hex(digest, output);
}

static void test_signed_bundle_activation_and_rollback(void)
{
    dak_bav_bundle_state state;
    dak_bav_bundle_rule rules[1] = {{0}};
    dak_bav_bundle_candidate candidate = {0};
    dak_crypto_provider provider = {0};
    char payload_digest[DAK_CRYPTO_SHA256_HEX_CAPACITY];
    static const uint8_t pattern[] = {'M', 'A', 'L', 'W', 'A', 'R', 'E'};

    dak_bav_bundle_state_init(&state);
    provider.key_is_trusted = trusted_key;
    provider.verify_signature = verify_test_signature;
    digest_hex(signed_payload, sizeof(signed_payload) - 1u, payload_digest);

    rules[0].id[0] = 'B'; rules[0].id[1] = 'A'; rules[0].id[2] = 'V';
    rules[0].id[3] = '-'; rules[0].id[4] = 'T'; rules[0].id[5] = 'E';
    rules[0].id[6] = 'S'; rules[0].id[7] = 'T'; rules[0].id[8] = '\0';
    rules[0].enabled = 1u;
    rules[0].kind = (uint8_t)DAK_BAV_RULE_BYTE_PATTERN;
    rules[0].severity = 4u;
    rules[0].verdict = (uint8_t)DAK_BAV_RULE_MALICIOUS;
    rules[0].value_length = (uint16_t)sizeof(pattern);
    memcpy(rules[0].value, pattern, sizeof(pattern));

    candidate.schema = DAK_BAV_BUNDLE_SCHEMA;
    candidate.bundle_id = "dak-core-test";
    candidate.publisher_key_id = "bav-test-root";
    candidate.target_os = "DAK";
    candidate.target_arch = "x86_64";
    candidate.signed_payload = signed_payload;
    candidate.signed_payload_length = sizeof(signed_payload) - 1u;
    candidate.payload_digest_hex = payload_digest;
    candidate.signature = test_signature;
    candidate.signature_length = sizeof(test_signature);
    candidate.sequence = 2u;
    candidate.created_epoch = 10u;
    candidate.expires_epoch = 500u;
    candidate.rollback_floor = 1u;
    candidate.rules = rules;
    candidate.rule_count = 1u;

    assert(dak_bav_bundle_activate(&state, NULL, &candidate, 100u, 1u) ==
        DAK_BAV_BUNDLE_CRYPTO_UNAVAILABLE);
    assert(state.active == 0u);
    assert(dak_bav_bundle_activate(&state, &provider, &candidate, 100u, 1u) ==
        DAK_BAV_BUNDLE_OK);
    assert(dak_bav_bundle_is_active(&state, 100u));
    assert(!dak_bav_bundle_is_active(&state, 500u));

    assert(dak_bav_bundle_activate(&state, &provider, &candidate, 100u, 1u) ==
        DAK_BAV_BUNDLE_ROLLBACK);
    assert(dak_bav_bundle_activate(&state, &provider, &candidate, 501u, 1u) ==
        DAK_BAV_BUNDLE_EXPIRED);
    assert(dak_bav_bundle_activate(&state, &provider, &candidate, 100u, 2u) ==
        DAK_BAV_BUNDLE_ROLLBACK);

    uint8_t bad_signature[sizeof(test_signature)] = {0u, 0u};
    candidate.sequence = 3u;
    candidate.signature = bad_signature;
    assert(dak_bav_bundle_activate(&state, &provider, &candidate, 100u, 2u) ==
        DAK_BAV_BUNDLE_BAD_SIGNATURE);
    assert(state.active != 0u && state.active_sequence == 2u);

    candidate.signature = test_signature;
    candidate.publisher_key_id = "untrusted";
    assert(dak_bav_bundle_activate(&state, &provider, &candidate, 100u, 2u) ==
        DAK_BAV_BUNDLE_UNTRUSTED_PUBLISHER);
    assert(state.active != 0u && state.active_sequence == 2u);
}

static void test_signed_bundle_scan_and_vfs_hooks(void)
{
    static duck_vfs vfs;
    static dak_bav_bundle_state bundle;
    dak_bav_file_guard guard;
    dak_vfs_security_hooks hooks;
    dak_bav_bundle_rule rules[1] = {{0}};
    dak_bav_bundle_candidate candidate = {0};
    dak_crypto_provider provider = {NULL, trusted_key, verify_test_signature};
    char payload_digest[DAK_CRYPTO_SHA256_HEX_CAPACITY];
    static dak_bav_file_event_ring events;
    uint64_t handle = 0u;
    size_t written = 0u;
    static const char malicious[] = "prefix-MALWARE-suffix";
    static const char clean[] = "ordinary signed application";

    dak_bav_bundle_state_init(&bundle);
    digest_hex(signed_payload, sizeof(signed_payload) - 1u, payload_digest);
    memcpy(rules[0].id, "BAV-TEST", sizeof("BAV-TEST"));
    rules[0].enabled = 1u;
    rules[0].kind = (uint8_t)DAK_BAV_RULE_BYTE_PATTERN;
    rules[0].severity = 4u;
    rules[0].verdict = (uint8_t)DAK_BAV_RULE_MALICIOUS;
    rules[0].value_length = 7u;
    memcpy(rules[0].value, "MALWARE", 7u);
    candidate.schema = DAK_BAV_BUNDLE_SCHEMA;
    candidate.bundle_id = "dak-core-test";
    candidate.publisher_key_id = "bav-test-root";
    candidate.target_os = "DAK";
    candidate.target_arch = "x86_64";
    candidate.signed_payload = signed_payload;
    candidate.signed_payload_length = sizeof(signed_payload) - 1u;
    candidate.payload_digest_hex = payload_digest;
    candidate.signature = test_signature;
    candidate.signature_length = sizeof(test_signature);
    candidate.sequence = 1u;
    candidate.created_epoch = 10u;
    candidate.expires_epoch = 500u;
    candidate.rollback_floor = 1u;
    candidate.rules = rules;
    candidate.rule_count = 1u;
    assert(dak_bav_bundle_activate(&bundle, &provider, &candidate, 100u, 0u) ==
        DAK_BAV_BUNDLE_OK);
    assert(dak_bav_file_guard_init(&guard, &bundle,
        DAK_BAV_FILE_GUARD_PROTECT, 4096u, 100u) == DAK_BAV_BUNDLE_OK);
    dak_bav_file_event_ring_init(&events);
    dak_bav_file_guard_set_event_sink(&guard, dak_bav_file_event_record, &events);

    duck_vfs_init(&vfs);
    assert(duck_vfs_create_file(&vfs, "/bad.exe", 128u, 0u, 0u) == DUCK_VFS_OK);
    assert(duck_vfs_create_file(&vfs, "/good.exe", 128u, 0u, 0u) == DUCK_VFS_OK);
    assert(duck_vfs_open(&vfs, "/bad.exe", DUCK_VFS_OPEN_WRITE, 7u, 0u, &handle) ==
        DUCK_VFS_OK);
    assert(duck_vfs_write(&vfs, handle, 7u, malicious, sizeof(malicious) - 1u,
        &written) == DUCK_VFS_OK);
    assert(duck_vfs_close(&vfs, handle, 7u) == DUCK_VFS_OK);
    assert(duck_vfs_open(&vfs, "/good.exe", DUCK_VFS_OPEN_WRITE, 7u, 0u, &handle) ==
        DUCK_VFS_OK);
    assert(duck_vfs_write(&vfs, handle, 7u, clean, sizeof(clean) - 1u,
        &written) == DUCK_VFS_OK);
    assert(duck_vfs_close(&vfs, handle, 7u) == DUCK_VFS_OK);

    hooks.context = &guard;
    hooks.admit = dak_bav_file_guard_vfs_admit;
    hooks.observe = dak_bav_file_guard_vfs_observe;
    assert(duck_vfs_set_security_hooks(&vfs, &hooks) == DUCK_VFS_OK);

    assert(duck_vfs_admit_execute(&vfs, "/bad.exe", 7u) ==
        DUCK_VFS_PERMISSION_DENIED);
    assert(duck_vfs_admit_execute(&vfs, "/good.exe", 7u) == DUCK_VFS_OK);
    assert(duck_vfs_open(&vfs, "/bad.exe", DUCK_VFS_OPEN_READ, 7u, 0u, &handle) ==
        DUCK_VFS_PERMISSION_DENIED);
    assert(duck_vfs_open(&vfs, "/good.exe", DUCK_VFS_OPEN_READ, 7u, 0u, &handle) ==
        DUCK_VFS_OK);
    assert(duck_vfs_close(&vfs, handle, 7u) == DUCK_VFS_OK);
    assert(events.count >= 4u);
    dak_bav_file_event latest;
    assert(dak_bav_file_event_read(&events, 0u, &latest));
    assert(latest.sequence != 0u && latest.owner_id == 7u);
    assert(strcmp(latest.path, "/good.exe") == 0);
    size_t malicious_events = 0u;
    for (size_t cursor = 0u; cursor < events.count; ++cursor) {
        dak_bav_file_event event;
        assert(dak_bav_file_event_read(&events, cursor, &event));
        if (event.verdict == (uint32_t)DAK_BAV_FILE_GUARD_MALICIOUS)
            ++malicious_events;
    }
    assert(malicious_events >= 2u);

    dak_bav_file_guard_set_epoch(&guard, 500u);
    assert(duck_vfs_admit_execute(&vfs, "/good.exe", 7u) ==
        DUCK_VFS_PERMISSION_DENIED);
}

int main(void)
{
    test_signed_bundle_activation_and_rollback();
    test_signed_bundle_scan_and_vfs_hooks();
    puts("DAK BAV signed bundle and file guard tests passed.");
    return 0;
}
