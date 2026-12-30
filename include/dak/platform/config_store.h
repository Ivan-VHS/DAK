#ifndef DAK_PLATFORM_CONFIG_STORE_H
#define DAK_PLATFORM_CONFIG_STORE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_CONFIG_STORE_ABI_VERSION 1u
#define DAK_CONFIG_STORE_MAX_ENTRIES 128u
#define DAK_CONFIG_KEY_MAX 63u
#define DAK_CONFIG_VALUE_MAX 256u

typedef enum DakConfigValueTypeV1 {
    DAK_CONFIG_VALUE_TEXT = 1u,
    DAK_CONFIG_VALUE_BYTES = 2u,
    DAK_CONFIG_VALUE_U64 = 3u,
    DAK_CONFIG_VALUE_BOOL = 4u
} DakConfigValueTypeV1;

typedef enum DakConfigStatusV1 {
    DAK_CONFIG_OK = 0,
    DAK_CONFIG_INVALID_ARGUMENT = -1,
    DAK_CONFIG_ABI_MISMATCH = -2,
    DAK_CONFIG_NOT_FOUND = -3,
    DAK_CONFIG_REVISION_CONFLICT = -4,
    DAK_CONFIG_CAPACITY = -5,
    DAK_CONFIG_INVALID_KEY = -6,
    DAK_CONFIG_INVALID_VALUE = -7,
    DAK_CONFIG_OVERFLOW = -8,
    DAK_CONFIG_INVALID_STATE = -9
} DakConfigStatusV1;

typedef struct DakConfigEntryV1 {
    uint32_t type;
    uint32_t length;
    uint64_t revision;
    uint64_t checksum;
    char key[DAK_CONFIG_KEY_MAX + 1u];
    uint8_t value[DAK_CONFIG_VALUE_MAX];
} DakConfigEntryV1;

typedef struct DakConfigStoreV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t count;
    uint32_t reserved;
    uint64_t generation;
    uint64_t revision_conflicts;
    DakConfigEntryV1 entries[DAK_CONFIG_STORE_MAX_ENTRIES];
} DakConfigStoreV1;

DakConfigStatusV1 dak_config_store_init(DakConfigStoreV1 *store);
DakConfigStatusV1 dak_config_store_set(
    DakConfigStoreV1 *store,
    const char *key,
    DakConfigValueTypeV1 type,
    const void *value,
    size_t value_length,
    uint64_t expected_revision,
    uint64_t *new_revision
);
DakConfigStatusV1 dak_config_store_get(
    const DakConfigStoreV1 *store,
    const char *key,
    DakConfigValueTypeV1 *type,
    const uint8_t **value,
    size_t *value_length,
    uint64_t *revision
);
DakConfigStatusV1 dak_config_store_remove(
    DakConfigStoreV1 *store,
    const char *key,
    uint64_t expected_revision
);
DakConfigStatusV1 dak_config_store_validate(const DakConfigStoreV1 *store);
/* Snapshot: [schema_version, profiles, entries, invalid_entries, conflicts, checksums]. */
DakConfigStatusV1 dak_config_store_snapshot(
    const DakConfigStoreV1 *store,
    uint64_t metrics[6]
);

#ifdef __cplusplus
}
#endif

#endif
