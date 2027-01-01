#ifndef DAK_BAV_FILE_GUARD_H
#define DAK_BAV_FILE_GUARD_H

#include <stddef.h>
#include <stdint.h>

#include "bav_bundle.h"
#include "duck_vfs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum dak_bav_file_guard_mode {
    DAK_BAV_FILE_GUARD_AUDIT = 1u,
    DAK_BAV_FILE_GUARD_PROTECT = 2u
} dak_bav_file_guard_mode;

typedef enum dak_bav_file_guard_verdict {
    DAK_BAV_FILE_GUARD_ALLOW = 0u,
    DAK_BAV_FILE_GUARD_SUSPICIOUS = 1u,
    DAK_BAV_FILE_GUARD_MALICIOUS = 2u,
    DAK_BAV_FILE_GUARD_INDETERMINATE = 3u
} dak_bav_file_guard_verdict;

typedef void (*dak_bav_file_guard_event_fn)(
    void *context,
    uint32_t operation,
    uint64_t owner_id,
    const char *path,
    const uint8_t digest[DAK_CRYPTO_SHA256_BYTES],
    size_t byte_count,
    dak_bav_file_guard_verdict verdict,
    const char *matched_rule_id
);

typedef struct dak_bav_file_guard {
    dak_bav_bundle_state *bundle;
    dak_bav_file_guard_event_fn event;
    void *event_context;
    uint64_t current_epoch;
    size_t max_scan_bytes;
    uint8_t mode;
    uint8_t reserved[7];
} dak_bav_file_guard;

dak_bav_bundle_status dak_bav_file_guard_init(
    dak_bav_file_guard *guard,
    dak_bav_bundle_state *bundle,
    dak_bav_file_guard_mode mode,
    size_t max_scan_bytes,
    uint64_t current_epoch
);

void dak_bav_file_guard_set_epoch(dak_bav_file_guard *guard, uint64_t current_epoch);

void dak_bav_file_guard_set_event_sink(
    dak_bav_file_guard *guard,
    dak_bav_file_guard_event_fn event,
    void *event_context
);

dak_bav_file_guard_verdict dak_bav_file_guard_evaluate(
    dak_bav_file_guard *guard,
    uint32_t operation,
    const void *bytes,
    size_t byte_count,
    char matched_rule_id[DAK_BAV_BUNDLE_ID_MAX + 1u]
);

/* Directly compatible with duck_vfs_security_hooks. */
int dak_bav_file_guard_vfs_admit(
    void *context,
    uint32_t operation,
    uint64_t owner_id,
    const char *path,
    const void *bytes,
    size_t byte_count
);

void dak_bav_file_guard_vfs_observe(
    void *context,
    uint32_t operation,
    uint64_t owner_id,
    uint64_t inode,
    const char *path,
    const void *bytes,
    size_t byte_count
);

#ifdef __cplusplus
}
#endif

#endif
