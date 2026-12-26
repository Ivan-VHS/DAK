#include "dak/platform/config_store.h"

#include <limits.h>
#include <string.h>

static int key_valid(const char *key, size_t *length_out) {
    size_t length = 0u;
    if (key == NULL || length_out == NULL) return 0;
    while (length <= DAK_CONFIG_KEY_MAX && key[length] != '\0') {
        const unsigned char value = (unsigned char)key[length];
        if (!((value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
              (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
              (value >= (unsigned char)'0' && value <= (unsigned char)'9') ||
              value == (unsigned char)'.' || value == (unsigned char)'_' ||
              value == (unsigned char)'-')) {
            return 0;
        }
        ++length;
    }
    if (length == 0u || length > DAK_CONFIG_KEY_MAX || key[length] != '\0') {
        return 0;
    }
    *length_out = length;
    return 1;
}

static int type_length_valid(DakConfigValueTypeV1 type,
                             const void *value, size_t length) {
    if (length > DAK_CONFIG_VALUE_MAX || (length != 0u && value == NULL)) return 0;
    switch (type) {
    case DAK_CONFIG_VALUE_TEXT:
    case DAK_CONFIG_VALUE_BYTES:
        return length > 0u;
    case DAK_CONFIG_VALUE_U64:
        return length == sizeof(uint64_t);
    case DAK_CONFIG_VALUE_BOOL:
        return length == 1u && value != NULL && (*(const uint8_t *)value <= 1u);
    default:
        return 0;
    }
}

static uint64_t checksum_bytes(const void *data, size_t length, uint64_t hash) {
    const uint8_t *bytes = (const uint8_t *)data;
    for (size_t index = 0u; index < length; ++index) {
        hash ^= bytes[index];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static uint64_t entry_checksum(
    const char *key,
    size_t key_length,
    uint32_t type,
    const uint8_t *value,
    size_t value_length
) {
    uint64_t hash = UINT64_C(14695981039346656037);
    hash = checksum_bytes(key, key_length, hash);
    hash = checksum_bytes(&type, sizeof(type), hash);
    hash = checksum_bytes(value, value_length, hash);
    return hash;
}

static int key_is_profile(const char *key) {
    return strncmp(key, "profile.", 8u) == 0;
}

static int entry_valid(const DakConfigEntryV1 *entry) {
    size_t key_length = 0u;
    if (entry == NULL || !key_valid(entry->key, &key_length) ||
        entry->revision == 0u ||
        !type_length_valid((DakConfigValueTypeV1)entry->type,
                           entry->value, entry->length)) {
        return 0;
    }
    return entry->checksum == entry_checksum(
        entry->key, key_length, entry->type, entry->value, entry->length);
}

static size_t find_entry(const DakConfigStoreV1 *store, const char *key) {
    for (size_t index = 0u; index < store->count; ++index) {
        if (strcmp(store->entries[index].key, key) == 0) return index;
    }
    return DAK_CONFIG_STORE_MAX_ENTRIES;
}

DakConfigStatusV1 dak_config_store_init(DakConfigStoreV1 *store) {
    if (store == NULL) return DAK_CONFIG_INVALID_ARGUMENT;
    memset(store, 0, sizeof(*store));
    store->abi_version = DAK_CONFIG_STORE_ABI_VERSION;
    store->struct_size = (uint32_t)sizeof(*store);
    store->generation = 1u;
    return DAK_CONFIG_OK;
}

DakConfigStatusV1 dak_config_store_set(
    DakConfigStoreV1 *store,
    const char *key,
    DakConfigValueTypeV1 type,
    const void *value,
    size_t value_length,
    uint64_t expected_revision,
    uint64_t *new_revision
) {
    size_t key_length = 0u;
    if (new_revision != NULL) *new_revision = 0u;
    if (store == NULL || !key_valid(key, &key_length) ||
        !type_length_valid(type, value, value_length)) {
        return DAK_CONFIG_INVALID_ARGUMENT;
    }
    if (dak_config_store_validate(store) != DAK_CONFIG_OK) return DAK_CONFIG_INVALID_STATE;
    size_t index = find_entry(store, key);
    const int exists = index != DAK_CONFIG_STORE_MAX_ENTRIES;
    const uint64_t current_revision = exists ? store->entries[index].revision : 0u;
    if (expected_revision != current_revision) {
        if (store->revision_conflicts == UINT64_MAX) return DAK_CONFIG_OVERFLOW;
        ++store->revision_conflicts;
        return DAK_CONFIG_REVISION_CONFLICT;
    }
    if (!exists && store->count == DAK_CONFIG_STORE_MAX_ENTRIES) return DAK_CONFIG_CAPACITY;
    if (current_revision == UINT64_MAX || store->generation == UINT64_MAX) {
        return DAK_CONFIG_OVERFLOW;
    }

    DakConfigEntryV1 next;
    memset(&next, 0, sizeof(next));
    next.type = (uint32_t)type;
    next.length = (uint32_t)value_length;
    next.revision = current_revision + 1u;
    memcpy(next.key, key, key_length);
    next.key[key_length] = '\0';
    memcpy(next.value, value, value_length);
    next.checksum = entry_checksum(key, key_length, next.type, next.value, value_length);

    if (exists) {
        store->entries[index] = next;
    } else {
        store->entries[store->count] = next;
        index = store->count;
        ++store->count;
    }
    ++store->generation;
    if (new_revision != NULL) *new_revision = store->entries[index].revision;
    return DAK_CONFIG_OK;
}

DakConfigStatusV1 dak_config_store_get(
    const DakConfigStoreV1 *store,
    const char *key,
    DakConfigValueTypeV1 *type,
    const uint8_t **value,
    size_t *value_length,
    uint64_t *revision
) {
    size_t key_length = 0u;
    if (type != NULL) *type = (DakConfigValueTypeV1)0u;
    if (value != NULL) *value = NULL;
    if (value_length != NULL) *value_length = 0u;
    if (revision != NULL) *revision = 0u;
    if (store == NULL || !key_valid(key, &key_length) ||
        type == NULL || value == NULL || value_length == NULL || revision == NULL) {
        return DAK_CONFIG_INVALID_ARGUMENT;
    }
    if (dak_config_store_validate(store) != DAK_CONFIG_OK) return DAK_CONFIG_INVALID_STATE;
    size_t index = find_entry(store, key);
    if (index == DAK_CONFIG_STORE_MAX_ENTRIES) return DAK_CONFIG_NOT_FOUND;
    const DakConfigEntryV1 *entry = &store->entries[index];
    *type = (DakConfigValueTypeV1)entry->type;
    *value = entry->value;
    *value_length = entry->length;
    *revision = entry->revision;
    return DAK_CONFIG_OK;
}

DakConfigStatusV1 dak_config_store_remove(
    DakConfigStoreV1 *store,
    const char *key,
    uint64_t expected_revision
) {
    size_t key_length = 0u;
    if (store == NULL || !key_valid(key, &key_length)) return DAK_CONFIG_INVALID_ARGUMENT;
    if (dak_config_store_validate(store) != DAK_CONFIG_OK) return DAK_CONFIG_INVALID_STATE;
    size_t index = find_entry(store, key);
    if (index == DAK_CONFIG_STORE_MAX_ENTRIES) return DAK_CONFIG_NOT_FOUND;
    DakConfigEntryV1 *entry = &store->entries[index];
    if (entry->revision != expected_revision) {
        if (store->revision_conflicts == UINT64_MAX) return DAK_CONFIG_OVERFLOW;
        ++store->revision_conflicts;
        return DAK_CONFIG_REVISION_CONFLICT;
    }
    if (store->generation == UINT64_MAX) return DAK_CONFIG_OVERFLOW;
    for (size_t move = index; move + 1u < store->count; ++move) {
        store->entries[move] = store->entries[move + 1u];
    }
    memset(&store->entries[store->count - 1u], 0, sizeof(store->entries[0]));
    --store->count;
    ++store->generation;
    return DAK_CONFIG_OK;
}

DakConfigStatusV1 dak_config_store_validate(const DakConfigStoreV1 *store) {
    if (store == NULL) return DAK_CONFIG_INVALID_ARGUMENT;
    if (store->abi_version != DAK_CONFIG_STORE_ABI_VERSION ||
        store->struct_size != (uint32_t)sizeof(*store) ||
        store->count > DAK_CONFIG_STORE_MAX_ENTRIES ||
        store->reserved != 0u || store->generation == 0u) {
        return DAK_CONFIG_ABI_MISMATCH;
    }
    for (size_t index = 0u; index < store->count; ++index) {
        if (!entry_valid(&store->entries[index])) return DAK_CONFIG_INVALID_STATE;
        for (size_t other = index + 1u; other < store->count; ++other) {
            if (strcmp(store->entries[index].key, store->entries[other].key) == 0) {
                return DAK_CONFIG_INVALID_STATE;
            }
        }
    }
    return DAK_CONFIG_OK;
}

DakConfigStatusV1 dak_config_store_snapshot(
    const DakConfigStoreV1 *store,
    uint64_t metrics[6]
) {
    uint64_t profiles = 0u;
    uint64_t checksums = 0u;
    if (metrics == NULL) return DAK_CONFIG_INVALID_ARGUMENT;
    memset(metrics, 0, sizeof(uint64_t) * 6u);
    DakConfigStatusV1 status = dak_config_store_validate(store);
    if (status != DAK_CONFIG_OK) return status;
    for (size_t index = 0u; index < store->count; ++index) {
        const DakConfigEntryV1 *entry = &store->entries[index];
        if (key_is_profile(entry->key)) ++profiles;
        ++checksums;
    }
    metrics[0] = DAK_CONFIG_STORE_ABI_VERSION;
    metrics[1] = profiles + 1u; /* the built-in system profile always exists */
    metrics[2] = store->count;
    metrics[3] = 0u; /* invalid entries make validate() fail closed */
    metrics[4] = store->revision_conflicts;
    metrics[5] = checksums;
    return DAK_CONFIG_OK;
}
