#include "dak_agency.h"

#include <string.h>

static bool copy_text(char *target, size_t capacity, const char *source) {
    size_t length;
    if (target == NULL || source == NULL || capacity == 0u) return false;
    length = strlen(source);
    if (length == 0u || length >= capacity || strpbrk(source, "\"\\\r\n") != NULL) return false;
    memcpy(target, source, length + 1u);
    return true;
}

static uint64_t revision(const dak_agency_store *store) {
    return (store == NULL || store->count == 0u) ? 0u : store->history[store->count - 1u].revision;
}

void dak_agency_init(dak_agency_store *store, const char *initial) {
    if (store == NULL) return;
    memset(store, 0, sizeof(*store));
    if (initial == NULL || !copy_text(store->history[0].value,
                                      sizeof(store->history[0].value), initial)) return;
    store->history[0].revision = 0u;
    (void)copy_text(store->history[0].author, sizeof(store->history[0].author), "system");
    (void)copy_text(store->history[0].operation, sizeof(store->history[0].operation), "initial");
    store->count = 1u;
}

static dak_agency_status append(dak_agency_store *store, const char *value,
                                const char *author, const char *operation) {
    dak_agency_revision *row;
    if (store == NULL || store->count == 0u) return DAK_AGENCY_INVALID;
    if (store->count >= DAK_AGENCY_HISTORY_MAX) return DAK_AGENCY_FULL;
    row = &store->history[store->count];
    memset(row, 0, sizeof(*row));
    if (!copy_text(row->value, sizeof(row->value), value) ||
        !copy_text(row->author, sizeof(row->author), author) ||
        !copy_text(row->operation, sizeof(row->operation), operation)) return DAK_AGENCY_INVALID;
    row->revision = revision(store) + 1u;
    store->count++;
    return DAK_AGENCY_OK;
}

dak_agency_status dak_agency_commit(dak_agency_store *store, const char *value,
    const char *author, const char *operation, uint64_t expected_revision) {
    if (store == NULL || store->count == 0u) return DAK_AGENCY_INVALID;
    if (expected_revision != UINT64_MAX && expected_revision != revision(store)) return DAK_AGENCY_STALE;
    return append(store, value, author, operation);
}

dak_agency_status dak_agency_preview(dak_agency_store *store, const char *value) {
    if (store == NULL || store->count == 0u ||
        !copy_text(store->preview, sizeof(store->preview), value)) return DAK_AGENCY_INVALID;
    store->preview_base = revision(store);
    store->preview_valid = true;
    return DAK_AGENCY_OK;
}

dak_agency_status dak_agency_accept_preview(dak_agency_store *store,
    const char *author, const char *operation) {
    dak_agency_status result;
    if (store == NULL || !store->preview_valid) return DAK_AGENCY_UNKNOWN;
    if (store->preview_base != revision(store)) {
        store->preview_valid = false;
        return DAK_AGENCY_STALE;
    }
    result = append(store, store->preview, author, operation);
    if (result == DAK_AGENCY_OK) store->preview_valid = false;
    return result;
}

dak_agency_status dak_agency_restore(dak_agency_store *store, uint64_t target,
    const char *author) {
    size_t i;
    const char *value = NULL;
    if (store == NULL || store->count == 0u) return DAK_AGENCY_INVALID;
    for (i = 0u; i < store->count; ++i)
        if (store->history[i].revision == target) value = store->history[i].value;
    if (value == NULL) return DAK_AGENCY_UNKNOWN;
    return append(store, value, author, "restore");
}

dak_ui_policy dak_ui_derive(bool vehicle, bool noisy, bool tired_eyes, bool one_hand) {
    dak_ui_policy policy = {44u, 100u, false, false, false, false};
    if (vehicle || one_hand) policy.target_px = 56u;
    if (tired_eyes) { policy.scale_percent = 125u; policy.soft_contrast = true; }
    if (vehicle) { policy.voice_primary = true; policy.one_hand = true; }
    if (noisy) policy.captions = true;
    if (one_hand) policy.one_hand = true;
    return policy;
}

dak_agency_status dak_rights_check(uint32_t requested, uint32_t granted,
    bool irreversible, bool human_confirmed) {
    if ((requested & granted) != requested) return DAK_AGENCY_DENIED;
    if (irreversible && !human_confirmed) return DAK_AGENCY_CONFIRM;
    return DAK_AGENCY_OK;
}

dak_agency_status dak_agent_confirm(dak_agent_intent *intent, bool human_confirmed) {
    if (intent == NULL || !intent->pending || !intent->irreversible) return DAK_AGENCY_INVALID;
    if (!human_confirmed) return DAK_AGENCY_CONFIRM;
    intent->pending = false;
    return DAK_AGENCY_OK;
}

dak_agency_status dak_register_merge(dak_shared_register *current,
    const dak_shared_register *incoming) {
    if (current == NULL || incoming == NULL || !incoming->valid ||
        incoming->key[0] == '\0' || incoming->actor[0] == '\0') return DAK_AGENCY_INVALID;
    if (!current->valid || incoming->logical_clock > current->logical_clock ||
        (incoming->logical_clock == current->logical_clock &&
         strcmp(incoming->actor, current->actor) > 0)) {
        *current = *incoming;
    }
    return DAK_AGENCY_OK;
}

bool dak_attention_allow(dak_agency_store *store, const char *day, unsigned budget, bool urgent) {
    if (store == NULL || day == NULL || day[0] == '\0') return false;
    if (strcmp(store->attention_day, day) != 0) {
        if (!copy_text(store->attention_day, sizeof(store->attention_day), day)) return false;
        store->attention_used = 0u;
    }
    if (urgent) return true;
    if (store->attention_used >= budget) return false;
    store->attention_used++;
    return true;
}

dak_agency_status dak_privacy_record_add(dak_privacy_record *record, const char *subject,
    const char *field, const char *purpose, const char *destination) {
    if (record == NULL) return DAK_AGENCY_INVALID;
    memset(record, 0, sizeof(*record));
    if (!copy_text(record->subject, sizeof(record->subject), subject) ||
        !copy_text(record->field, sizeof(record->field), field) ||
        !copy_text(record->purpose, sizeof(record->purpose), purpose) ||
        !copy_text(record->destination, sizeof(record->destination), destination))
        return DAK_AGENCY_INVALID;
    record->valid = true;
    return DAK_AGENCY_OK;
}

void dak_privacy_forget(dak_privacy_record *records, size_t count, const char *subject) {
    size_t i;
    if (records == NULL || subject == NULL) return;
    for (i = 0u; i < count; ++i)
        if (records[i].valid && strcmp(records[i].subject, subject) == 0)
            memset(&records[i], 0, sizeof(records[i]));
}
