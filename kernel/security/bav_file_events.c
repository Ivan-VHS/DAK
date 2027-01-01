#include "bav_file_events.h"

static void copy_text(char *out, size_t capacity, const char *in)
{
    size_t index = 0u;
    if (out == NULL || capacity == 0u) return;
    if (in != NULL) {
        while (index + 1u < capacity && in[index] != '\0') {
            out[index] = in[index];
            ++index;
        }
    }
    out[index] = '\0';
}

void dak_bav_file_event_ring_init(dak_bav_file_event_ring *ring)
{
    uint8_t *bytes;
    if (ring == NULL) return;
    bytes = (uint8_t *)ring;
    for (size_t index = 0u; index < sizeof(*ring); ++index)
        bytes[index] = 0u;
    ring->next_sequence = 1u;
    ring->initialized = 1u;
}

void dak_bav_file_event_record(
    void *context,
    uint32_t operation,
    uint64_t owner_id,
    const char *path,
    const uint8_t digest[DAK_CRYPTO_SHA256_BYTES],
    size_t byte_count,
    dak_bav_file_guard_verdict verdict,
    const char *matched_rule_id)
{
    dak_bav_file_event_ring *ring = (dak_bav_file_event_ring *)context;
    dak_bav_file_event *event;
    if (ring == NULL || ring->initialized == 0u || digest == NULL ||
        ring->next_sequence == 0u || ring->next_sequence == UINT64_MAX)
        return;
    event = &ring->events[ring->next_write];
    for (size_t index = 0u; index < sizeof(*event); ++index)
        ((uint8_t *)event)[index] = 0u;
    event->sequence = ring->next_sequence++;
    event->owner_id = owner_id;
    event->byte_count = (uint64_t)byte_count;
    event->operation = operation;
    event->verdict = (uint32_t)verdict;
    for (size_t index = 0u; index < DAK_CRYPTO_SHA256_BYTES; ++index)
        event->digest[index] = digest[index];
    copy_text(event->path, sizeof(event->path), path);
    copy_text(event->rule_id, sizeof(event->rule_id), matched_rule_id);
    ring->next_write = (ring->next_write + 1u) % DAK_BAV_FILE_EVENT_CAPACITY;
    if (ring->count < DAK_BAV_FILE_EVENT_CAPACITY) ++ring->count;
}

int dak_bav_file_event_read(
    const dak_bav_file_event_ring *ring,
    size_t cursor,
    dak_bav_file_event *out_event)
{
    size_t index;
    if (ring == NULL || out_event == NULL || ring->initialized == 0u ||
        cursor >= ring->count) return 0;
    index = (ring->next_write + DAK_BAV_FILE_EVENT_CAPACITY - 1u - cursor) %
        DAK_BAV_FILE_EVENT_CAPACITY;
    *out_event = ring->events[index];
    return 1;
}
