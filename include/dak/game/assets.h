#ifndef DAK_GAME_ASSETS_H
#define DAK_GAME_ASSETS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_GAME_ASSET_ABI_VERSION 1u

typedef enum {
    DAK_GAME_ASSET_OK = 0,
    DAK_GAME_ASSET_INVALID_ARGUMENT = 1,
    DAK_GAME_ASSET_CAPACITY_EXCEEDED = 2,
    DAK_GAME_ASSET_NOT_FOUND = 3,
    DAK_GAME_ASSET_STALE_HANDLE = 4,
    DAK_GAME_ASSET_INVALID_STATE = 5,
    DAK_GAME_ASSET_BACKPRESSURE = 6,
    DAK_GAME_ASSET_SEQUENCE_EXHAUSTED = 7
} DakGameAssetStatus;

typedef enum {
    DAK_GAME_ASSET_REGISTERED = 1,
    DAK_GAME_ASSET_LOADING = 2,
    DAK_GAME_ASSET_READY = 3,
    DAK_GAME_ASSET_FAILED = 4
} DakGameAssetState;

typedef enum {
    DAK_GAME_ASSET_RELOAD_NONE = 0,
    DAK_GAME_ASSET_RELOAD_LOADING = 1,
    DAK_GAME_ASSET_RELOAD_STAGED = 2,
    DAK_GAME_ASSET_RELOAD_FAILED = 3
} DakGameAssetReloadState;

typedef struct {
    uint32_t index;
    uint32_t generation;
} DakGameAssetHandle;

typedef struct {
    uint64_t asset_id;
    uint64_t requested_version;
    uint32_t kind;
    uint32_t reserved;
} DakGameAssetDescriptor;

typedef struct {
    uint32_t generation;
    uint32_t active;
    uint32_t retired;
    uint32_t state;
    uint32_t reload_state;
    uint32_t kind;
    uint32_t reference_count;
    uint32_t reserved;
    uint64_t asset_id;
    uint64_t version;
    uint64_t byte_size;
    uint64_t content_hash;
    uint64_t request_sequence;
    uint64_t reload_sequence;
    uint64_t staged_version;
    uint64_t staged_byte_size;
    uint64_t staged_content_hash;
} DakGameAssetSlot;

typedef struct {
    DakGameAssetSlot *slots;
    uint32_t capacity;
    uint32_t active_count;
    uint64_t next_request_sequence;
    uint32_t initialized;
    uint32_t reserved;
} DakGameAssetRegistry;

typedef struct {
    DakGameAssetHandle handle;
    uint64_t asset_id;
    uint64_t version;
    uint64_t byte_size;
    uint64_t content_hash;
    uint32_t kind;
    uint32_t state;
    uint32_t reference_count;
    uint32_t reload_state;
} DakGameAssetInfo;

/*
 * Caller-owned bounded metadata registry. The registry itself performs no
 * file I/O, allocation, decompression, GPU upload or device access.
 * External asset providers use request sequence tokens to complete/fail loads.
 */
DakGameAssetStatus dak_game_asset_registry_init(
    DakGameAssetRegistry *registry,
    DakGameAssetSlot *slots,
    uint32_t capacity
);
DakGameAssetStatus dak_game_asset_register(
    DakGameAssetRegistry *registry,
    const DakGameAssetDescriptor *descriptor,
    DakGameAssetHandle *handle_out
);
DakGameAssetStatus dak_game_asset_request(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t *request_sequence_out
);
DakGameAssetStatus dak_game_asset_complete(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t request_sequence,
    uint64_t byte_size,
    uint64_t content_hash
);
DakGameAssetStatus dak_game_asset_fail(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t request_sequence
);
DakGameAssetStatus dak_game_asset_acquire(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
);
DakGameAssetStatus dak_game_asset_release_reference(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
);
DakGameAssetStatus dak_game_asset_reload_begin(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t new_version,
    uint64_t *request_sequence_out
);
DakGameAssetStatus dak_game_asset_reload_complete(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t request_sequence,
    uint64_t byte_size,
    uint64_t content_hash
);
DakGameAssetStatus dak_game_asset_reload_fail(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    uint64_t request_sequence
);
DakGameAssetStatus dak_game_asset_reload_commit(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
);
DakGameAssetStatus dak_game_asset_reload_abort(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
);
DakGameAssetStatus dak_game_asset_unregister(
    DakGameAssetRegistry *registry,
    DakGameAssetHandle handle
);
DakGameAssetStatus dak_game_asset_inspect(
    const DakGameAssetRegistry *registry,
    DakGameAssetHandle handle,
    DakGameAssetInfo *info_out
);
const char *dak_game_asset_status_name(DakGameAssetStatus status);

#ifdef __cplusplus
}
#endif

#endif
