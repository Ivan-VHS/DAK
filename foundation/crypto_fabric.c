#include "crypto_fabric.h"

#include <limits.h>
#ifdef DAK_CRYPTO_FREESTANDING
static void *dak_crypto_memcpy(void *destination, const void *source, size_t length)
{
    uint8_t *out = (uint8_t *)destination;
    const uint8_t *in = (const uint8_t *)source;
    for (size_t index = 0u; index < length; ++index) out[index] = in[index];
    return destination;
}
static void *dak_crypto_memset(void *destination, int value, size_t length)
{
    uint8_t *out = (uint8_t *)destination;
    for (size_t index = 0u; index < length; ++index) out[index] = (uint8_t)value;
    return destination;
}
#define memcpy dak_crypto_memcpy
#define memset dak_crypto_memset
#else
#include <string.h>
#endif

typedef struct dak_sha256_context {
    uint32_t state[8];
    uint64_t bit_count;
    uint8_t block[64];
    size_t block_length;
} dak_sha256_context;

static const uint32_t sha256_round_constants[64] = {
    UINT32_C(0x428a2f98), UINT32_C(0x71374491), UINT32_C(0xb5c0fbcf),
    UINT32_C(0xe9b5dba5), UINT32_C(0x3956c25b), UINT32_C(0x59f111f1),
    UINT32_C(0x923f82a4), UINT32_C(0xab1c5ed5), UINT32_C(0xd807aa98),
    UINT32_C(0x12835b01), UINT32_C(0x243185be), UINT32_C(0x550c7dc3),
    UINT32_C(0x72be5d74), UINT32_C(0x80deb1fe), UINT32_C(0x9bdc06a7),
    UINT32_C(0xc19bf174), UINT32_C(0xe49b69c1), UINT32_C(0xefbe4786),
    UINT32_C(0x0fc19dc6), UINT32_C(0x240ca1cc), UINT32_C(0x2de92c6f),
    UINT32_C(0x4a7484aa), UINT32_C(0x5cb0a9dc), UINT32_C(0x76f988da),
    UINT32_C(0x983e5152), UINT32_C(0xa831c66d), UINT32_C(0xb00327c8),
    UINT32_C(0xbf597fc7), UINT32_C(0xc6e00bf3), UINT32_C(0xd5a79147),
    UINT32_C(0x06ca6351), UINT32_C(0x14292967), UINT32_C(0x27b70a85),
    UINT32_C(0x2e1b2138), UINT32_C(0x4d2c6dfc), UINT32_C(0x53380d13),
    UINT32_C(0x650a7354), UINT32_C(0x766a0abb), UINT32_C(0x81c2c92e),
    UINT32_C(0x92722c85), UINT32_C(0xa2bfe8a1), UINT32_C(0xa81a664b),
    UINT32_C(0xc24b8b70), UINT32_C(0xc76c51a3), UINT32_C(0xd192e819),
    UINT32_C(0xd6990624), UINT32_C(0xf40e3585), UINT32_C(0x106aa070),
    UINT32_C(0x19a4c116), UINT32_C(0x1e376c08), UINT32_C(0x2748774c),
    UINT32_C(0x34b0bcb5), UINT32_C(0x391c0cb3), UINT32_C(0x4ed8aa4a),
    UINT32_C(0x5b9cca4f), UINT32_C(0x682e6ff3), UINT32_C(0x748f82ee),
    UINT32_C(0x78a5636f), UINT32_C(0x84c87814), UINT32_C(0x8cc70208),
    UINT32_C(0x90befffa), UINT32_C(0xa4506ceb), UINT32_C(0xbef9a3f7),
    UINT32_C(0xc67178f2)
};

static uint32_t rotate_right(uint32_t value, unsigned count) {
    return (value >> count) | (value << (32u - count));
}

static uint32_t load_be32(const uint8_t *bytes) {
    return ((uint32_t)bytes[0] << 24u) |
           ((uint32_t)bytes[1] << 16u) |
           ((uint32_t)bytes[2] << 8u) |
           (uint32_t)bytes[3];
}

static void store_be32(uint8_t *bytes, uint32_t value) {
    bytes[0] = (uint8_t)(value >> 24u);
    bytes[1] = (uint8_t)(value >> 16u);
    bytes[2] = (uint8_t)(value >> 8u);
    bytes[3] = (uint8_t)value;
}

static void sha256_transform(dak_sha256_context *context, const uint8_t block[64]) {
    uint32_t words[64];
    uint32_t a, b, c, d, e, f, g, h;
    size_t index;

    for (index = 0u; index < 16u; ++index)
        words[index] = load_be32(block + (index * 4u));
    for (index = 16u; index < 64u; ++index) {
        const uint32_t x = words[index - 15u];
        const uint32_t y = words[index - 2u];
        const uint32_t sigma0 = rotate_right(x, 7u) ^ rotate_right(x, 18u) ^ (x >> 3u);
        const uint32_t sigma1 = rotate_right(y, 17u) ^ rotate_right(y, 19u) ^ (y >> 10u);
        words[index] = words[index - 16u] + sigma0 + words[index - 7u] + sigma1;
    }

    a = context->state[0]; b = context->state[1];
    c = context->state[2]; d = context->state[3];
    e = context->state[4]; f = context->state[5];
    g = context->state[6]; h = context->state[7];

    for (index = 0u; index < 64u; ++index) {
        const uint32_t sum1 = rotate_right(e, 6u) ^ rotate_right(e, 11u) ^ rotate_right(e, 25u);
        const uint32_t choice = (e & f) ^ ((~e) & g);
        const uint32_t temp1 = h + sum1 + choice + sha256_round_constants[index] + words[index];
        const uint32_t sum0 = rotate_right(a, 2u) ^ rotate_right(a, 13u) ^ rotate_right(a, 22u);
        const uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t temp2 = sum0 + majority;
        h = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
    }

    context->state[0] += a; context->state[1] += b;
    context->state[2] += c; context->state[3] += d;
    context->state[4] += e; context->state[5] += f;
    context->state[6] += g; context->state[7] += h;
}

static void sha256_init(dak_sha256_context *context) {
    static const uint32_t initial_state[8] = {
        UINT32_C(0x6a09e667), UINT32_C(0xbb67ae85),
        UINT32_C(0x3c6ef372), UINT32_C(0xa54ff53a),
        UINT32_C(0x510e527f), UINT32_C(0x9b05688c),
        UINT32_C(0x1f83d9ab), UINT32_C(0x5be0cd19)
    };
    memcpy(context->state, initial_state, sizeof initial_state);
    context->bit_count = 0u;
    context->block_length = 0u;
    memset(context->block, 0, sizeof context->block);
}

static int sha256_update(
    dak_sha256_context *context,
    const void *data,
    size_t length
) {
    const uint8_t *input = (const uint8_t *)data;
    size_t offset = 0u;

    if (context == NULL || (length > 0u && data == NULL) ||
        (uintmax_t)length > (uintmax_t)((UINT64_MAX - context->bit_count) / UINT64_C(8)))
        return 0;

    context->bit_count += (uint64_t)length * UINT64_C(8);
    while (offset < length) {
        size_t amount = sizeof context->block - context->block_length;
        if (amount > length - offset) amount = length - offset;
        memcpy(context->block + context->block_length, input + offset, amount);
        context->block_length += amount;
        offset += amount;
        if (context->block_length == sizeof context->block) {
            sha256_transform(context, context->block);
            context->block_length = 0u;
        }
    }
    return 1;
}

static void sha256_finish(dak_sha256_context *context, uint8_t digest[32]) {
    const uint64_t total_bits = context->bit_count;
    size_t index;

    context->block[context->block_length++] = UINT8_C(0x80);
    if (context->block_length > 56u) {
        while (context->block_length < 64u)
            context->block[context->block_length++] = 0u;
        sha256_transform(context, context->block);
        context->block_length = 0u;
    }
    while (context->block_length < 56u)
        context->block[context->block_length++] = 0u;
    for (index = 0u; index < 8u; ++index)
        context->block[63u - index] = (uint8_t)(total_bits >> (index * 8u));
    sha256_transform(context, context->block);
    for (index = 0u; index < 8u; ++index)
        store_be32(digest + (index * 4u), context->state[index]);
    memset(context, 0, sizeof *context);
}

static int parse_hex_digest(
    const char text[DAK_CRYPTO_SHA256_HEX_CAPACITY],
    uint8_t bytes[DAK_CRYPTO_SHA256_BYTES]
) {
    size_t index;
    if (text == NULL || bytes == NULL) return 0;
    for (index = 0u; index < DAK_CRYPTO_SHA256_HEX_CAPACITY; ++index) {
        if (text[index] == '\\0') {
            if (index != DAK_CRYPTO_SHA256_HEX_CAPACITY - 1u) return 0;
            break;
        }
    }
    if (index != DAK_CRYPTO_SHA256_HEX_CAPACITY - 1u) return 0;
    for (index = 0u; index < DAK_CRYPTO_SHA256_BYTES; ++index) {
        const unsigned char high = (unsigned char)text[index * 2u];
        const unsigned char low = (unsigned char)text[index * 2u + 1u];
        unsigned high_value;
        unsigned low_value;

        if (high >= '0' && high <= '9') high_value = (unsigned)(high - '0');
        else if (high >= 'a' && high <= 'f') high_value = (unsigned)(high - 'a' + 10u);
        else if (high >= 'A' && high <= 'F') high_value = (unsigned)(high - 'A' + 10u);
        else return 0;

        if (low >= '0' && low <= '9') low_value = (unsigned)(low - '0');
        else if (low >= 'a' && low <= 'f') low_value = (unsigned)(low - 'a' + 10u);
        else if (low >= 'A' && low <= 'F') low_value = (unsigned)(low - 'A' + 10u);
        else return 0;

        bytes[index] = (uint8_t)((high_value << 4u) | low_value);
    }
    return text[64] == '\0';
}

static int constant_time_equal(const uint8_t *left, const uint8_t *right, size_t length) {
    unsigned difference = 0u;
    size_t index;
    for (index = 0u; index < length; ++index)
        difference |= (unsigned)(left[index] ^ right[index]);
    return difference == 0u;
}

dak_crypto_status dak_crypto_sha256(
    const void *data,
    size_t length,
    uint8_t out_digest[DAK_CRYPTO_SHA256_BYTES]
) {
    dak_sha256_context context;
    if (out_digest == NULL || (length > 0u && data == NULL))
        return DAK_CRYPTO_INVALID_ARGUMENT;
    sha256_init(&context);
    if (!sha256_update(&context, data, length)) {
        memset(&context, 0, sizeof context);
        return DAK_CRYPTO_INVALID_ARGUMENT;
    }
    sha256_finish(&context, out_digest);
    return DAK_CRYPTO_OK;
}

void dak_crypto_sha256_hex(
    const uint8_t digest[DAK_CRYPTO_SHA256_BYTES],
    char out_hex[DAK_CRYPTO_SHA256_HEX_CAPACITY]
) {
    static const char digits[] = "0123456789abcdef";
    size_t index;
    if (digest == NULL || out_hex == NULL) return;
    for (index = 0u; index < DAK_CRYPTO_SHA256_BYTES; ++index) {
        out_hex[index * 2u] = digits[digest[index] >> 4u];
        out_hex[index * 2u + 1u] = digits[digest[index] & UINT8_C(0x0f)];
    }
    out_hex[64] = '\0';
}

dak_crypto_status dak_crypto_object_id(
    const void *data,
    size_t length,
    char out_id[DAK_CRYPTO_SHA256_HEX_CAPACITY]
) {
    static const uint8_t domain[] = {
        'D','A','K','-','C','A','S','-','V','1',0
    };
    dak_sha256_context context;
    uint8_t encoded_length[8];
    uint8_t digest[DAK_CRYPTO_SHA256_BYTES];
    uint64_t length_value;
    size_t index;

    if (out_id == NULL || (length > 0u && data == NULL) ||
        (uintmax_t)length > (uintmax_t)(UINT64_MAX / UINT64_C(8)))
        return DAK_CRYPTO_INVALID_ARGUMENT;

    length_value = (uint64_t)length;
    for (index = 0u; index < sizeof encoded_length; ++index)
        encoded_length[7u - index] = (uint8_t)(length_value >> (index * 8u));

    sha256_init(&context);
    if (!sha256_update(&context, domain, sizeof domain) ||
        !sha256_update(&context, encoded_length, sizeof encoded_length) ||
        !sha256_update(&context, data, length)) {
        memset(&context, 0, sizeof context);
        return DAK_CRYPTO_INVALID_ARGUMENT;
    }
    sha256_finish(&context, digest);
    dak_crypto_sha256_hex(digest, out_id);
    memset(digest, 0, sizeof digest);
    return DAK_CRYPTO_OK;
}

dak_crypto_status dak_crypto_verify_attestation(
    const dak_crypto_provider *provider,
    const char *key_id,
    const void *payload,
    size_t payload_length,
    const char expected_digest[DAK_CRYPTO_SHA256_HEX_CAPACITY],
    const uint8_t *signature,
    size_t signature_length
) {
    uint8_t expected[DAK_CRYPTO_SHA256_BYTES];
    uint8_t actual[DAK_CRYPTO_SHA256_BYTES];
    dak_crypto_status status;

    if (key_id == NULL || key_id[0] == '\0' || expected_digest == NULL ||
        (payload_length > 0u && payload == NULL) ||
        signature == NULL || signature_length == 0u)
        return DAK_CRYPTO_INVALID_ARGUMENT;

    if (provider == NULL || provider->key_is_trusted == NULL ||
        provider->verify_signature == NULL)
        return DAK_CRYPTO_PROVIDER_UNAVAILABLE;

    if (!parse_hex_digest(expected_digest, expected))
        return DAK_CRYPTO_INVALID_ARGUMENT;

    status = dak_crypto_sha256(payload, payload_length, actual);
    if (status != DAK_CRYPTO_OK) return status;
    if (!constant_time_equal(expected, actual, sizeof expected)) {
        memset(expected, 0, sizeof expected);
        memset(actual, 0, sizeof actual);
        return DAK_CRYPTO_DIGEST_MISMATCH;
    }
    memset(expected, 0, sizeof expected);
    memset(actual, 0, sizeof actual);

    if (provider->key_is_trusted(provider->context, key_id) == 0)
        return DAK_CRYPTO_UNTRUSTED_KEY;

    if (provider->verify_signature(provider->context, key_id, payload,
            payload_length, signature, signature_length) == 0)
        return DAK_CRYPTO_SIGNATURE_INVALID;

    return DAK_CRYPTO_OK;
}
