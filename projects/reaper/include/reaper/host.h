#ifndef REAPER_HOST_H
#define REAPER_HOST_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_HOST_API_VERSION 1u
#define REAPER_HOST_PATH_MAX 4096u
#define REAPER_HOST_PROCESS_ARG_MAX 128u
#define REAPER_HOST_PROCESS_TEXT_MAX 65536u
#define REAPER_HOST_READ_MAX (16u * 1024u * 1024u)

typedef enum {
    REAPER_HOST_OK = 0,
    REAPER_HOST_INVALID_ARGUMENT,
    REAPER_HOST_NOT_FOUND,
    REAPER_HOST_PERMISSION_DENIED,
    REAPER_HOST_NOT_REGULAR_FILE,
    REAPER_HOST_LIMIT_EXCEEDED,
    REAPER_HOST_IO_ERROR,
    REAPER_HOST_UNSUPPORTED,
    REAPER_HOST_PROCESS_ERROR,
    REAPER_HOST_PROCESS_RUNNING
} ReaperHostStatus;

typedef enum {
    REAPER_HOST_FORMAT_UNKNOWN = 0,
    REAPER_HOST_FORMAT_PE32,
    REAPER_HOST_FORMAT_PE32_PLUS,
    REAPER_HOST_FORMAT_ELF32,
    REAPER_HOST_FORMAT_ELF64
} ReaperHostBinaryFormat;

typedef enum {
    REAPER_HOST_ARCH_UNKNOWN = 0,
    REAPER_HOST_ARCH_X86,
    REAPER_HOST_ARCH_X86_64,
    REAPER_HOST_ARCH_ARM,
    REAPER_HOST_ARCH_ARMV7,
    REAPER_HOST_ARCH_AARCH64,
    REAPER_HOST_ARCH_MIPS,
    REAPER_HOST_ARCH_PPC,
    REAPER_HOST_ARCH_PPC64,
    REAPER_HOST_ARCH_RISCV32,
    REAPER_HOST_ARCH_RISCV64
} ReaperHostArchitecture;

typedef struct {
    int exists;
    int is_regular_file;
    int is_directory;
    int is_symlink;
    int executable;
    uint64_t size_bytes;
    uint64_t modified_seconds;
} ReaperHostFileInfo;

typedef struct {
    ReaperHostBinaryFormat format;
    ReaperHostArchitecture architecture;
    uint32_t machine;
    uint64_t file_size_bytes;
    int executable;
    char sha256[65];
} ReaperHostBinaryInfo;

typedef struct {
    uint64_t process_id;
    uintptr_t native_handle;
    int running;
    int exit_code;
} ReaperHostProcess;

typedef struct {
    ReaperHostStatus code;
    int system_error;
    char message[192];
} ReaperHostError;

uint32_t reaper_host_api_version(void);
const char *reaper_host_status_name(ReaperHostStatus status);
const char *reaper_host_binary_format_name(ReaperHostBinaryFormat format);
const char *reaper_host_architecture_name(ReaperHostArchitecture architecture);

ReaperHostStatus reaper_host_path_info(
    const char *path, ReaperHostFileInfo *info, ReaperHostError *error
);
ReaperHostStatus reaper_host_read_bytes(
    const char *path, uint64_t offset, size_t count,
    unsigned char *output, size_t output_capacity, size_t *bytes_read,
    ReaperHostError *error
);
ReaperHostStatus reaper_host_write_atomic(
    const char *path, const void *data, size_t data_size,
    ReaperHostError *error
);
ReaperHostStatus reaper_host_sha256_file(
    const char *path, char output_hex[65], ReaperHostError *error
);
ReaperHostStatus reaper_host_sha256_bytes(
    const void *data, size_t data_size, char output_hex[65],
    ReaperHostError *error
);
ReaperHostStatus reaper_host_find_program(
    const char *name, char *output_path, size_t output_capacity,
    ReaperHostError *error
);
ReaperHostStatus reaper_host_inspect_executable(
    const char *path, ReaperHostBinaryInfo *info, ReaperHostError *error
);

/* argv is a literal argument vector. This API never invokes a shell.
 * Process creation is a separate capability and must be granted by the
 * embedding host before this function is exposed to a .rpr program. */
ReaperHostStatus reaper_host_process_spawn(
    const char *const *argv, size_t argc, const char *working_directory,
    ReaperHostProcess *process, ReaperHostError *error
);
ReaperHostStatus reaper_host_process_poll(
    ReaperHostProcess *process, ReaperHostError *error
);
ReaperHostStatus reaper_host_process_wait(
    ReaperHostProcess *process, uint32_t timeout_ms,
    ReaperHostError *error
);
void reaper_host_process_close(ReaperHostProcess *process);

#ifdef __cplusplus
}
#endif

#endif
