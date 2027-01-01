#ifndef DAK_NATIVE_SYSTEM_ADAPTER_H
#define DAK_NATIVE_SYSTEM_ADAPTER_H

#include <stddef.h>
#include <stdint.h>
#include "dak/reaper/system.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NATIVE_SYSTEM_ADAPTER_ABI 1U
#define DAK_NATIVE_SYSTEM_PATH_MAX 256U
#define DAK_NATIVE_SYSTEM_MAX_WRITE 4096U
#define DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE (UINT64_C(1) << 0)
#define DAK_NATIVE_SYSTEM_APPROVE_REPLACE_FILE (UINT64_C(1) << 1)
#define DAK_NATIVE_SYSTEM_APPROVE_KNOWN_EFFECTS \
    (DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE | DAK_NATIVE_SYSTEM_APPROVE_REPLACE_FILE)

typedef struct DakNativePrincipalV1 {
    uint64_t task_id;
    uint32_t generation;
} DakNativePrincipalV1;

typedef struct DakNativeSystemAdapterConfigV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *sandbox_root;
    DakNativePrincipalV1 owner;
    uint64_t granted_capabilities;
    uint64_t approved_effects;
    uint32_t maximum_create_bytes;
} DakNativeSystemAdapterConfigV1;

typedef struct DakNativeSystemSnapshotV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t process_id;
    uint64_t parent_process_id;
    uint64_t monotonic_ns;
    uint64_t realtime_ns;
} DakNativeSystemSnapshotV1;

typedef struct DakNativeClockJitterRequestV1 {
    uint32_t samples;
    uint32_t reserved;
} DakNativeClockJitterRequestV1;

typedef struct DakNativeClockJitterResultV1 {
    uint32_t samples;
    uint32_t reserved;
    uint64_t minimum_delta_ns;
    uint64_t maximum_delta_ns;
    uint64_t average_delta_ns;
} DakNativeClockJitterResultV1;

typedef struct DakNativeFsPathRequestV1 {
    uint32_t path_bytes;
    char path[DAK_NATIVE_SYSTEM_PATH_MAX];
} DakNativeFsPathRequestV1;

typedef enum DakNativeFileKindV1 {
    DAK_NATIVE_FILE_UNKNOWN = 0,
    DAK_NATIVE_FILE_ELF = 1,
    DAK_NATIVE_FILE_PE = 2,
    DAK_NATIVE_FILE_PNG = 3,
    DAK_NATIVE_FILE_GIF = 4,
    DAK_NATIVE_FILE_PDF = 5,
    DAK_NATIVE_FILE_ZIP = 6,
    DAK_NATIVE_FILE_GZIP = 7
} DakNativeFileKindV1;

typedef struct DakNativeFileMagicResultV1 {
    uint32_t kind;
    uint32_t bytes_read;
    uint8_t prefix[16];
    char type[16];
} DakNativeFileMagicResultV1;

typedef struct DakNativeAtomicWriteRequestV1 {
    uint32_t path_bytes;
    uint32_t data_bytes;
    char path[DAK_NATIVE_SYSTEM_PATH_MAX];
    uint8_t data[DAK_NATIVE_SYSTEM_MAX_WRITE];
} DakNativeAtomicWriteRequestV1;

typedef struct DakNativeSystemAdapterV1 {
    DakSystemHost host;
    DakNativePrincipalV1 owner;
    uint64_t approved_effects;
    uint32_t maximum_create_bytes;
    uint32_t temporary_sequence;
    int root_descriptor;
    uint8_t initialized;
} DakNativeSystemAdapterV1;

DakSystemStatus dak_native_system_adapter_init(
    DakNativeSystemAdapterV1 *adapter,
    const DakNativeSystemAdapterConfigV1 *config,
    DakSystemError *error);
void dak_native_system_adapter_destroy(DakNativeSystemAdapterV1 *adapter);
DakSystemStatus dak_native_system_adapter_invoke(
    DakNativeSystemAdapterV1 *adapter,
    const DakNativePrincipalV1 *caller,
    DakSystemOperation operation,
    const void *input, size_t input_size,
    void *output, size_t output_capacity, size_t *output_size,
    DakSystemError *error);
size_t dak_native_system_program_count(void);
const char *dak_native_system_program_at(size_t index);
int dak_native_system_program_supported(const char *program_id);
DakSystemStatus dak_native_system_program_execute(
    DakNativeSystemAdapterV1 *adapter,
    const DakNativePrincipalV1 *caller,
    const char *program_id,
    uint64_t request_approved_effects,
    const void *input, size_t input_size,
    void *output, size_t output_capacity, size_t *output_size,
    DakSystemError *error);

#ifdef __cplusplus
}
#endif
#endif
