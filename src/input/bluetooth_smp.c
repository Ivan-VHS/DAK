#include "dak/input/bluetooth_smp.h"

#include <string.h>

#define SMP_PAIRING_REQUEST 0x01U
#define SMP_PAIRING_RESPONSE 0x02U
#define SMP_PAIRING_CONFIRM 0x03U
#define SMP_PAIRING_RANDOM 0x04U
#define SMP_PAIRING_FAILED 0x05U
#define SMP_PAIRING_PUBLIC_KEY 0x0cU
#define SMP_PAIRING_DHKEY_CHECK 0x0dU

#define SMP_AUTH_BONDING 0x01U
#define SMP_AUTH_MITM 0x04U
#define SMP_AUTH_SECURE_CONNECTIONS 0x08U

static int cmac(dak_bt_smp *smp, const uint8_t key[16],
                const uint8_t *message, size_t length, uint8_t output[16])
{
    return smp->crypto.aes_cmac(
        smp->crypto.context, key, message, length, output);
}

static dak_bt_smp_status send_pdu(
    dak_bt_smp *smp, uint8_t opcode, const uint8_t *payload, size_t length)
{
    uint8_t pdu[65];
    if (length > sizeof(pdu) - 1U) return DAK_BT_SMP_INVALID_PDU;
    pdu[0] = opcode;
    if (length != 0U) memcpy(pdu + 1U, payload, length);
    return smp->ops.send_smp(smp->ops.context, pdu, length + 1U)
        ? DAK_BT_SMP_OK : DAK_BT_SMP_TRANSPORT_FAILURE;
}

static void fail_pairing(dak_bt_smp *smp, uint8_t reason)
{
    (void)send_pdu(smp, SMP_PAIRING_FAILED, &reason, 1U);
    memset(smp->local_private_key, 0, sizeof(smp->local_private_key));
    memset(smp->shared_secret, 0, sizeof(smp->shared_secret));
    memset(smp->ltk, 0, sizeof(smp->ltk));
    smp->state = DAK_BT_SMP_FAILED;
}

static int compute_f4(
    dak_bt_smp *smp, const uint8_t u[32], const uint8_t v[32],
    const uint8_t x[16], uint8_t z, uint8_t output[16])
{
    uint8_t message[65];
    memcpy(message, u, 32U);
    memcpy(message + 32U, v, 32U);
    message[64] = z;
    return cmac(smp, x, message, sizeof(message), output);
}

static int compute_f5(
    dak_bt_smp *smp, const uint8_t dhkey[32],
    const uint8_t n1[16], const uint8_t n2[16],
    const uint8_t a1[7], const uint8_t a2[7],
    uint8_t mac_key[16], uint8_t ltk[16])
{
    static const uint8_t salt[16] = {
        0x6cU,0x88U,0x83U,0x91U,0xaaU,0xf5U,0xa5U,0x38U,
        0x60U,0x37U,0x0bU,0xdbU,0x5aU,0x60U,0x83U,0xbeU
    };
    uint8_t t[16];
    uint8_t message[53];
    if (!cmac(smp, salt, dhkey, 32U, t)) return 0;
    memcpy(message, "btle", 4U);
    memcpy(message + 5U, n1, 16U);
    memcpy(message + 21U, n2, 16U);
    memcpy(message + 37U, a1, 7U);
    memcpy(message + 44U, a2, 7U);
    message[4] = 0U;
    if (!cmac(smp, t, message, sizeof(message), mac_key)) return 0;
    message[4] = 1U;
    if (!cmac(smp, t, message, sizeof(message), ltk)) return 0;
    memset(t, 0, sizeof(t));
    memset(message, 0, sizeof(message));
    return 1;
}

static int compute_f6(
    dak_bt_smp *smp, const uint8_t key[16],
    const uint8_t n1[16], const uint8_t n2[16],
    const uint8_t r[16], const uint8_t io[3],
    const uint8_t a1[7], const uint8_t a2[7], uint8_t output[16])
{
    uint8_t message[65];
    memcpy(message, n1, 16U);
    memcpy(message + 16U, n2, 16U);
    memcpy(message + 32U, r, 16U);
    memcpy(message + 48U, io, 3U);
    memcpy(message + 51U, a1, 7U);
    memcpy(message + 58U, a2, 7U);
    return cmac(smp, key, message, sizeof(message), output);
}

static int compute_g2(
    dak_bt_smp *smp, const uint8_t u[32], const uint8_t v[32],
    const uint8_t x[16], const uint8_t y[16], uint32_t *value)
{
    uint8_t message[80], mac[16];
    uint32_t number;
    memcpy(message, u, 32U);
    memcpy(message + 32U, v, 32U);
    memcpy(message + 64U, y, 16U);
    if (!cmac(smp, x, message, sizeof(message), mac)) return 0;
    number = (uint32_t)mac[12] | ((uint32_t)mac[13] << 8U) |
             ((uint32_t)mac[14] << 16U) | ((uint32_t)mac[15] << 24U);
    *value = number % 1000000U;
    memset(mac, 0, sizeof(mac));
    memset(message, 0, sizeof(message));
    return 1;
}

dak_bt_smp_status dak_bt_smp_init(
    dak_bt_smp *smp, const dak_bt_smp_ops *ops,
    const dak_bt_smp_crypto *crypto,
    const uint8_t local_address[7], const uint8_t peer_address[7],
    int initiator, uint8_t io_capability)
{
    if (smp == NULL || ops == NULL || crypto == NULL ||
        local_address == NULL || peer_address == NULL ||
        ops->send_smp == NULL || crypto->random_bytes == NULL ||
        crypto->aes_cmac == NULL || crypto->p256_generate == NULL ||
        crypto->p256_validate == NULL || crypto->p256_shared_secret == NULL ||
        crypto->confirm_numeric == NULL || crypto->start_encryption == NULL ||
        (io_capability > 4U))
        return DAK_BT_SMP_INVALID_ARGUMENT;
    memset(smp, 0, sizeof(*smp));
    smp->ops = *ops;
    smp->crypto = *crypto;
    memcpy(smp->local_address, local_address, 7U);
    memcpy(smp->peer_address, peer_address, 7U);
    smp->initiator = initiator != 0 ? 1U : 0U;
    smp->key_size = 16U;
    smp->local_io_capability[0] = io_capability;
    smp->local_io_capability[1] = 0U; /* no OOB */
    smp->local_io_capability[2] =
        SMP_AUTH_BONDING | SMP_AUTH_MITM | SMP_AUTH_SECURE_CONNECTIONS;
    smp->state = DAK_BT_SMP_IDLE;
    return DAK_BT_SMP_OK;
}

dak_bt_smp_status dak_bt_smp_start(dak_bt_smp *smp)
{
    uint8_t request[6];
    if (smp == NULL || smp->state != DAK_BT_SMP_IDLE)
        return DAK_BT_SMP_WRONG_STATE;
    request[0] = smp->local_io_capability[0];
    request[1] = smp->local_io_capability[1];
    request[2] = smp->local_io_capability[2];
    request[3] = 16U;
    request[4] = 0x02U; /* identity key distribution */
    request[5] = 0x02U;
    {
        dak_bt_smp_status status = send_pdu(smp, SMP_PAIRING_REQUEST,
                                             request, sizeof(request));
        if (status != DAK_BT_SMP_OK) return status;
    }
    smp->state = DAK_BT_SMP_WAIT_PAIRING_RESPONSE;
    return DAK_BT_SMP_OK;
}

dak_bt_smp_status dak_bt_smp_receive(
    dak_bt_smp *smp, const uint8_t *pdu, size_t length)
{
    uint8_t payload[64];
    if (smp == NULL || pdu == NULL || length == 0U)
        return DAK_BT_SMP_INVALID_ARGUMENT;
    if (smp->state == DAK_BT_SMP_FAILED || smp->state == DAK_BT_SMP_PAIRED)
        return DAK_BT_SMP_WRONG_STATE;
    if (pdu[0] == SMP_PAIRING_FAILED) {
        smp->state = DAK_BT_SMP_FAILED;
        return DAK_BT_SMP_POLICY_REJECTED;
    }

    if (smp->state == DAK_BT_SMP_WAIT_PAIRING_RESPONSE) {
        if (pdu[0] != SMP_PAIRING_RESPONSE || length != 7U)
            return DAK_BT_SMP_INVALID_PDU;
        memcpy(smp->peer_io_capability, pdu + 1U, 3U);
        if ((pdu[3] & SMP_AUTH_SECURE_CONNECTIONS) == 0U ||
            (pdu[3] & SMP_AUTH_MITM) == 0U ||
            (pdu[3] & SMP_AUTH_BONDING) == 0U ||
            pdu[4] < 7U || pdu[4] > 16U) {
            fail_pairing(smp, 0x05U); /* Authentication requirements */
            return DAK_BT_SMP_POLICY_REJECTED;
        }
        smp->key_size = pdu[4];
        if (!smp->crypto.p256_generate(
                smp->crypto.context, smp->local_private_key,
                smp->local_public_key)) {
            fail_pairing(smp, 0x08U);
            return DAK_BT_SMP_CRYPTO_FAILURE;
        }
        {
            dak_bt_smp_status status = send_pdu(
                smp, SMP_PAIRING_PUBLIC_KEY, smp->local_public_key, 64U);
            if (status != DAK_BT_SMP_OK) {
                fail_pairing(smp, 0x08U);
                return status;
            }
        }
        smp->state = DAK_BT_SMP_WAIT_PUBLIC_KEY;
        return DAK_BT_SMP_OK;
    }

    if (smp->state == DAK_BT_SMP_WAIT_PUBLIC_KEY) {
        if (pdu[0] != SMP_PAIRING_PUBLIC_KEY || length != 65U)
            return DAK_BT_SMP_INVALID_PDU;
        memcpy(smp->peer_public_key, pdu + 1U, 64U);
        if (!smp->crypto.p256_validate(
                smp->crypto.context, smp->peer_public_key) ||
            !smp->crypto.p256_shared_secret(
                smp->crypto.context, smp->local_private_key,
                smp->peer_public_key, smp->shared_secret) ||
            !smp->crypto.random_bytes(
                smp->crypto.context, smp->local_nonce, 16U) ||
            !compute_f4(smp, smp->local_public_key,
                        smp->peer_public_key, smp->local_nonce, 0U,
                        smp->local_confirm)) {
            fail_pairing(smp, 0x08U);
            return DAK_BT_SMP_CRYPTO_FAILURE;
        }
        {
            dak_bt_smp_status status = send_pdu(
                smp, SMP_PAIRING_CONFIRM, smp->local_confirm, 16U);
            if (status != DAK_BT_SMP_OK) {
                fail_pairing(smp, 0x08U);
                return status;
            }
        }
        smp->state = DAK_BT_SMP_WAIT_CONFIRM;
        return DAK_BT_SMP_OK;
    }

    if (smp->state == DAK_BT_SMP_WAIT_CONFIRM) {
        if (pdu[0] != SMP_PAIRING_CONFIRM || length != 17U)
            return DAK_BT_SMP_INVALID_PDU;
        memcpy(smp->peer_confirm, pdu + 1U, 16U);
        {
            dak_bt_smp_status status = send_pdu(
                smp, SMP_PAIRING_RANDOM, smp->local_nonce, 16U);
            if (status != DAK_BT_SMP_OK) {
                fail_pairing(smp, 0x08U);
                return status;
            }
        }
        smp->state = DAK_BT_SMP_WAIT_RANDOM;
        return DAK_BT_SMP_OK;
    }

    if (smp->state == DAK_BT_SMP_WAIT_RANDOM) {
        uint8_t expected_confirm[16];
        uint8_t zero[16] = {0};
        uint8_t local_check[16], peer_check[16];
        uint32_t numeric_value;
        if (pdu[0] != SMP_PAIRING_RANDOM || length != 17U)
            return DAK_BT_SMP_INVALID_PDU;
        memcpy(smp->peer_nonce, pdu + 1U, 16U);
        if (!compute_f4(smp, smp->peer_public_key, smp->local_public_key,
                        smp->peer_nonce, 0U, expected_confirm) ||
            memcmp(expected_confirm, smp->peer_confirm, 16U) != 0) {
            fail_pairing(smp, 0x04U); /* Confirm value failed */
            return DAK_BT_SMP_CONFIRMATION_REJECTED;
        }

        const uint8_t *n1 = smp->initiator != 0 ? smp->local_nonce : smp->peer_nonce;
        const uint8_t *n2 = smp->initiator != 0 ? smp->peer_nonce : smp->local_nonce;
        const uint8_t *a1 = smp->initiator != 0 ? smp->local_address : smp->peer_address;
        const uint8_t *a2 = smp->initiator != 0 ? smp->peer_address : smp->local_address;
        if (!compute_f5(smp, smp->shared_secret, n1, n2, a1, a2,
                        smp->mac_key, smp->ltk) ||
            !compute_g2(smp, smp->initiator != 0
                    ? smp->local_public_key : smp->peer_public_key,
                smp->initiator != 0
                    ? smp->peer_public_key : smp->local_public_key,
                n1, n2, &numeric_value)) {
            fail_pairing(smp, 0x08U);
            return DAK_BT_SMP_CRYPTO_FAILURE;
        }
        if (!smp->crypto.confirm_numeric(smp->crypto.context, numeric_value)) {
            fail_pairing(smp, 0x0cU); /* Numeric comparison failed */
            return DAK_BT_SMP_CONFIRMATION_REJECTED;
        }
        if (!compute_f6(smp, smp->mac_key, n1, n2, zero,
                        smp->local_io_capability, a1, a2, local_check) ||
            !compute_f6(smp, smp->mac_key, n2, n1, zero,
                        smp->peer_io_capability, a2, a1, peer_check)) {
            fail_pairing(smp, 0x08U);
            return DAK_BT_SMP_CRYPTO_FAILURE;
        }
        (void)peer_check;
        {
            dak_bt_smp_status status = send_pdu(
                smp, SMP_PAIRING_DHKEY_CHECK, local_check, 16U);
            if (status != DAK_BT_SMP_OK) {
                fail_pairing(smp, 0x08U);
                return status;
            }
        }
        memcpy(payload, local_check, 16U);
        smp->state = DAK_BT_SMP_WAIT_DHKEY_CHECK;
        memset(expected_confirm, 0, sizeof(expected_confirm));
        memset(local_check, 0, sizeof(local_check));
        memset(peer_check, 0, sizeof(peer_check));
        return DAK_BT_SMP_OK;
    }

    if (smp->state == DAK_BT_SMP_WAIT_DHKEY_CHECK) {
        uint8_t zero[16] = {0};
        uint8_t expected[16];
        const uint8_t *n1 = smp->initiator != 0 ? smp->peer_nonce : smp->local_nonce;
        const uint8_t *n2 = smp->initiator != 0 ? smp->local_nonce : smp->peer_nonce;
        const uint8_t *a1 = smp->initiator != 0 ? smp->peer_address : smp->local_address;
        const uint8_t *a2 = smp->initiator != 0 ? smp->local_address : smp->peer_address;
        const uint8_t *io = smp->initiator != 0
            ? smp->peer_io_capability : smp->local_io_capability;
        if (pdu[0] != SMP_PAIRING_DHKEY_CHECK || length != 17U)
            return DAK_BT_SMP_INVALID_PDU;
        if (!compute_f6(smp, smp->mac_key, n1, n2, zero, io, a1, a2, expected) ||
            memcmp(expected, pdu + 1U, 16U) != 0) {
            fail_pairing(smp, 0x0bU); /* DHKey check failed */
            return DAK_BT_SMP_CONFIRMATION_REJECTED;
        }
        if (!smp->crypto.start_encryption(smp->crypto.context, smp->ltk)) {
            fail_pairing(smp, 0x08U);
            return DAK_BT_SMP_CRYPTO_FAILURE;
        }
        smp->state = DAK_BT_SMP_WAIT_ENCRYPTION;
        return DAK_BT_SMP_OK;
    }
    return DAK_BT_SMP_WRONG_STATE;
}

dak_bt_smp_status dak_bt_smp_encryption_changed(dak_bt_smp *smp, int success)
{
    if (smp == NULL || smp->state != DAK_BT_SMP_WAIT_ENCRYPTION)
        return DAK_BT_SMP_WRONG_STATE;
    if (success == 0) {
        fail_pairing(smp, 0x08U);
        return DAK_BT_SMP_CRYPTO_FAILURE;
    }
    memset(smp->local_private_key, 0, sizeof(smp->local_private_key));
    memset(smp->shared_secret, 0, sizeof(smp->shared_secret));
    smp->state = DAK_BT_SMP_PAIRED;
    return DAK_BT_SMP_OK;
}

const char *dak_bt_smp_status_name(dak_bt_smp_status status)
{
    switch (status) {
    case DAK_BT_SMP_OK: return "ok";
    case DAK_BT_SMP_INVALID_ARGUMENT: return "invalid-argument";
    case DAK_BT_SMP_INVALID_PDU: return "invalid-pdu";
    case DAK_BT_SMP_POLICY_REJECTED: return "pairing-policy-rejected";
    case DAK_BT_SMP_CRYPTO_FAILURE: return "crypto-failure";
    case DAK_BT_SMP_TRANSPORT_FAILURE: return "transport-failure";
    case DAK_BT_SMP_CONFIRMATION_REJECTED: return "confirmation-rejected";
    case DAK_BT_SMP_WRONG_STATE: return "wrong-state";
    default: return "unknown";
    }
}
