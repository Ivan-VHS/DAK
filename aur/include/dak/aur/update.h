#ifndef DAK_AUR_UPDATE_H
#define DAK_AUR_UPDATE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_AUR_VERSION_PARTS 3u
#define DAK_AUR_DIGEST_HEX_LENGTH 64u
#define DAK_AUR_ID_MAX 96u
#define DAK_AUR_ARCH_MAX 32u
#define DAK_AUR_SIGNER_MAX 96u
#define DAK_AUR_DEFAULT_BOOT_ATTEMPTS 3u

/* Canonical persistent journal envelope: fixed 64-byte little-endian wire form. */
#define DAK_AUR_JOURNAL_V1_MAGIC UINT32_C(0x31525541)
#define DAK_AUR_JOURNAL_V1_VERSION 1u
#define DAK_AUR_JOURNAL_V1_BYTES 64u

typedef enum dak_aur_status {
    DAK_AUR_OK = 0,
    DAK_AUR_INVALID_ARGUMENT,
    DAK_AUR_INVALID_MANIFEST,
    DAK_AUR_UNTRUSTED_SIGNATURE,
    DAK_AUR_WRONG_ARCHITECTURE,
    DAK_AUR_DOWNGRADE,
    DAK_AUR_SEQUENCE_ROLLBACK,
    DAK_AUR_RESOURCE_LIMIT,
    DAK_AUR_SLOT_UNAVAILABLE,
    DAK_AUR_WRITE_FAILED,
    DAK_AUR_PAYLOAD_INVALID,
    DAK_AUR_PERSIST_FAILED,
    DAK_AUR_BOOT_CONTROL_FAILED,
    DAK_AUR_INVALID_STATE,
    DAK_AUR_JOURNAL_CORRUPT
} dak_aur_status;

typedef enum dak_aur_slot {
    DAK_AUR_SLOT_A = 0,
    DAK_AUR_SLOT_B = 1,
    DAK_AUR_SLOT_INVALID = 255
} dak_aur_slot;

typedef enum dak_aur_phase {
    DAK_AUR_PHASE_IDLE = 0,
    DAK_AUR_PHASE_PREPARED,
    DAK_AUR_PHASE_BOOT_PENDING,
    DAK_AUR_PHASE_CONFIRMED,
    DAK_AUR_PHASE_ROLLBACK_PENDING,
    DAK_AUR_PHASE_ROLLED_BACK,
    DAK_AUR_PHASE_ABORTED
} dak_aur_phase;

typedef struct dak_aur_version {
    uint32_t part[DAK_AUR_VERSION_PARTS];
} dak_aur_version;

/* Manifest fields are untrusted input. The signature callback must verify the
 * canonical serialized manifest against the configured root/targets trust. */
typedef struct dak_aur_manifest {
    char package_id[DAK_AUR_ID_MAX];
    char architecture[DAK_AUR_ARCH_MAX];
    char signer[DAK_AUR_SIGNER_MAX];
    dak_aur_version version;
    uint64_t sequence;
    uint64_t payload_size;
    char sha256[DAK_AUR_DIGEST_HEX_LENGTH + 1u];
    uint32_t format_version;
    uint32_t security_epoch;
} dak_aur_manifest;

typedef struct dak_aur_record {
    uint64_t transaction_id;
    uint64_t release_sequence;
    dak_aur_version version;
    dak_aur_slot previous_slot;
    dak_aur_slot candidate_slot;
    dak_aur_phase phase;
    uint32_t boot_attempts;
    uint32_t attempt_limit;
} dak_aur_record;

/* Bytes 0..11 are magic/version/size, 12..15 are CRC32C, and 16..63 are
 * transaction_id, release_sequence, three version parts, slots, phase,
 * boot_attempts and attempt_limit, all encoded little-endian. Do not persist
 * native structs or compiler padding as an on-disk format. */
typedef struct dak_aur_journal_record_v1 {
    uint8_t bytes[DAK_AUR_JOURNAL_V1_BYTES];
} dak_aur_journal_record_v1;

typedef struct dak_aur_policy {
    const char *architecture;
    dak_aur_version installed_version;
    uint64_t installed_sequence;
    uint32_t minimum_security_epoch;
    uint64_t maximum_payload_size;
    uint64_t available_inactive_bytes;
    dak_aur_slot active_slot;
} dak_aur_policy;

/* These callbacks are narrow platform seams. Implementations must be backed by
 * DAK's trusted signature, durable-WAL, slot-write and boot-control services.
 * persist_record must return only after its record is durable. The v1 journal
 * callback receives a canonical little-endian, CRC32C-protected wire envelope.
 * CRC32C detects accidental corruption; it is not publisher authentication.
 * mark_slot_good must be idempotent. */
typedef struct dak_aur_ops {
    bool (*verify_manifest)(const dak_aur_manifest *manifest, void *context);
    bool (*write_inactive_slot)(dak_aur_slot slot,
                                const dak_aur_manifest *manifest,
                                void *context);
    bool (*verify_inactive_slot)(dak_aur_slot slot,
                                 const dak_aur_manifest *manifest,
                                 void *context);
    bool (*persist_record)(const dak_aur_record *record, void *context);
    bool (*arm_boot_slot)(dak_aur_slot candidate, void *context);
    bool (*restore_boot_slot)(dak_aur_slot previous, void *context);
    bool (*mark_slot_good)(dak_aur_slot slot, void *context);
    void *context;
    bool (*persist_journal_v1)(const dak_aur_journal_record_v1 *journal,
                               void *context);
} dak_aur_ops;

uint32_t dak_aur_crc32c(const void *data, size_t length);
dak_aur_status dak_aur_journal_record_seal_v1(
    const dak_aur_record *record,
    dak_aur_journal_record_v1 *journal
);
dak_aur_status dak_aur_journal_record_validate_v1(
    const dak_aur_journal_record_v1 *journal,
    dak_aur_record *record
);

dak_aur_status dak_aur_validate_manifest(const dak_aur_manifest *manifest);
int dak_aur_compare_version(const dak_aur_version *left,
                            const dak_aur_version *right);
dak_aur_slot dak_aur_inactive_slot(dak_aur_slot active);
dak_aur_status dak_aur_admit(const dak_aur_manifest *manifest,
                             const dak_aur_policy *policy,
                             const dak_aur_ops *ops);
dak_aur_status dak_aur_stage_and_arm(const dak_aur_manifest *manifest,
                                     const dak_aur_policy *policy,
                                     const dak_aur_ops *ops,
                                     uint64_t transaction_id,
                                     dak_aur_record *record);
dak_aur_status dak_aur_confirm_boot(const dak_aur_ops *ops,
                                    dak_aur_record *record,
                                    dak_aur_slot running_slot);
dak_aur_status dak_aur_report_boot_failure(const dak_aur_ops *ops,
                                           dak_aur_record *record,
                                           dak_aur_slot running_slot);
/* Retry ROLLBACK_PENDING, or recover a PENDING record once the previous
 * slot is confirmed as the currently running slot. */
dak_aur_status dak_aur_retry_rollback(const dak_aur_ops *ops,
                                      dak_aur_record *record,
                                      dak_aur_slot running_slot);

#ifdef __cplusplus
}
#endif

#endif
