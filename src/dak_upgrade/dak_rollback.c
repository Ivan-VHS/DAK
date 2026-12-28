#include "dak_rollback.h"

#include <string.h>

static uint32_t crc32c_update_byte(uint32_t crc, uint8_t value)
{
    crc ^= (uint32_t)value;
    for (unsigned bit = 0u; bit < 8u; ++bit) {
        const uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
        crc = (crc >> 1u) ^ (UINT32_C(0x82f63b78) & mask);
    }
    return crc;
}

uint32_t dak_rb_crc32c(const void *data, size_t length)
{
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t crc = UINT32_C(0xffffffff);

    if (data == NULL && length != 0u) {
        return 0u;
    }
    for (size_t index = 0u; index < length; ++index) {
        crc = crc32c_update_byte(crc, bytes[index]);
    }
    return ~crc;
}

static uint32_t crc32c_update_u64le(uint32_t crc, uint64_t value)
{
    for (unsigned index = 0u; index < 8u; ++index) {
        crc = crc32c_update_byte(crc, (uint8_t)(value & UINT64_C(0xff)));
        value >>= 8u;
    }
    return crc;
}

static uint32_t crc32c_update_u32le(uint32_t crc, uint32_t value)
{
    for (unsigned index = 0u; index < 4u; ++index) {
        crc = crc32c_update_byte(crc, (uint8_t)(value & UINT32_C(0xff)));
        value >>= 8u;
    }
    return crc;
}

static uint32_t entry_crc32c(const DakRbEntry *entry)
{
    uint32_t crc = UINT32_C(0xffffffff);

    crc = crc32c_update_u64le(crc, entry->sequence);
    crc = crc32c_update_u64le(crc, entry->previous_sequence);
    crc = crc32c_update_u64le(crc, entry->from_epoch);
    crc = crc32c_update_u64le(crc, entry->to_epoch);
    crc = crc32c_update_u32le(crc, entry->previous_crc32c);
    return ~crc;
}

DakRbStatus dak_rb_init(DakRbLog *log, uint64_t initial_epoch)
{
    if (log == NULL) {
        return DAK_RB_INVALID_ARGUMENT;
    }

    (void)memset(log, 0, sizeof(*log));
    log->initial_epoch = initial_epoch;
    log->current_epoch = initial_epoch;
    log->next_seq = 1u;
    return DAK_RB_OK;
}

DakRbStatus dak_rb_verify(const DakRbLog *log)
{
    uint64_t expected_sequence = 0u;
    uint64_t expected_epoch;
    uint32_t expected_crc = 0u;

    if (log == NULL || log->count > DAK_RB_CAPACITY || log->next_seq == 0u) {
        return DAK_RB_INVALID_ARGUMENT;
    }

    expected_epoch = log->initial_epoch;
    for (size_t index = 0u; index < log->count; ++index) {
        const DakRbEntry *entry = &log->entries[index];

        if (entry->sequence == 0u || entry->sequence >= log->next_seq ||
            entry->sequence <= expected_sequence ||
            entry->previous_sequence != expected_sequence ||
            entry->previous_crc32c != expected_crc ||
            entry->from_epoch != expected_epoch ||
            entry->from_epoch == UINT64_MAX ||
            entry->to_epoch != entry->from_epoch + 1u ||
            entry->crc32c != entry_crc32c(entry)) {
            return DAK_RB_CORRUPT;
        }

        expected_sequence = entry->sequence;
        expected_epoch = entry->to_epoch;
        expected_crc = entry->crc32c;
    }

    if (log->head_seq != expected_sequence ||
        log->head_crc32c != expected_crc ||
        log->current_epoch != expected_epoch) {
        return DAK_RB_CORRUPT;
    }

    return DAK_RB_OK;
}

DakRbStatus dak_rb_commit_epoch(DakRbLog *log, uint64_t new_epoch)
{
    DakRbEntry entry;
    DakRbStatus verify_status;

    if (log == NULL) {
        return DAK_RB_INVALID_ARGUMENT;
    }
    verify_status = dak_rb_verify(log);
    if (verify_status != DAK_RB_OK) {
        return verify_status;
    }
    if (log->current_epoch == UINT64_MAX || new_epoch != log->current_epoch + 1u) {
        return DAK_RB_BAD_EPOCH;
    }
    if (log->count == DAK_RB_CAPACITY) {
        return DAK_RB_FULL;
    }
    if (log->next_seq == UINT64_MAX) {
        return DAK_RB_SEQUENCE_EXHAUSTED;
    }

    entry.sequence = log->next_seq;
    entry.previous_sequence = log->head_seq;
    entry.from_epoch = log->current_epoch;
    entry.to_epoch = new_epoch;
    entry.previous_crc32c = log->head_crc32c;
    entry.crc32c = entry_crc32c(&entry);

    log->entries[log->count] = entry;
    ++log->count;
    ++log->next_seq;
    log->head_seq = entry.sequence;
    log->head_crc32c = entry.crc32c;
    log->current_epoch = new_epoch;
    return DAK_RB_OK;
}

DakRbStatus dak_rb_undo_last(DakRbLog *log, uint64_t *restored_epoch)
{
    DakRbEntry entry;
    DakRbStatus verify_status;

    if (log == NULL || restored_epoch == NULL) {
        return DAK_RB_INVALID_ARGUMENT;
    }
    verify_status = dak_rb_verify(log);
    if (verify_status != DAK_RB_OK) {
        return verify_status;
    }
    if (log->count == 0u) {
        return DAK_RB_EMPTY;
    }

    entry = log->entries[log->count - 1u];
    --log->count;
    (void)memset(&log->entries[log->count], 0, sizeof(log->entries[log->count]));
    log->head_seq = entry.previous_sequence;
    log->head_crc32c = entry.previous_crc32c;
    log->current_epoch = entry.from_epoch;
    *restored_epoch = log->current_epoch;
    return DAK_RB_OK;
}
