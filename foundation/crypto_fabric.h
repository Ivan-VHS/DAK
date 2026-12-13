#ifndef DAK_CRYPTO_FABRIC_H
#define DAK_CRYPTO_FABRIC_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CRYPTO_SHA256_BYTES 32u
#define DAK_CRYPTO_SHA256_HEX_CAPACITY 65u

typedef enum dak_crypto_status {
    DAK_CRYPTO_OK = 0,
    DAK_CRYPTO_INVALID_ARGUMENT = -1,
    DAK_CRYPTO_DIGEST_MISMATCH = -2,
    DAK_CRYPTO_PROVIDER_UNAVAILABLE = -3,
    DAK_CRYPTO_UNTRUSTED_KEY = -4,
    DAK_CRYPTO_SIGNATURE_INVALID = -5
} dak_crypto_status;

typedef int (*dak_crypto_key_trust_fn)(void *context, const char *key_id);
typedef int (*dak_crypto_signature_verify_fn)(
    void *context,
    const char *key_id,
    const void *message,
    size_t message_length,
    const uint8_t *signature,
    size_t signature_length
);

typedef struct dak_crypto_provider {
    void *context;
    dak_crypto_key_trust_fn key_is_trusted;
    dak_crypto_signature_verify_fn verify_signature;
} dak_crypto_provider;

/* Original DAK SHA-256 implementation; output is a 32-byte digest. */
dak_crypto_status dak_crypto_sha256(
    const void *data,
    size_t length,
    uint8_t out_digest[DAK_CRYPTO_SHA256_BYTES]
);

void dak_crypto_sha256_hex(
    const uint8_t digest[DAK_CRYPTO_SHA256_BYTES],
    char out_hex[DAK_CRYPTO_SHA256_HEX_CAPACITY]
);

/* Domain-separated CAS identifier. The digest algorithm is SHA-256 in v1. */
dak_crypto_status dak_crypto_object_id(
    const void *data,
    size_t length,
    char out_id[DAK_CRYPTO_SHA256_HEX_CAPACITY]
);

/* Checks byte identity, trusted key admission and a real external signature provider. */
dak_crypto_status dak_crypto_verify_attestation(
    const dak_crypto_provider *provider,
    const char *key_id,
    const void *payload,
    size_t payload_length,
    const char expected_digest[DAK_CRYPTO_SHA256_HEX_CAPACITY],
    const uint8_t *signature,
    size_t signature_length
);

#ifdef __cplusplus
}
#endif
#endif
