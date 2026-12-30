#include "bav_bundle.h"

static size_t bounded_length(const char *text, size_t maximum)
{
    size_t length = 0u;
    if (text == NULL) return 0u;
    while (length <= maximum && text[length] != '\0') ++length;
    return length;
}

static void copy_text(char *destination, size_t capacity, const char *source)
{
    size_t index = 0u;
    if (destination == NULL || capacity == 0u) return;
    if (source != NULL) {
        while (index + 1u < capacity && source[index] != '\0') {
            destination[index] = source[index];
            ++index;
        }
    }
    destination[index] = '\0';
}

static int text_equal(const char *left, const char *right)
{
    size_t index = 0u;
    if (left == NULL || right == NULL) return 0;
    while (left[index] != '\0' && right[index] != '\0') {
        if (left[index] != right[index]) return 0;
        ++index;
    }
    return left[index] == right[index];
}

static int digest_text_valid(const char *digest)
{
    if (bounded_length(digest, 64u) != 64u) return 0;
    for (size_t index = 0u; index < 64u; ++index) {
        const char value = digest[index];
        if (!((value >= '0' && value <= '9') ||
              (value >= 'a' && value <= 'f'))) return 0;
    }
    return 1;
}

static int rule_valid(const dak_bav_bundle_rule *rule)
{
    size_t id_length;
    if (rule == NULL || rule->enabled > 1u || rule->reserved != 0u)
        return 0;
    id_length = bounded_length(rule->id, DAK_BAV_BUNDLE_ID_MAX);
    if (id_length == 0u || id_length > DAK_BAV_BUNDLE_ID_MAX) return 0;
    if (rule->enabled == 0u) return 1;
    if (rule->verdict != (uint8_t)DAK_BAV_RULE_SUSPICIOUS &&
        rule->verdict != (uint8_t)DAK_BAV_RULE_MALICIOUS) return 0;
    if (rule->kind == (uint8_t)DAK_BAV_RULE_SHA256)
        return rule->value_length == DAK_CRYPTO_SHA256_BYTES;
    if (rule->kind == (uint8_t)DAK_BAV_RULE_BYTE_PATTERN)
        return rule->value_length != 0u &&
            rule->value_length <= DAK_BAV_BUNDLE_PATTERN_MAX;
    return 0;
}

static int value_equal(const uint8_t *left, const uint8_t *right, size_t length)
{
    uint8_t difference = 0u;
    for (size_t index = 0u; index < length; ++index)
        difference |= (uint8_t)(left[index] ^ right[index]);
    return difference == 0u;
}

static int pattern_matches(
    const uint8_t *bytes, size_t length,
    const uint8_t *pattern, size_t pattern_length)
{
    if (bytes == NULL || pattern == NULL || pattern_length == 0u ||
        pattern_length > length) return 0;
    for (size_t offset = 0u; offset <= length - pattern_length; ++offset) {
        size_t index = 0u;
        while (index < pattern_length && bytes[offset + index] == pattern[index])
            ++index;
        if (index == pattern_length) return 1;
    }
    return 0;
}

void dak_bav_bundle_state_init(dak_bav_bundle_state *state)
{
    uint8_t *bytes;
    if (state == NULL) return;
    bytes = (uint8_t *)state;
    for (size_t index = 0u; index < sizeof(*state); ++index) bytes[index] = 0u;
}

dak_bav_bundle_status dak_bav_bundle_activate(
    dak_bav_bundle_state *state,
    const dak_crypto_provider *provider,
    const dak_bav_bundle_candidate *candidate,
    uint64_t current_epoch,
    uint64_t persistent_rollback_floor)
{
    dak_crypto_status crypto_status;
    if (state == NULL || candidate == NULL || provider == NULL ||
        candidate->signed_payload == NULL || candidate->signed_payload_length == 0u ||
        candidate->signature == NULL || candidate->signature_length == 0u ||
        candidate->rules == NULL || candidate->rule_count == 0u)
        return provider == NULL ? DAK_BAV_BUNDLE_CRYPTO_UNAVAILABLE :
            DAK_BAV_BUNDLE_INVALID_ARGUMENT;

    if (!text_equal(candidate->schema, DAK_BAV_BUNDLE_SCHEMA) ||
        !text_equal(candidate->target_os, "DAK") ||
        !text_equal(candidate->target_arch, "x86_64") ||
        bounded_length(candidate->bundle_id, DAK_BAV_BUNDLE_ID_MAX) == 0u ||
        bounded_length(candidate->bundle_id, DAK_BAV_BUNDLE_ID_MAX) >
            DAK_BAV_BUNDLE_ID_MAX ||
        bounded_length(candidate->publisher_key_id, DAK_BAV_BUNDLE_KEY_ID_MAX) == 0u ||
        bounded_length(candidate->publisher_key_id, DAK_BAV_BUNDLE_KEY_ID_MAX) >
            DAK_BAV_BUNDLE_KEY_ID_MAX ||
        !digest_text_valid(candidate->payload_digest_hex) ||
        candidate->rule_count > DAK_BAV_BUNDLE_MAX_RULES ||
        candidate->created_epoch >= candidate->expires_epoch)
        return DAK_BAV_BUNDLE_INVALID_METADATA;

    if (current_epoch < candidate->created_epoch ||
        current_epoch >= candidate->expires_epoch)
        return DAK_BAV_BUNDLE_EXPIRED;

    if (candidate->sequence < candidate->rollback_floor ||
        candidate->sequence <= persistent_rollback_floor ||
        (state->active != 0u && candidate->sequence <= state->active_sequence))
        return DAK_BAV_BUNDLE_ROLLBACK;

    for (size_t index = 0u; index < candidate->rule_count; ++index) {
        if (!rule_valid(&candidate->rules[index]))
            return DAK_BAV_BUNDLE_INVALID_RULE;
    }

    crypto_status = dak_crypto_verify_attestation(
        provider,
        candidate->publisher_key_id,
        candidate->signed_payload,
        candidate->signed_payload_length,
        candidate->payload_digest_hex,
        candidate->signature,
        candidate->signature_length);
    if (crypto_status == DAK_CRYPTO_PROVIDER_UNAVAILABLE)
        return DAK_BAV_BUNDLE_CRYPTO_UNAVAILABLE;
    if (crypto_status == DAK_CRYPTO_UNTRUSTED_KEY)
        return DAK_BAV_BUNDLE_UNTRUSTED_PUBLISHER;
    if (crypto_status == DAK_CRYPTO_DIGEST_MISMATCH)
        return DAK_BAV_BUNDLE_BAD_DIGEST;
    if (crypto_status != DAK_CRYPTO_OK)
        return DAK_BAV_BUNDLE_BAD_SIGNATURE;

    /* Commit only after every metadata, rule and cryptographic check succeeds. */
    state->active = 0u;
    for (size_t index = 0u; index < candidate->rule_count; ++index)
        state->rules[index] = candidate->rules[index];
    for (size_t index = candidate->rule_count;
         index < DAK_BAV_BUNDLE_MAX_RULES; ++index) {
        uint8_t *bytes = (uint8_t *)&state->rules[index];
        for (size_t byte = 0u; byte < sizeof(state->rules[index]); ++byte)
            bytes[byte] = 0u;
    }
    state->rule_count = candidate->rule_count;
    state->active_sequence = candidate->sequence;
    state->active_expiry = candidate->expires_epoch;
    copy_text(state->bundle_id, sizeof(state->bundle_id), candidate->bundle_id);
    copy_text(state->publisher_key_id, sizeof(state->publisher_key_id),
              candidate->publisher_key_id);
    copy_text(state->payload_digest_hex, sizeof(state->payload_digest_hex),
              candidate->payload_digest_hex);
    state->active = 1u;
    return DAK_BAV_BUNDLE_OK;
}

int dak_bav_bundle_is_active(
    const dak_bav_bundle_state *state, uint64_t current_epoch)
{
    return state != NULL && state->active != 0u &&
        state->rule_count > 0u && state->rule_count <= DAK_BAV_BUNDLE_MAX_RULES &&
        current_epoch < state->active_expiry;
}

dak_bav_rule_verdict dak_bav_bundle_match(
    const dak_bav_bundle_state *state,
    const void *bytes,
    size_t length,
    uint64_t current_epoch,
    char matched_rule_id[DAK_BAV_BUNDLE_ID_MAX + 1u])
{
    uint8_t digest[DAK_CRYPTO_SHA256_BYTES];
    if (matched_rule_id != NULL) matched_rule_id[0] = '\0';
    static const uint8_t empty_bytes[1] = {0u};
    if (!dak_bav_bundle_is_active(state, current_epoch) ||
        (bytes == NULL && length != 0u)) return DAK_BAV_RULE_NO_MATCH;
    if (bytes == NULL) bytes = empty_bytes;
    if (dak_crypto_sha256(bytes, length, digest) != DAK_CRYPTO_OK)
        return 0;
    for (size_t index = 0u; index < state->rule_count; ++index) {
        const dak_bav_bundle_rule *rule = &state->rules[index];
        int matched = 0;
        if (rule->enabled == 0u || !rule_valid(rule)) continue;
        if (rule->kind == (uint8_t)DAK_BAV_RULE_SHA256) {
            matched = value_equal(digest, rule->value, DAK_CRYPTO_SHA256_BYTES);
        } else if (rule->kind == (uint8_t)DAK_BAV_RULE_BYTE_PATTERN) {
            matched = pattern_matches((const uint8_t *)bytes, length,
                rule->value, rule->value_length);
        }
        if (matched != 0) {
            if (matched_rule_id != NULL)
                copy_text(matched_rule_id, DAK_BAV_BUNDLE_ID_MAX + 1u, rule->id);
            return (dak_bav_rule_verdict)rule->verdict;
        }
    }
    return DAK_BAV_RULE_NO_MATCH;
}

const char *dak_bav_bundle_status_name(dak_bav_bundle_status status)
{
    switch (status) {
    case DAK_BAV_BUNDLE_OK: return "ok";
    case DAK_BAV_BUNDLE_INVALID_ARGUMENT: return "invalid argument";
    case DAK_BAV_BUNDLE_INVALID_METADATA: return "invalid metadata";
    case DAK_BAV_BUNDLE_EXPIRED: return "expired";
    case DAK_BAV_BUNDLE_ROLLBACK: return "rollback";
    case DAK_BAV_BUNDLE_INVALID_RULE: return "invalid rule";
    case DAK_BAV_BUNDLE_CRYPTO_UNAVAILABLE: return "cryptographic provider unavailable";
    case DAK_BAV_BUNDLE_UNTRUSTED_PUBLISHER: return "untrusted publisher";
    case DAK_BAV_BUNDLE_BAD_DIGEST: return "payload digest mismatch";
    case DAK_BAV_BUNDLE_BAD_SIGNATURE: return "signature invalid";
    case DAK_BAV_BUNDLE_CAPACITY: return "capacity";
    default: return "unknown BAV bundle status";
    }
}
