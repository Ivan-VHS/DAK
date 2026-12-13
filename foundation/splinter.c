#include "splinter.h"

#include <string.h>

static int text_length(const char *value, size_t capacity, size_t *length) {
    size_t index;
    if (value == NULL || length == NULL) return 0;
    for (index = 0u; index < capacity; ++index) {
        if (value[index] == '\0') {
            *length = index;
            return index != 0u;
        }
    }
    return 0;
}

static int same_text(const char *left, const char *right) {
    return strcmp(left, right) == 0;
}

static void copy_text(char *destination, size_t capacity, const char *source) {
    size_t length = strlen(source);
    if (length >= capacity) length = capacity - 1u;
    memcpy(destination, source, length);
    destination[length] = '\0';
}

static int ledger_valid(const dak_splinter_ledger *ledger) {
    return ledger != NULL && ledger->entries != NULL &&
        ledger->capacity > 0u &&
        ledger->capacity <= DAK_SPLINTER_MAX_ENTRIES &&
        ledger->count <= ledger->capacity && ledger->next_sequence != 0u;
}

static int valid_digest(const char digest[65]) {
    size_t index;
    if (digest == NULL) return 0;
    for (index = 0u; index < 64u; ++index) {
        const unsigned char value = (unsigned char)digest[index];
        if (!((value >= '0' && value <= '9') ||
              (value >= 'a' && value <= 'f') ||
              (value >= 'A' && value <= 'F'))) return 0;
    }
    return digest[64] == '\0';
}

dak_splinter_status dak_splinter_init(
    dak_splinter_ledger *ledger,
    dak_splinter_entry *storage,
    size_t capacity
) {
    if (ledger == NULL || storage == NULL || capacity == 0u ||
        capacity > DAK_SPLINTER_MAX_ENTRIES)
        return DAK_SPLINTER_INVALID_ARGUMENT;
    ledger->entries = storage;
    ledger->count = 0u;
    ledger->capacity = capacity;
    ledger->next_sequence = 1u;
    return DAK_SPLINTER_OK;
}

dak_splinter_status dak_splinter_open(
    dak_splinter_ledger *ledger,
    const char *id,
    const char *owner,
    dak_splinter_severity severity,
    const char *reason,
    uint64_t *assigned_sequence
) {
    size_t id_length;
    size_t owner_length;
    size_t reason_length;
    size_t index;
    dak_splinter_entry *entry;

    if (assigned_sequence != NULL) *assigned_sequence = 0u;
    if (!ledger_valid(ledger) ||
        !text_length(id, DAK_SPLINTER_ID_CAPACITY, &id_length) ||
        !text_length(owner, DAK_SPLINTER_OWNER_CAPACITY, &owner_length) ||
        !text_length(reason, DAK_SPLINTER_REASON_CAPACITY, &reason_length) ||
        severity < DAK_SPLINTER_LOW || severity > DAK_SPLINTER_CRITICAL)
        return DAK_SPLINTER_INVALID_ARGUMENT;

    for (index = 0u; index < ledger->count; ++index) {
        if (same_text(ledger->entries[index].id, id))
            return DAK_SPLINTER_DUPLICATE_ID;
    }
    if (ledger->count == ledger->capacity) return DAK_SPLINTER_FULL;
    if (ledger->next_sequence == UINT64_MAX) return DAK_SPLINTER_SEQUENCE_EXHAUSTED;

    entry = &ledger->entries[ledger->count];
    memset(entry, 0, sizeof *entry);
    entry->sequence = ledger->next_sequence;
    entry->severity = (uint8_t)severity;
    copy_text(entry->id, sizeof entry->id, id);
    copy_text(entry->owner, sizeof entry->owner, owner);
    copy_text(entry->reason, sizeof entry->reason, reason);
    if (assigned_sequence != NULL) *assigned_sequence = entry->sequence;
    ++ledger->count;
    ++ledger->next_sequence;
    return DAK_SPLINTER_OK;
}

dak_splinter_status dak_splinter_resolve(
    dak_splinter_ledger *ledger,
    const char *id,
    const dak_splinter_resolution_evidence *evidence
) {
    size_t id_length;
    size_t index;
    if (!ledger_valid(ledger) || !text_length(id, DAK_SPLINTER_ID_CAPACITY, &id_length) ||
        evidence == NULL)
        return DAK_SPLINTER_INVALID_ARGUMENT;

    for (index = 0u; index < ledger->count; ++index) {
        dak_splinter_entry *entry = &ledger->entries[index];
        if (!same_text(entry->id, id)) continue;
        if (entry->resolved != 0u) return DAK_SPLINTER_ALREADY_RESOLVED;
        if (evidence->tests_passed != 1u ||
            evidence->regression_test_passed != 1u ||
            evidence->contract_updated != 1u ||
            !valid_digest(evidence->evidence_digest))
            return DAK_SPLINTER_EVIDENCE_REQUIRED;
        entry->resolved = 1u;
        return DAK_SPLINTER_OK;
    }
    return DAK_SPLINTER_NOT_FOUND;
}

static int owner_is_blocked(
    const dak_splinter_entry *entry,
    const char *module_id,
    const char *const *dependency_ids,
    size_t dependency_count
) {
    size_t index;
    if (entry->resolved != 0u || entry->severity < DAK_SPLINTER_HIGH) return 0;
    if (same_text(entry->owner, module_id)) return 1;
    for (index = 0u; index < dependency_count; ++index) {
        if (same_text(entry->owner, dependency_ids[index])) return 1;
    }
    return 0;
}

int dak_splinter_module_blocked(
    const dak_splinter_ledger *ledger,
    const char *module_id,
    const char *const *dependency_ids,
    size_t dependency_count
) {
    size_t length;
    size_t index;
    if (!ledger_valid(ledger) ||
        !text_length(module_id, DAK_SPLINTER_OWNER_CAPACITY, &length) ||
        (dependency_count > 0u && dependency_ids == NULL))
        return 1;

    for (index = 0u; index < dependency_count; ++index) {
        if (!text_length(dependency_ids[index], DAK_SPLINTER_OWNER_CAPACITY, &length))
            return 1;
    }
    for (index = 0u; index < ledger->count; ++index) {
        if (owner_is_blocked(&ledger->entries[index], module_id,
                             dependency_ids, dependency_count)) return 1;
    }
    return 0;
}

int dak_splinter_deploy_blocked(const dak_splinter_ledger *ledger) {
    size_t index;
    if (!ledger_valid(ledger)) return 1;
    for (index = 0u; index < ledger->count; ++index) {
        if (ledger->entries[index].resolved == 0u &&
            ledger->entries[index].severity == DAK_SPLINTER_CRITICAL) return 1;
    }
    return 0;
}
