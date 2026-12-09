#ifndef DAK_DABI64_H
#define DAK_DABI64_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_DABI64_ABI_VERSION 1u
#define DAK_DABI64_MAX_ARGUMENTS 4096u
#define DAK_DABI64_MAX_VALUE_BYTES (1024u * 1024u)
#define DAK_DABI64_MAX_ARRAY_ITEMS 100000u
#if defined(_WIN32) && defined(DAK_DABI64_STATIC)
#define DAK_DABI64_EXPORT
#elif defined(_WIN32) && defined(DAK_DABI64_BUILD)
#define DAK_DABI64_EXPORT __declspec(dllexport)
#elif defined(_WIN32)
#define DAK_DABI64_EXPORT __declspec(dllimport)
#elif defined(__GNUC__) || defined(__clang__)
#define DAK_DABI64_EXPORT __attribute__((visibility("default")))
#else
#define DAK_DABI64_EXPORT
#endif
#if defined(_WIN32) && !defined(_WIN64)
#error "DABI64 requires a 64-bit target"
#endif

typedef enum {
    DAK_DABI64_OK = 0,
    DAK_DABI64_INVALID_ARGUMENT = 1,
    DAK_DABI64_ABI_MISMATCH = 2,
    DAK_DABI64_INVALID_VALUE = 3,
    DAK_DABI64_ARITY_ERROR = 4,
    DAK_DABI64_EXECUTION_ERROR = 5,
    DAK_DABI64_OUT_OF_MEMORY = 6
} DakDabi64Status;

typedef enum {
    DAK_DABI64_VALUE_UNIT = 0,
    DAK_DABI64_VALUE_I64 = 1,
    DAK_DABI64_VALUE_BOOL = 2,
    DAK_DABI64_VALUE_UTF8 = 3,
    DAK_DABI64_VALUE_BYTES = 4,
    DAK_DABI64_VALUE_ARRAY_I64 = 5,
    DAK_DABI64_VALUE_HANDLE = 6
} DakDabi64ValueKind;

typedef enum {
    DAK_DABI64_VALUE_BORROWED = 0u,
    DAK_DABI64_VALUE_OWNED = 1u,
    DAK_DABI64_VALUE_IMMUTABLE = 2u
} DakDabi64ValueFlags;

typedef enum {
    DAK_DABI64_LOG_DEBUG = 0,
    DAK_DABI64_LOG_INFO = 1,
    DAK_DABI64_LOG_WARNING = 2,
    DAK_DABI64_LOG_ERROR = 3
} DakDabi64LogLevel;

/*
 * Stable 24-byte value layout. I64 stores two's-complement bits in payload;
 * BOOL stores exactly 0 or 1. UTF8/BYTES use payload as a byte pointer and
 * length in bytes. ARRAY_I64 uses length in elements. HANDLE is opaque.
 * Pointer-bearing values are valid for the call duration unless marked owned.
 */
typedef struct {
    uint32_t kind;
    uint32_t flags;
    uint64_t payload;
    uint64_t length;
} DakDabi64Value;

typedef struct DakDabi64HostV1 DakDabi64HostV1;
typedef struct DakDabi64ModuleV1 DakDabi64ModuleV1;

typedef void *(*DakDabi64AllocateFn)(void *context, uint64_t size, uint64_t alignment);
typedef void (*DakDabi64ReleaseFn)(void *context, void *allocation);
typedef void (*DakDabi64LogFn)(void *context, uint32_t level, const char *message, uint64_t length);

struct DakDabi64HostV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    void *context;
    DakDabi64AllocateFn allocate;
    DakDabi64ReleaseFn release;
    DakDabi64LogFn log;
};

typedef DakDabi64Status (*DakDabi64InvokeFn)(
    const DakDabi64HostV1 *host,
    const DakDabi64Value *arguments,
    uint64_t argument_count,
    DakDabi64Value *result
);
typedef void (*DakDabi64DestroyFn)(const DakDabi64HostV1 *host, void *module_state);

struct DakDabi64ModuleV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *name;
    uint32_t flags;
    uint32_t reserved;
    void *module_state;
    DakDabi64InvokeFn invoke;
    DakDabi64DestroyFn destroy;
};

/* Every DABI64 module exports this one versioned descriptor entry point. */
DAK_DABI64_EXPORT const DakDabi64ModuleV1 *dak_dabi64_module_v1(void);
DAK_DABI64_EXPORT uint32_t dak_dabi64_abi_version(void);
DAK_DABI64_EXPORT DakDabi64Status dak_dabi64_validate_host(const DakDabi64HostV1 *host);
DAK_DABI64_EXPORT DakDabi64Status dak_dabi64_validate_module(const DakDabi64ModuleV1 *module);
DAK_DABI64_EXPORT DakDabi64Status dak_dabi64_validate_value(const DakDabi64Value *value);
DAK_DABI64_EXPORT DakDabi64Status dak_dabi64_invoke(
    const DakDabi64HostV1 *host, const DakDabi64ModuleV1 *module,
    const DakDabi64Value *arguments, uint64_t argument_count,
    DakDabi64Value *result
);
DAK_DABI64_EXPORT void dak_dabi64_value_release(
    const DakDabi64HostV1 *host, DakDabi64Value *value
);

#if defined(__cplusplus)
static_assert(sizeof(DakDabi64Value) == 24u, "DABI64 value layout changed");
static_assert(sizeof(void *) == 8u, "DABI64 needs 64-bit pointers");
#else
_Static_assert(sizeof(DakDabi64Value) == 24u, "DABI64 value layout changed");
_Static_assert(sizeof(void *) == 8u, "DABI64 needs 64-bit pointers");
#endif
#ifdef __cplusplus
}
#endif
#endif
