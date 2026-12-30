#ifndef DAK_BAV_FILE_EVENTS_H
#define DAK_BAV_FILE_EVENTS_H

#include <stddef.h>
#include <stdint.h>

#include "bav_file_guard.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_BAV_FILE_EVENT_CAPACITY 64u
#define DAK_BAV_FILE_EVENT_PATH_MAX 160u

typedef struct dak_bav_file_event {
    uint64_t sequence;
    uint64_t owner_id;
    uint64_t byte_count;
    uint32_t operation;
    uint32_t verdict;
    uint8_t digest[DAK_CRYPTO_SHA256_BYTES];
    char path[DAK_BAV_FILE_EVENT_PATH_MAX];
    char rule_id[DAK_BAV_BUNDLE_ID_MAX + 1u];
} dak_bav_file_event;

typedef struct dak_bav_file_event_ring {
    uint64_t next_sequence;
    size_t next_write;
    size_t count;
    uint8_t initialized;
    dak_bav_file_event events[DAK_BAV_FILE_EVENT_CAPACITY];
} dak_bav_file_event_ring;

void dak_bav_file_event_ring_init(dak_bav_file_event_ring *ring);

/* Compatible with dak_bav_file_guard_event_fn; single-writer, process context. */
void dak_bav_file_event_record(
    void *context,
    uint32_t operation,
    uint64_t owner_id,
    const char *path,
    const uint8_t digest[DAK_CRYPTO_SHA256_BYTES],
    size_t byte_count,
    dak_bav_file_guard_verdict verdict,
    const char *matched_rule_id
);

/* Returns the newest event first; cursor 0 begins at the newest record. */
int dak_bav_file_event_read(
    const dak_bav_file_event_ring *ring,
    size_t cursor,
    dak_bav_file_event *out_event
);

#ifdef __cplusplus
}
#endif
#endif
