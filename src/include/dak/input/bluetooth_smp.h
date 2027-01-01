#ifndef DAK_INPUT_BLUETOOTH_SMP_H
#define DAK_INPUT_BLUETOOTH_SMP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_bt_smp_state {
    DAK_BT_SMP_IDLE = 0,
    DAK_BT_SMP_WAIT_PAIRING_RESPONSE = 1,
    DAK_BT_SMP_WAIT_PUBLIC_KEY = 2,
    DAK_BT_SMP_WAIT_CONFIRM = 3,
    DAK_BT_SMP_WAIT_RANDOM = 4,
    DAK_BT_SMP_WAIT_DHKEY_CHECK = 5,
    DAK_BT_SMP_WAIT_ENCRYPTION = 6,
    DAK_BT_SMP_PAIRED = 7,
    DAK_BT_SMP_FAILED = 8
} dak_bt_smp_state;

typedef enum dak_bt_smp_status {
    DAK_BT_SMP_OK = 0,
    DAK_BT_SMP_INVALID_ARGUMENT = 1,
    DAK_BT_SMP_INVALID_PDU = 2,
    DAK_BT_SMP_POLICY_REJECTED = 3,
    DAK_BT_SMP_CRYPTO_FAILURE = 4,
    DAK_BT_SMP_TRANSPORT_FAILURE = 5,
    DAK_BT_SMP_CONFIRMATION_REJECTED = 6,
    DAK_BT_SMP_WRONG_STATE = 7
} dak_bt_smp_status;

typedef struct dak_bt_smp_crypto {
    void *context;
    int (*random_bytes)(void *context, uint8_t *output, size_t length);
    int (*aes_cmac)(void *context, const uint8_t key[16],
                    const uint8_t *message, size_t message_length,
                    uint8_t output[16]);
    int (*p256_generate)(void *context, uint8_t private_key[32],
                         uint8_t public_key_xy[64]);
    int (*p256_validate)(void *context, const uint8_t public_key_xy[64]);
    int (*p256_shared_secret)(void *context, const uint8_t private_key[32],
                              const uint8_t peer_public_key_xy[64],
                              uint8_t shared_secret[32]);
    int (*confirm_numeric)(void *context, uint32_t six_digit_value);
    int (*start_encryption)(void *context, const uint8_t ltk[16]);
} dak_bt_smp_crypto;

typedef struct dak_bt_smp_ops {
    void *context;
    int (*send_smp)(void *context, const uint8_t *pdu, size_t pdu_length);
} dak_bt_smp_ops;

typedef struct dak_bt_smp {
    dak_bt_smp_ops ops;
    dak_bt_smp_crypto crypto;
    uint8_t local_address[7];
    uint8_t peer_address[7];
    uint8_t local_private_key[32];
    uint8_t local_public_key[64];
    uint8_t peer_public_key[64];
    uint8_t shared_secret[32];
    uint8_t local_nonce[16];
    uint8_t peer_nonce[16];
    uint8_t local_confirm[16];
    uint8_t peer_confirm[16];
    uint8_t mac_key[16];
    uint8_t ltk[16];
    uint8_t local_io_capability[3];
    uint8_t peer_io_capability[3];
    uint8_t state;
    uint8_t initiator;
    uint8_t key_size;
} dak_bt_smp;

dak_bt_smp_status dak_bt_smp_init(
    dak_bt_smp *smp, const dak_bt_smp_ops *ops,
    const dak_bt_smp_crypto *crypto,
    const uint8_t local_address[7], const uint8_t peer_address[7],
    int initiator, uint8_t io_capability);
dak_bt_smp_status dak_bt_smp_start(dak_bt_smp *smp);
dak_bt_smp_status dak_bt_smp_receive(
    dak_bt_smp *smp, const uint8_t *pdu, size_t pdu_length);
dak_bt_smp_status dak_bt_smp_encryption_changed(dak_bt_smp *smp, int success);
const char *dak_bt_smp_status_name(dak_bt_smp_status status);

#ifdef __cplusplus
}
#endif
#endif
