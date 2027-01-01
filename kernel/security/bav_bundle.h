#ifndef DAK_BAV_BUNDLE_H
#define DAK_BAV_BUNDLE_H

#include <stddef.h>
#include <stdint.h>

#include "crypto_fabric.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_BAV_BUNDLE_SCHEMA "DAK.bav.security-bundle.v1"
#define DAK_BAV_BUNDLE_MAX_RULES 256u
#define DAK_BAV_BUNDLE_ID_MAX 64u
#define DAK_BAV_BUNDLE_KEY_ID_MAX 64u
#define DAK_BAV_BUNDLE_PATTERN_MAX 128u

typedef enum dak_bav_rule_kind {
    DAK_BAV_RULE_SHA256 = 1u,
    DAK_BAV_RULE_BYTE_PATTERN = 2u
} dak_bav_rule_kind;

typedef enum dak_bav_rule_verdict {
    DAK_BAV_RULE_NO_MATCH = 0u,
    DAK_BAV_RULE_SUSPICIOUS = 1u,
    DAK_BAV_RULE_MALICIOUS = 2u
} dak_bav_rule_verdict;

typedef enum dak_bav_bundle_status {
    DAK_BAV_BUNDLE_OK = 0,
    DAK_BAV_BUNDLE_INVALID_ARGUMENT = -1,
    DAK_BAV_BUNDLE_INVALID_METADATA = -2,
    DAK_BAV_BUNDLE_EXPIRED = -3,
    DAK_BAV_BUNDLE_ROLLBACK = -4,
    DAK_BAV_BUNDLE_INVALID_RULE = -5,
    DAK_BAV_BUNDLE_CRYPTO_UNAVAILABLE = -6,
    DAK_BAV_BUNDLE_UNTRUSTED_PUBLISHER = -7,
    DAK_BAV_BUNDLE_BAD_DIGEST = -8,
    DAK_BAV_BUNDLE_BAD_SIGNATURE = -9,
    DAK_BAV_BUNDLE_CAPACITY = -10
} dak_bav_bundle_status;

typedef struct dak_bav_bundle_rule {
    char id[DAK_BAV_BUNDLE_ID_MAX + 1u];
    uint8_t enabled;
    uint8_t kind;
    uint8_t severity;
    uint8_t verdict;
    uint16_t value_length;
    uint16_t reserved;
    uint8_t value[DAK_BAV_BUNDLE_PATTERN_MAX];
} dak_bav_bundle_rule;

/*
 * The caller must serialize bundle activation with file scanning. The state is
 * mutable and does not publish a persistent anti-rollback watermark by itself.
 *
 * Parsed view of the BAV v1 JSON document. signed_payload must be the exact
 * canonical byte representation covered by the detached signature. The JSON
 * parser lives in the unprivileged BAV distribution adapter; the kernel never
 * trusts caller-supplied parsed fields until the signature callback verifies
 * the exact payload bytes against the configured publisher trust store.
 */
typedef struct dak_bav_bundle_candidate {
    const char *schema;
    const char *bundle_id;
    const char *publisher_key_id;
    const char *target_os;
    const char *target_arch;
    const void *signed_payload;
    size_t signed_payload_length;
    const char *payload_digest_hex;
    const uint8_t *signature;
    size_t signature_length;
    uint64_t sequence;
    uint64_t created_epoch;
    uint64_t expires_epoch;
    uint64_t rollback_floor;
    const dak_bav_bundle_rule *rules;
    size_t rule_count;
} dak_bav_bundle_candidate;

typedef struct dak_bav_bundle_state {
    uint64_t active_sequence;
    uint64_t active_expiry;
    uint8_t active;
    uint8_t reserved[7];
    char bundle_id[DAK_BAV_BUNDLE_ID_MAX + 1u];
    char publisher_key_id[DAK_BAV_BUNDLE_KEY_ID_MAX + 1u];
    char payload_digest_hex[DAK_CRYPTO_SHA256_HEX_CAPACITY];
    size_t rule_count;
    dak_bav_bundle_rule rules[DAK_BAV_BUNDLE_MAX_RULES];
} dak_bav_bundle_state;

void dak_bav_bundle_state_init(dak_bav_bundle_state *state);

dak_bav_bundle_status dak_bav_bundle_activate(
    dak_bav_bundle_state *state,
    const dak_crypto_provider *provider,
    const dak_bav_bundle_candidate *candidate,
    uint64_t current_epoch,
    uint64_t persistent_rollback_floor
);

int dak_bav_bundle_is_active(
    const dak_bav_bundle_state *state, uint64_t current_epoch);

dak_bav_rule_verdict dak_bav_bundle_match(
    const dak_bav_bundle_state *state,
    const void *bytes,
    size_t length,
    uint64_t current_epoch,
    char matched_rule_id[DAK_BAV_BUNDLE_ID_MAX + 1u]
);

const char *dak_bav_bundle_status_name(dak_bav_bundle_status status);

#ifdef __cplusplus
}
#endif

#endif
