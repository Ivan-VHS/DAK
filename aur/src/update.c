#include "dak/aur/update.h"

#include <string.h>

static bool bounded_string(const char *value, size_t capacity) {
    return value != NULL && capacity > 0u &&
           memchr(value, '\0', capacity) != NULL && value[0] != '\0';
}

static bool valid_digest(const char *digest) {
    size_t index;
    if (!bounded_string(digest, DAK_AUR_DIGEST_HEX_LENGTH + 1u) ||
        strlen(digest) != DAK_AUR_DIGEST_HEX_LENGTH) {
        return false;
    }
    for (index = 0u; index < DAK_AUR_DIGEST_HEX_LENGTH; ++index) {
        const char ch = digest[index];
        if (!((ch >= '0' && ch <= '9') ||
              (ch >= 'a' && ch <= 'f') ||
              (ch >= 'A' && ch <= 'F'))) {
            return false;
        }
    }
    return true;
}

static bool valid_version(const dak_aur_version *version) {
    return version != NULL;
}

static bool valid_slot(dak_aur_slot slot) {
    return slot == DAK_AUR_SLOT_A || slot == DAK_AUR_SLOT_B;
}

static bool valid_ops(const dak_aur_ops *ops) {
    return ops != NULL && ops->verify_manifest != NULL &&
           ops->write_inactive_slot != NULL &&
           ops->verify_inactive_slot != NULL &&
           ops->persist_record != NULL && ops->arm_boot_slot != NULL &&
           ops->restore_boot_slot != NULL && ops->mark_slot_good != NULL;
}

static bool valid_recovery_record(const dak_aur_record *record) {
    return record != NULL && record->transaction_id != 0u &&
           record->release_sequence != 0u &&
           valid_slot(record->previous_slot) &&
           valid_slot(record->candidate_slot) &&
           record->previous_slot != record->candidate_slot &&
           record->attempt_limit != 0u &&
           record->boot_attempts <= record->attempt_limit;
}

dak_aur_status dak_aur_validate_manifest(const dak_aur_manifest *manifest) {
    if (manifest == NULL) {
        return DAK_AUR_INVALID_ARGUMENT;
    }
    if (!bounded_string(manifest->package_id, sizeof(manifest->package_id)) ||
        !bounded_string(manifest->architecture, sizeof(manifest->architecture)) ||
        !bounded_string(manifest->signer, sizeof(manifest->signer)) ||
        !valid_digest(manifest->sha256) || manifest->format_version != 1u ||
        manifest->sequence == 0u || manifest->payload_size == 0u ||
        !valid_version(&manifest->version)) {
        return DAK_AUR_INVALID_MANIFEST;
    }
    return DAK_AUR_OK;
}

int dak_aur_compare_version(const dak_aur_version *left,
                            const dak_aur_version *right) {
    size_t index;
    if (left == NULL || right == NULL) {
        return 0;
    }
    for (index = 0u; index < DAK_AUR_VERSION_PARTS; ++index) {
        if (left->part[index] > right->part[index]) {
            return 1;
        }
        if (left->part[index] < right->part[index]) {
            return -1;
        }
    }
    return 0;
}

dak_aur_slot dak_aur_inactive_slot(dak_aur_slot active) {
    if (active == DAK_AUR_SLOT_A) {
        return DAK_AUR_SLOT_B;
    }
    if (active == DAK_AUR_SLOT_B) {
        return DAK_AUR_SLOT_A;
    }
    return DAK_AUR_SLOT_INVALID;
}

dak_aur_status dak_aur_admit(const dak_aur_manifest *manifest,
                             const dak_aur_policy *policy,
                             const dak_aur_ops *ops) {
    dak_aur_status status;
    if (policy == NULL || !valid_ops(ops) ||
        policy->architecture == NULL ||
        policy->architecture[0] == '\0' ||
        strlen(policy->architecture) >= DAK_AUR_ARCH_MAX) {
        return DAK_AUR_INVALID_ARGUMENT;
    }
    status = dak_aur_validate_manifest(manifest);
    if (status != DAK_AUR_OK) {
        return status;
    }
    if (!ops->verify_manifest(manifest, ops->context)) {
        return DAK_AUR_UNTRUSTED_SIGNATURE;
    }
    if (strcmp(manifest->architecture, policy->architecture) != 0) {
        return DAK_AUR_WRONG_ARCHITECTURE;
    }
    if (manifest->sequence <= policy->installed_sequence) {
        return DAK_AUR_SEQUENCE_ROLLBACK;
    }
    if (manifest->security_epoch < policy->minimum_security_epoch ||
        dak_aur_compare_version(&manifest->version,
                                &policy->installed_version) <= 0) {
        return DAK_AUR_DOWNGRADE;
    }
    if (manifest->payload_size > policy->maximum_payload_size ||
        manifest->payload_size > policy->available_inactive_bytes) {
        return DAK_AUR_RESOURCE_LIMIT;
    }
    if (!valid_slot(policy->active_slot)) {
        return DAK_AUR_SLOT_UNAVAILABLE;
    }
    return DAK_AUR_OK;
}

/* Publish a phase in memory only after the persistence adapter confirms that
 * the candidate record is durable. A failed write leaves the caller's record
 * identical to the last confirmed phase. */
static bool persist_phase(const dak_aur_ops *ops, dak_aur_record *record,
                          dak_aur_phase phase) {
    dak_aur_record candidate;
    if (ops == NULL || record == NULL || ops->persist_record == NULL) {
        return false;
    }
    candidate = *record;
    candidate.phase = phase;
    if (!ops->persist_record(&candidate, ops->context)) {
        return false;
    }
    *record = candidate;
    return true;
}

dak_aur_status dak_aur_stage_and_arm(const dak_aur_manifest *manifest,
                                     const dak_aur_policy *policy,
                                     const dak_aur_ops *ops,
                                     uint64_t transaction_id,
                                     dak_aur_record *record) {
    dak_aur_status status;
    dak_aur_slot candidate;
    if (record == NULL || transaction_id == 0u) {
        return DAK_AUR_INVALID_ARGUMENT;
    }
    status = dak_aur_admit(manifest, policy, ops);
    if (status != DAK_AUR_OK) {
        return status;
    }
    candidate = dak_aur_inactive_slot(policy->active_slot);
    memset(record, 0, sizeof(*record));
    record->transaction_id = transaction_id;
    record->release_sequence = manifest->sequence;
    record->version = manifest->version;
    record->previous_slot = policy->active_slot;
    record->candidate_slot = candidate;
    record->attempt_limit = DAK_AUR_DEFAULT_BOOT_ATTEMPTS;

    if (!ops->write_inactive_slot(candidate, manifest, ops->context)) {
        return DAK_AUR_WRITE_FAILED;
    }
    if (!ops->verify_inactive_slot(candidate, manifest, ops->context)) {
        return DAK_AUR_PAYLOAD_INVALID;
    }
    if (!persist_phase(ops, record, DAK_AUR_PHASE_PREPARED)) {
        return DAK_AUR_PERSIST_FAILED;
    }
    /* Durable PENDING intent must precede boot-control publication. */
    if (!persist_phase(ops, record, DAK_AUR_PHASE_BOOT_PENDING)) {
        (void)persist_phase(ops, record, DAK_AUR_PHASE_ABORTED);
        return DAK_AUR_PERSIST_FAILED;
    }
    if (!ops->arm_boot_slot(candidate, ops->context)) {
        const bool restored = ops->restore_boot_slot(policy->active_slot,
                                                       ops->context);
        const dak_aur_phase recovery_phase = restored
            ? DAK_AUR_PHASE_ABORTED
            : DAK_AUR_PHASE_ROLLBACK_PENDING;
        if (!persist_phase(ops, record, recovery_phase)) {
            return DAK_AUR_PERSIST_FAILED;
        }
        return DAK_AUR_BOOT_CONTROL_FAILED;
    }
    return DAK_AUR_OK;
}

dak_aur_status dak_aur_confirm_boot(const dak_aur_ops *ops,
                                    dak_aur_record *record,
                                    dak_aur_slot running_slot) {
    if (!valid_ops(ops) || !valid_recovery_record(record) ||
        record->phase != DAK_AUR_PHASE_BOOT_PENDING ||
        running_slot != record->candidate_slot) {
        return DAK_AUR_INVALID_STATE;
    }
    if (!ops->mark_slot_good(running_slot, ops->context)) {
        return DAK_AUR_BOOT_CONTROL_FAILED;
    }
    if (!persist_phase(ops, record, DAK_AUR_PHASE_CONFIRMED)) {
        return DAK_AUR_PERSIST_FAILED;
    }
    return DAK_AUR_OK;
}

dak_aur_status dak_aur_report_boot_failure(const dak_aur_ops *ops,
                                           dak_aur_record *record,
                                           dak_aur_slot running_slot) {
    uint32_t previous_attempts;
    if (!valid_ops(ops) || !valid_recovery_record(record) ||
        record->phase != DAK_AUR_PHASE_BOOT_PENDING ||
        running_slot != record->candidate_slot) {
        return DAK_AUR_INVALID_STATE;
    }

    previous_attempts = record->boot_attempts;
    if (record->boot_attempts < record->attempt_limit) {
        ++record->boot_attempts;
    }
    if (!ops->persist_record(record, ops->context)) {
        record->boot_attempts = previous_attempts;
        return DAK_AUR_PERSIST_FAILED;
    }
    if (record->boot_attempts < record->attempt_limit) {
        return DAK_AUR_OK;
    }
    if (!persist_phase(ops, record, DAK_AUR_PHASE_ROLLBACK_PENDING)) {
        return DAK_AUR_PERSIST_FAILED;
    }
    return dak_aur_retry_rollback(ops, record, running_slot);
}


dak_aur_status dak_aur_retry_rollback(
    const dak_aur_ops *ops,
    dak_aur_record *record,
    dak_aur_slot running_slot
) {
    if (!valid_ops(ops) || !valid_recovery_record(record) ||
        !valid_slot(running_slot)) {
        return DAK_AUR_INVALID_STATE;
    }

    if (record->phase == DAK_AUR_PHASE_BOOT_PENDING) {
        /* The prior boot-control restore may have succeeded while its journal
         * update failed. Only treat this as recovered after the previous slot
         * is actually reported as running. */
        if (running_slot != record->previous_slot) {
            return DAK_AUR_INVALID_STATE;
        }
        if (!persist_phase(ops, record, DAK_AUR_PHASE_ROLLBACK_PENDING)) {
            return DAK_AUR_PERSIST_FAILED;
        }
    } else if (record->phase != DAK_AUR_PHASE_ROLLBACK_PENDING) {
        return DAK_AUR_INVALID_STATE;
    }

    /* A rollback request is valid from either side of the interrupted
     * handoff. The platform callback must be idempotent across power loss. */
    if (running_slot != record->candidate_slot &&
        running_slot != record->previous_slot) {
        return DAK_AUR_INVALID_STATE;
    }
    if (!ops->restore_boot_slot(record->previous_slot, ops->context)) {
        return DAK_AUR_BOOT_CONTROL_FAILED;
    }
    if (!persist_phase(ops, record, DAK_AUR_PHASE_ROLLED_BACK)) {
        return DAK_AUR_PERSIST_FAILED;
    }
    return DAK_AUR_OK;
}
