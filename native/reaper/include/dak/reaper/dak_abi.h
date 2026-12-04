#ifndef REAPER_DAK_ABI_H
#define REAPER_DAK_ABI_H

#include <stddef.h>
#include <stdint.h>

#define DAK_DABI64_MAJOR 1u
#define DAK_DABI64_MINOR 0u
#define DAK_DABI64_MAGIC UINT32_C(0x49424144)
#define DAK_DABI64_NOTE_TYPE UINT32_C(0x44414249)
#define DAK_DABI64_ELF_OSABI 0xD5u

/* Shared names used by target-independent code and the DABI64 ELF note writer. */
#define REAPER_DAK_ABI_MAJOR DAK_DABI64_MAJOR
#define REAPER_DAK_ABI_MINOR DAK_DABI64_MINOR
#define REAPER_DAK_ABI_NOTE_TYPE DAK_DABI64_NOTE_TYPE
#define REAPER_DAK_ABI_ARCH_X86_64 1u
#define REAPER_DAK_ABI_NOTE_FLAGS 0u

typedef enum ReaperDakValueKind {
    REAPER_DAK_VALUE_UNIT = 0,
    REAPER_DAK_VALUE_I64 = 1
} ReaperDakValueKind;

typedef struct ReaperDakValue {
    uint64_t payload;
    uint32_t kind;
    uint32_t flags;
} ReaperDakValue;

typedef struct ReaperDakCallFrame {
    uint32_t magic;
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t byte_size;
    uint32_t argument_count;
    uint32_t capture_count;
    uint32_t flags;
    uint32_t reserved0;
    uint32_t reserved1;
    const ReaperDakValue *arguments;
    const ReaperDakValue *captures;
} ReaperDakCallFrame;

typedef struct ReaperDakCallResult {
    ReaperDakValue value;
} ReaperDakCallResult;

typedef enum ReaperDakAbiStatus {
    REAPER_DAK_STATUS_OK = 0,
    REAPER_DAK_STATUS_INVALID_POINTER = 1,
    REAPER_DAK_STATUS_BAD_ALIGNMENT = 5,
    REAPER_DAK_STATUS_ARITHMETIC_OVERFLOW = 16,
    REAPER_DAK_STATUS_DIVISION_BY_ZERO = 17,
    REAPER_DAK_STATUS_BAD_MAGIC = 2,
    REAPER_DAK_STATUS_VERSION_MISMATCH = 3,
    REAPER_DAK_STATUS_BAD_FRAME_SIZE = 4,
    REAPER_DAK_STATUS_INVALID_FLAGS = 7,
    REAPER_DAK_STATUS_BAD_ARGUMENT_LAYOUT = 18
} ReaperDakAbiStatus;

_Static_assert(sizeof(ReaperDakValue) == 16, "DABI64 value layout mismatch");
_Static_assert(offsetof(ReaperDakValue, payload) == 0, "DABI64 payload offset mismatch");
_Static_assert(offsetof(ReaperDakValue, kind) == 8, "DABI64 kind offset mismatch");
_Static_assert(offsetof(ReaperDakValue, flags) == 12, "DABI64 value flags offset mismatch");
_Static_assert(sizeof(ReaperDakCallFrame) == 48, "DABI64 frame layout mismatch");
_Static_assert(offsetof(ReaperDakCallFrame, magic) == 0, "DABI64 magic offset mismatch");
_Static_assert(offsetof(ReaperDakCallFrame, abi_major) == 4, "DABI64 major offset mismatch");
_Static_assert(offsetof(ReaperDakCallFrame, byte_size) == 8, "DABI64 size offset mismatch");
_Static_assert(offsetof(ReaperDakCallFrame, argument_count) == 12, "DABI64 argument count offset mismatch");
_Static_assert(offsetof(ReaperDakCallFrame, arguments) == 32, "DABI64 argument offset mismatch");
_Static_assert(offsetof(ReaperDakCallFrame, captures) == 40, "DABI64 capture offset mismatch");
_Static_assert(sizeof(ReaperDakCallResult) == 16, "DABI64 result layout mismatch");

#endif
