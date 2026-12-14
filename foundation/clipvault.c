#include "clipvault.h"

#include <stddef.h>

static void clear_bytes(void *destination, size_t length)
{
    volatile uint8_t *bytes = (volatile uint8_t *)destination;
    for (size_t index = 0u; index < length; ++index) bytes[index] = 0u;
}

static void copy_bytes(char *destination, const char *source, uint32_t length)
{
    volatile char *target = (volatile char *)destination;
    for (uint32_t index = 0u; index < length; ++index) target[index] = source[index];
    target[length] = '\0';
}

static void copy_entry(dak_clipvault_entry *destination,
                       const dak_clipvault_entry *source)
{
    volatile uint8_t *target = (volatile uint8_t *)destination;
    const uint8_t *bytes = (const uint8_t *)source;
    for (size_t index = 0u; index < sizeof(*destination); ++index)
        target[index] = bytes[index];
}

static int contains_zero(const char *text, uint32_t length)
{
    if (text == 0) return 1;
    for (uint32_t index = 0u; index < length; ++index)
        if (text[index] == '\0') return 1;
    return 0;
}

static int valid_content(const char *title, uint32_t title_length,
                         const char *text, uint32_t text_length)
{
    return title != 0 && text != 0 && title_length > 0u &&
        title_length <= DAK_CLIPVAULT_MAX_TITLE_BYTES && text_length > 0u &&
        text_length <= DAK_CLIPVAULT_MAX_TEXT_BYTES &&
        !contains_zero(title, title_length) && !contains_zero(text, text_length);
}

static dak_clipvault_entry *find_entry(dak_clipvault_store *store, uint64_t id)
{
    if (store == 0 || id == 0u) return 0;
    for (uint32_t index = 0u; index < DAK_CLIPVAULT_MAX_ITEMS; ++index) {
        dak_clipvault_entry *entry = &store->entries[index];
        if (entry->used != 0u && entry->id == id) return entry;
    }
    return 0;
}

static const dak_clipvault_entry *find_entry_const(
    const dak_clipvault_store *store, uint64_t id)
{
    if (store == 0 || id == 0u) return 0;
    for (uint32_t index = 0u; index < DAK_CLIPVAULT_MAX_ITEMS; ++index) {
        const dak_clipvault_entry *entry = &store->entries[index];
        if (entry->used != 0u && entry->id == id) return entry;
    }
    return 0;
}

static int32_t choose_slot(dak_clipvault_store *store)
{
    for (uint32_t index = 0u; index < DAK_CLIPVAULT_MAX_ITEMS; ++index)
        if (store->entries[index].used == 0u) return (int32_t)index;

    uint32_t oldest_index = DAK_CLIPVAULT_MAX_ITEMS;
    uint64_t oldest_time = UINT64_MAX;
    for (uint32_t index = 0u; index < DAK_CLIPVAULT_MAX_ITEMS; ++index) {
        const dak_clipvault_entry *entry = &store->entries[index];
        if (entry->pinned == 0u && entry->created_at_ms <= oldest_time) {
            oldest_time = entry->created_at_ms;
            oldest_index = index;
        }
    }
    return oldest_index == DAK_CLIPVAULT_MAX_ITEMS ? -1 : (int32_t)oldest_index;
}

void dak_clipvault_init(dak_clipvault_store *store)
{
    if (store == 0) return;
    store->next_id = 1u;
    store->count = 0u;
    for (uint32_t index = 0u; index < DAK_CLIPVAULT_MAX_ITEMS; ++index)
        clear_bytes(&store->entries[index], sizeof(store->entries[index]));
}

uint32_t dak_clipvault_count(const dak_clipvault_store *store)
{
    return store == 0 ? 0u : store->count;
}

dak_clipvault_status dak_clipvault_add(
    dak_clipvault_store *store, const char *title, uint32_t title_length,
    const char *text, uint32_t text_length, uint64_t created_at_ms,
    uint8_t pinned, uint64_t requested_id, uint64_t *id_out)
{
    if (store == 0 || id_out == 0 || store->count > DAK_CLIPVAULT_MAX_ITEMS ||
        pinned > 1u || !valid_content(title, title_length, text, text_length) ||
        requested_id == UINT64_MAX) return DAK_CLIPVAULT_INVALID_ARGUMENT;
    if (requested_id != 0u && find_entry(store, requested_id) != 0)
        return DAK_CLIPVAULT_ID_CONFLICT;

    uint64_t id = requested_id;
    if (id == 0u) {
        if (store->next_id == 0u || store->next_id == UINT64_MAX)
            return DAK_CLIPVAULT_FULL;
        id = store->next_id++;
    } else if (id >= store->next_id) {
        store->next_id = id + 1u;
    }

    const int32_t slot = choose_slot(store);
    if (slot < 0) return DAK_CLIPVAULT_FULL;
    dak_clipvault_entry *entry = &store->entries[(uint32_t)slot];
    if (entry->used == 0u) ++store->count;
    clear_bytes(entry, sizeof(*entry));
    entry->id = id;
    entry->created_at_ms = created_at_ms;
    entry->text_length = text_length;
    entry->title_length = (uint16_t)title_length;
    entry->pinned = pinned;
    entry->used = 1u;
    copy_bytes(entry->title, title, title_length);
    copy_bytes(entry->text, text, text_length);
    *id_out = id;
    return DAK_CLIPVAULT_OK;
}

dak_clipvault_status dak_clipvault_update(
    dak_clipvault_store *store, uint64_t id, const char *title,
    uint32_t title_length, const char *text, uint32_t text_length)
{
    if (store == 0 || !valid_content(title, title_length, text, text_length))
        return DAK_CLIPVAULT_INVALID_ARGUMENT;
    dak_clipvault_entry *entry = find_entry(store, id);
    if (entry == 0) return DAK_CLIPVAULT_NOT_FOUND;
    entry->title_length = (uint16_t)title_length;
    entry->text_length = text_length;
    copy_bytes(entry->title, title, title_length);
    copy_bytes(entry->text, text, text_length);
    return DAK_CLIPVAULT_OK;
}

dak_clipvault_status dak_clipvault_set_pinned(
    dak_clipvault_store *store, uint64_t id, uint8_t pinned)
{
    if (store == 0 || pinned > 1u) return DAK_CLIPVAULT_INVALID_ARGUMENT;
    dak_clipvault_entry *entry = find_entry(store, id);
    if (entry == 0) return DAK_CLIPVAULT_NOT_FOUND;
    entry->pinned = pinned;
    return DAK_CLIPVAULT_OK;
}

dak_clipvault_status dak_clipvault_remove(dak_clipvault_store *store, uint64_t id)
{
    if (store == 0) return DAK_CLIPVAULT_INVALID_ARGUMENT;
    dak_clipvault_entry *entry = find_entry(store, id);
    if (entry == 0) return DAK_CLIPVAULT_NOT_FOUND;
    clear_bytes(entry, sizeof(*entry));
    if (store->count > 0u) --store->count;
    return DAK_CLIPVAULT_OK;
}

dak_clipvault_status dak_clipvault_get_at(
    const dak_clipvault_store *store, uint32_t index, dak_clipvault_entry *entry_out)
{
    if (store == 0 || entry_out == 0 || store->count > DAK_CLIPVAULT_MAX_ITEMS)
        return DAK_CLIPVAULT_INVALID_ARGUMENT;
    uint32_t visible_index = 0u;
    for (uint32_t slot = 0u; slot < DAK_CLIPVAULT_MAX_ITEMS; ++slot) {
        const dak_clipvault_entry *entry = &store->entries[slot];
        if (entry->used == 0u) continue;
        if (visible_index == index) {
            copy_entry(entry_out, entry);
            return DAK_CLIPVAULT_OK;
        }
        ++visible_index;
    }
    return DAK_CLIPVAULT_NOT_FOUND;
}

dak_clipvault_status dak_clipvault_get_by_id(
    const dak_clipvault_store *store, uint64_t id, dak_clipvault_entry *entry_out)
{
    if (store == 0 || entry_out == 0) return DAK_CLIPVAULT_INVALID_ARGUMENT;
    const dak_clipvault_entry *entry = find_entry_const(store, id);
    if (entry == 0) return DAK_CLIPVAULT_NOT_FOUND;
    copy_entry(entry_out, entry);
    return DAK_CLIPVAULT_OK;
}
