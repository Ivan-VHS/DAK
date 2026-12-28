#ifndef DAK_ROLLBACK_H
#define DAK_ROLLBACK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_RB_CAPACITY 64u

typedef enum DakRbStatus {
    DAK_RB_OK = 0,
    DAK_RB_INVALID_ARGUMENT = -1,
    DAK_RB_EMPTY = -2,
    DAK_RB_FULL = -3,
    DAK_RB_SEQUENCE_EXHAUSTED = -4,
    DAK_RB_CORRUPT = -5,
    DAK_RB_BAD_EPOCH = -6
} DakRbStatus;

typedef struct DakRbEntry {
    uint64_t sequence;
    uint64_t previous_sequence;
    uint64_t from_epoch;
    uint64_t to_epoch;
    uint32_t previous_crc32c;
    uint32_t crc32c;
} DakRbEntry;

typedef struct DakRbLog {
    DakRbEntry entries[DAK_RB_CAPACITY];
    size_t count;
    uint64_t initial_epoch;
    uint64_t current_epoch;
    uint64_t head_seq;
    uint64_t next_seq;
    uint32_t head_crc32c;
} DakRbLog;

DakRbStatus dak_rb_init(DakRbLog *log, uint64_t initial_epoch);
DakRbStatus dak_rb_commit_epoch(DakRbLog *log, uint64_t new_epoch);
DakRbStatus dak_rb_undo_last(DakRbLog *log, uint64_t *restored_epoch);
DakRbStatus dak_rb_verify(const DakRbLog *log);
uint32_t dak_rb_crc32c(const void *data, size_t length);

#ifdef __cplusplus
}
#endif

#endif
