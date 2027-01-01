#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700
#include "dak/native/system_adapter.h"

#include <stdio.h>
#include <string.h>

#if defined(__unix__) || defined(__APPLE__)
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#ifndef O_CLOEXEC
#define O_CLOEXEC 0
#endif
#ifndef O_NOFOLLOW
#error "Duck POSIX adapter requires O_NOFOLLOW"
#endif
#ifndef AT_SYMLINK_NOFOLLOW
#error "Duck POSIX adapter requires AT_SYMLINK_NOFOLLOW"
#endif

static void set_error(DakSystemError *error, DakSystemStatus status,
                      DakSystemOperation operation, const char *message) {
    if (error == NULL) return;
    error->status = status;
    error->operation = operation;
    (void)snprintf(error->message, sizeof(error->message), "%s", message);
}

static int principal_matches(const DakNativeSystemAdapterV1 *adapter,
                             const DakNativePrincipalV1 *caller) {
    return adapter != NULL && caller != NULL && caller->task_id != 0U &&
           caller->generation != 0U && caller->task_id == adapter->owner.task_id &&
           caller->generation == adapter->owner.generation;
}

static int timespec_ns(const struct timespec *ts, uint64_t *out) {
    uint64_t sec, ns;
    if (ts == NULL || out == NULL || ts->tv_sec < 0 || ts->tv_nsec < 0 ||
        ts->tv_nsec >= 1000000000L) return 0;
    sec = (uint64_t)ts->tv_sec;
    ns = (uint64_t)ts->tv_nsec;
    if (sec > (UINT64_MAX - ns) / UINT64_C(1000000000)) return 0;
    *out = sec * UINT64_C(1000000000) + ns;
    return 1;
}

static int dispatch_posix(void *context, DakSystemOperation operation,
                          const void *input, size_t input_size,
                          void *output, size_t output_capacity,
                          size_t *output_size) {
    (void)context;
    (void)input;
    if (output_size == NULL) return -1;
    *output_size = 0U;
    if (operation == DAK_SYSTEM_PROCESS_CURRENT_ID ||
        operation == DAK_SYSTEM_PROCESS_PARENT_ID) {
        uint64_t value;
        if (input_size != 0U || output == NULL || output_capacity < sizeof(value)) return -1;
        value = operation == DAK_SYSTEM_PROCESS_CURRENT_ID
            ? (uint64_t)(unsigned long)getpid()
            : (uint64_t)(unsigned long)getppid();
        memcpy(output, &value, sizeof(value));
        *output_size = sizeof(value);
        return 0;
    }
    if (operation == DAK_SYSTEM_CLOCK_MONOTONIC_NS ||
        operation == DAK_SYSTEM_CLOCK_REALTIME_NS) {
        struct timespec ts;
        uint64_t value;
        clockid_t id = operation == DAK_SYSTEM_CLOCK_MONOTONIC_NS
            ? CLOCK_MONOTONIC : CLOCK_REALTIME;
        if (input_size != 0U || output == NULL || output_capacity < sizeof(value) ||
            clock_gettime(id, &ts) != 0 || !timespec_ns(&ts, &value)) return -1;
        memcpy(output, &value, sizeof(value));
        *output_size = sizeof(value);
        return 0;
    }
    return -1;
}

/* File operations are deliberately limited to single-component names below root. */
static int safe_name(const char *name, uint32_t bytes) {
    if (name == NULL || bytes == 0U || bytes >= DAK_NATIVE_SYSTEM_PATH_MAX ||
        name[bytes] != '\0' || name[0] == '.') return 0;
    for (uint32_t i = 0U; i < bytes; ++i) {
        unsigned char c = (unsigned char)name[i];
        if (c < 0x21U || c == 0x7fU || c == '/' || c == '\\' || c == ':') return 0;
    }
    return 1;
}

static int path_request(const void *input, size_t size,
                        const char **path, uint32_t *bytes) {
    if (input == NULL || size != sizeof(DakNativeFsPathRequestV1)) return 0;
    const DakNativeFsPathRequestV1 *request = input;
    if (!safe_name(request->path, request->path_bytes)) return 0;
    *path = request->path;
    *bytes = request->path_bytes;
    return 1;
}

static DakSystemStatus invoke_raw(DakNativeSystemAdapterV1 *adapter,
                                 const DakNativePrincipalV1 *caller,
                                 DakSystemOperation op, const void *input,
                                 size_t input_size, void *output,
                                 size_t output_capacity, size_t *output_size,
                                 DakSystemError *error) {
    if (!adapter->initialized || !principal_matches(adapter, caller)) {
        set_error(error, DAK_SYSTEM_ACCESS_DENIED, op, "native adapter principal mismatch");
        return DAK_SYSTEM_ACCESS_DENIED;
    }
    return dak_system_invoke(&adapter->host, op, input, input_size, output,
                             output_capacity, output_size, error);
}

DakSystemStatus dak_native_system_adapter_init(DakNativeSystemAdapterV1 *adapter,
    const DakNativeSystemAdapterConfigV1 *config, DakSystemError *error) {
    struct stat st;
    if (adapter == NULL || config == NULL || config->abi_version != DAK_NATIVE_SYSTEM_ADAPTER_ABI ||
        config->struct_size < sizeof(*config) || config->sandbox_root == NULL ||
        config->owner.task_id == 0U || config->owner.generation == 0U ||
        (config->granted_capabilities & ~DAK_SYSTEM_CAP_KNOWN_MASK) != 0U ||
        (config->approved_effects & ~DAK_NATIVE_SYSTEM_APPROVE_KNOWN_EFFECTS) != 0U ||
        config->maximum_create_bytes == 0U || config->maximum_create_bytes > DAK_NATIVE_SYSTEM_MAX_WRITE) {
        set_error(error, DAK_SYSTEM_INVALID_ARGUMENT, DAK_SYSTEM_OP_INVALID, "invalid adapter configuration");
        return DAK_SYSTEM_INVALID_ARGUMENT;
    }
    memset(adapter, 0, sizeof(*adapter));
    adapter->root_descriptor = open(config->sandbox_root,
        O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (adapter->root_descriptor < 0 || fstat(adapter->root_descriptor, &st) != 0 ||
        !S_ISDIR(st.st_mode) || st.st_uid != geteuid() ||
        (st.st_mode & (S_IWGRP | S_IWOTH)) != 0) {
        if (adapter->root_descriptor >= 0) close(adapter->root_descriptor);
        adapter->root_descriptor = -1;
        set_error(error, DAK_SYSTEM_HOST_FAILURE, DAK_SYSTEM_OP_INVALID,
                  "sandbox root must be owned by the current user and not group/world writable");
        return DAK_SYSTEM_HOST_FAILURE;
    }
    adapter->owner = config->owner;
    adapter->approved_effects = config->approved_effects;
    adapter->maximum_create_bytes = config->maximum_create_bytes;
    adapter->host.abi_version = DAK_SYSTEM_ABI_VERSION;
    adapter->host.struct_size = (uint32_t)sizeof(adapter->host);
    adapter->host.granted_capabilities = config->granted_capabilities;
    adapter->host.context = adapter;
    adapter->host.dispatch = dispatch_posix;
    adapter->initialized = 1U;
    set_error(error, DAK_SYSTEM_OK, DAK_SYSTEM_OP_INVALID, "ok");
    return DAK_SYSTEM_OK;
}

void dak_native_system_adapter_destroy(DakNativeSystemAdapterV1 *adapter) {
    if (adapter == NULL) return;
    if (adapter->root_descriptor >= 0) close(adapter->root_descriptor);
    memset(adapter, 0, sizeof(*adapter));
    adapter->root_descriptor = -1;
}

DakSystemStatus dak_native_system_adapter_invoke(DakNativeSystemAdapterV1 *adapter,
    const DakNativePrincipalV1 *caller, DakSystemOperation operation,
    const void *input, size_t input_size, void *output, size_t output_capacity,
    size_t *output_size, DakSystemError *error) {
    if (adapter == NULL || !adapter->initialized || output_size == NULL) {
        set_error(error, DAK_SYSTEM_INVALID_ARGUMENT, operation, "adapter is not initialized");
        return DAK_SYSTEM_INVALID_ARGUMENT;
    }
    return invoke_raw(adapter, caller, operation, input, input_size, output,
                      output_capacity, output_size, error);
}

static DakSystemStatus program_sysinfo(DakNativeSystemAdapterV1 *a,
    const DakNativePrincipalV1 *caller, void *output, size_t cap, size_t *size,
    DakSystemError *error) {
    DakNativeSystemSnapshotV1 value = {0};
    size_t n = 0U;
    DakSystemStatus status;
    if (output == NULL || cap < sizeof(value)) return DAK_SYSTEM_IO_LIMIT;
    value.abi_version = DAK_NATIVE_SYSTEM_ADAPTER_ABI;
    value.struct_size = (uint32_t)sizeof(value);
    status = invoke_raw(a, caller, DAK_SYSTEM_PROCESS_CURRENT_ID, NULL, 0U, &value.process_id, sizeof(value.process_id), &n, error);
    if (status != DAK_SYSTEM_OK || n != sizeof(value.process_id)) return status != DAK_SYSTEM_OK ? status : DAK_SYSTEM_HOST_CONTRACT_VIOLATION;
    status = invoke_raw(a, caller, DAK_SYSTEM_PROCESS_PARENT_ID, NULL, 0U, &value.parent_process_id, sizeof(value.parent_process_id), &n, error);
    if (status != DAK_SYSTEM_OK || n != sizeof(value.parent_process_id)) return status != DAK_SYSTEM_OK ? status : DAK_SYSTEM_HOST_CONTRACT_VIOLATION;
    status = invoke_raw(a, caller, DAK_SYSTEM_CLOCK_MONOTONIC_NS, NULL, 0U, &value.monotonic_ns, sizeof(value.monotonic_ns), &n, error);
    if (status != DAK_SYSTEM_OK || n != sizeof(value.monotonic_ns)) return status != DAK_SYSTEM_OK ? status : DAK_SYSTEM_HOST_CONTRACT_VIOLATION;
    status = invoke_raw(a, caller, DAK_SYSTEM_CLOCK_REALTIME_NS, NULL, 0U, &value.realtime_ns, sizeof(value.realtime_ns), &n, error);
    if (status != DAK_SYSTEM_OK || n != sizeof(value.realtime_ns)) return status != DAK_SYSTEM_OK ? status : DAK_SYSTEM_HOST_CONTRACT_VIOLATION;
    memcpy(output, &value, sizeof(value));
    *size = sizeof(value);
    return DAK_SYSTEM_OK;
}

static DakSystemStatus program_jitter(DakNativeSystemAdapterV1 *a,
    const DakNativePrincipalV1 *caller, const void *input, size_t input_size,
    void *output, size_t cap, size_t *size, DakSystemError *error) {
    DakNativeClockJitterRequestV1 request;
    DakNativeClockJitterResultV1 result = {0};
    uint64_t previous = 0U, total = 0U;
    size_t n = 0U;
    if (input == NULL || input_size != sizeof(request) || output == NULL || cap < sizeof(result)) return DAK_SYSTEM_INVALID_ARGUMENT;
    memcpy(&request, input, sizeof(request));
    if (request.reserved != 0U || request.samples < 2U || request.samples > 1024U) return DAK_SYSTEM_INVALID_ARGUMENT;
    DakSystemStatus status = invoke_raw(a, caller, DAK_SYSTEM_CLOCK_MONOTONIC_NS, NULL, 0U, &previous, sizeof(previous), &n, error);
    if (status != DAK_SYSTEM_OK || n != sizeof(previous)) return status != DAK_SYSTEM_OK ? status : DAK_SYSTEM_HOST_CONTRACT_VIOLATION;
    result.minimum_delta_ns = UINT64_MAX;
    for (uint32_t i = 1U; i < request.samples; ++i) {
        uint64_t current = 0U, delta;
        status = invoke_raw(a, caller, DAK_SYSTEM_CLOCK_MONOTONIC_NS, NULL, 0U, &current, sizeof(current), &n, error);
        if (status != DAK_SYSTEM_OK || n != sizeof(current) || current < previous) return status != DAK_SYSTEM_OK ? status : DAK_SYSTEM_HOST_CONTRACT_VIOLATION;
        delta = current - previous;
        if (delta < result.minimum_delta_ns) result.minimum_delta_ns = delta;
        if (delta > result.maximum_delta_ns) result.maximum_delta_ns = delta;
        if (delta > UINT64_MAX - total) return DAK_SYSTEM_IO_LIMIT;
        total += delta;
        previous = current;
    }
    result.samples = request.samples - 1U;
    result.average_delta_ns = total / result.samples;
    memcpy(output, &result, sizeof(result));
    *size = sizeof(result);
    return DAK_SYSTEM_OK;
}

static DakSystemStatus program_file_magic(DakNativeSystemAdapterV1 *a,
    const DakNativePrincipalV1 *caller, const void *input, size_t input_size,
    void *output, size_t cap, size_t *size) {
    const char *name = NULL;
    uint32_t name_bytes = 0U;
    int fd;
    struct stat st;
    uint8_t prefix[16] = {0};
    ssize_t count;
    DakNativeFileMagicResultV1 result = {0};
    if (a == NULL || !principal_matches(a, caller) || (a->host.granted_capabilities & (DAK_SYSTEM_CAP_FS_HANDLE | DAK_SYSTEM_CAP_FS_READ)) != (DAK_SYSTEM_CAP_FS_HANDLE | DAK_SYSTEM_CAP_FS_READ)) return DAK_SYSTEM_ACCESS_DENIED;
    if (!path_request(input, input_size, &name, &name_bytes) || output == NULL || cap < sizeof(result)) return DAK_SYSTEM_INVALID_ARGUMENT;
    if (fstatat(a->root_descriptor, name, &st, AT_SYMLINK_NOFOLLOW) != 0 || !S_ISREG(st.st_mode))
        return DAK_SYSTEM_ACCESS_DENIED;
    fd = openat(a->root_descriptor, name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return DAK_SYSTEM_HOST_FAILURE;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) { close(fd); return DAK_SYSTEM_ACCESS_DENIED; }
    do { count = read(fd, prefix, sizeof(prefix)); } while (count < 0 && errno == EINTR);
    close(fd);
    if (count < 0) return DAK_SYSTEM_HOST_FAILURE;
    result.bytes_read = (uint32_t)count;
    memcpy(result.prefix, prefix, (size_t)count);
    if (count >= 4 && memcmp(prefix, "\x7f" "ELF", 4U) == 0) { result.kind = DAK_NATIVE_FILE_ELF; strcpy(result.type, "ELF"); }
    else if (count >= 2 && prefix[0] == 'M' && prefix[1] == 'Z') { result.kind = DAK_NATIVE_FILE_PE; strcpy(result.type, "PE/DOS"); }
    else if (count >= 8 && memcmp(prefix, "\x89PNG\r\n\x1a\n", 8U) == 0) { result.kind = DAK_NATIVE_FILE_PNG; strcpy(result.type, "PNG"); }
    else if (count >= 6 && (memcmp(prefix, "GIF87a", 6U) == 0 || memcmp(prefix, "GIF89a", 6U) == 0)) { result.kind = DAK_NATIVE_FILE_GIF; strcpy(result.type, "GIF"); }
    else if (count >= 5 && memcmp(prefix, "%PDF-", 5U) == 0) { result.kind = DAK_NATIVE_FILE_PDF; strcpy(result.type, "PDF"); }
    else if (count >= 4 && memcmp(prefix, "PK\x03\x04", 4U) == 0) { result.kind = DAK_NATIVE_FILE_ZIP; strcpy(result.type, "ZIP"); }
    else if (count >= 2 && prefix[0] == 0x1fU && prefix[1] == 0x8bU) { result.kind = DAK_NATIVE_FILE_GZIP; strcpy(result.type, "GZIP"); }
    else strcpy(result.type, "unknown");
    memcpy(output, &result, sizeof(result));
    *size = sizeof(result);
    return DAK_SYSTEM_OK;
}

static DakSystemStatus program_atomic_write(DakNativeSystemAdapterV1 *a,
    const DakNativePrincipalV1 *caller, uint64_t request_approved_effects,
    const void *input, size_t input_size, void *output, size_t cap, size_t *size) {
    const DakNativeAtomicWriteRequestV1 *request = input;
    char temporary[DAK_NATIVE_SYSTEM_PATH_MAX];
    int fd = -1;
    size_t written = 0U;
    uint64_t result;
    int replace_existing;

    if (a == NULL || !principal_matches(a, caller)) return DAK_SYSTEM_ACCESS_DENIED;
    if ((a->host.granted_capabilities & DAK_SYSTEM_CAP_FS_WRITE) == 0U ||
        (request_approved_effects != DAK_NATIVE_SYSTEM_APPROVE_CREATE_ONLY_FILE &&
         request_approved_effects != DAK_NATIVE_SYSTEM_APPROVE_REPLACE_FILE) ||
        (a->approved_effects & request_approved_effects) != request_approved_effects) {
        return DAK_SYSTEM_ACCESS_DENIED;
    }
    if (request == NULL || input_size != sizeof(*request) || output == NULL || cap < sizeof(result) ||
        request->data_bytes == 0U ||
        request->data_bytes > a->maximum_create_bytes || request->data_bytes > DAK_NATIVE_SYSTEM_MAX_WRITE ||
        !safe_name(request->path, request->path_bytes)) return DAK_SYSTEM_INVALID_ARGUMENT;

    replace_existing = request_approved_effects == DAK_NATIVE_SYSTEM_APPROVE_REPLACE_FILE;
    if (replace_existing) {
        struct stat target_before, target_opened;
        int target_fd;
        if (fstatat(a->root_descriptor, request->path, &target_before,
                    AT_SYMLINK_NOFOLLOW) != 0 || !S_ISREG(target_before.st_mode) ||
            target_before.st_uid != geteuid()) {
            return DAK_SYSTEM_ACCESS_DENIED;
        }
        target_fd = openat(a->root_descriptor, request->path,
                           O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
        if (target_fd < 0) return DAK_SYSTEM_ACCESS_DENIED;
        if (fstat(target_fd, &target_opened) != 0 || !S_ISREG(target_opened.st_mode) ||
            target_opened.st_uid != geteuid() ||
            target_opened.st_dev != target_before.st_dev ||
            target_opened.st_ino != target_before.st_ino) {
            (void)close(target_fd);
            return DAK_SYSTEM_ACCESS_DENIED;
        }
        (void)close(target_fd);
    }

    for (unsigned attempt = 0U; attempt < 16U; ++attempt) {
        int n = snprintf(temporary, sizeof(temporary), ".duck-tmp-%ld-%u",
                         (long)getpid(), ++a->temporary_sequence);
        if (n <= 0 || (size_t)n >= sizeof(temporary)) break;
        fd = openat(a->root_descriptor, temporary,
                    O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
        if (fd >= 0 || errno != EEXIST) break;
    }
    if (fd < 0) return DAK_SYSTEM_HOST_FAILURE;
    while (written < request->data_bytes) {
        ssize_t n = write(fd, request->data + written,
                          (size_t)request->data_bytes - written);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) goto fail;
        written += (size_t)n;
    }
    if (fsync(fd) != 0) goto fail;
    if (close(fd) != 0) {
        fd = -1;
        goto fail;
    }
    fd = -1;

    if (replace_existing) {
        /* renameat replaces the directory entry and never follows a target symlink. */
        if (renameat(a->root_descriptor, temporary,
                     a->root_descriptor, request->path) != 0) goto fail;
    } else {
        /* linkat is the no-clobber commit for explicitly approved creation. */
        if (linkat(a->root_descriptor, temporary,
                   a->root_descriptor, request->path, 0) != 0) goto fail;
        if (unlinkat(a->root_descriptor, temporary, 0) != 0)
            return DAK_SYSTEM_HOST_FAILURE;
    }
    if (fsync(a->root_descriptor) != 0) return DAK_SYSTEM_HOST_FAILURE;
    result = (uint64_t)written;
    memcpy(output, &result, sizeof(result));
    *size = sizeof(result);
    return DAK_SYSTEM_OK;

fail:
    if (fd >= 0) (void)close(fd);
    (void)unlinkat(a->root_descriptor, temporary, 0);
    return DAK_SYSTEM_HOST_FAILURE;
}

size_t dak_native_system_program_count(void) { return 4U; }
const char *dak_native_system_program_at(size_t index) {
    static const char *const programs[] = {"sysinfo-snapshot", "clock-jitter", "file-magic-db", "atomic-write"};
    return index < 4U ? programs[index] : NULL;
}
int dak_native_system_program_supported(const char *id) {
    if (id == NULL) return 0;
    for (size_t i = 0U; i < 4U; ++i) if (strcmp(id, dak_native_system_program_at(i)) == 0) return 1;
    return 0;
}

DakSystemStatus dak_native_system_program_execute(DakNativeSystemAdapterV1 *a,
    const DakNativePrincipalV1 *caller, const char *id, uint64_t request_approved_effects,
    const void *input, size_t input_size, void *output, size_t cap, size_t *size,
    DakSystemError *error) {
    DakSystemStatus status;
    if (size != NULL) *size = 0U;
    if (a == NULL || !a->initialized || caller == NULL || id == NULL || size == NULL) return DAK_SYSTEM_INVALID_ARGUMENT;
    if (!principal_matches(a, caller)) return DAK_SYSTEM_ACCESS_DENIED;
    if ((request_approved_effects & ~a->approved_effects) != 0U) return DAK_SYSTEM_ACCESS_DENIED;
    if (request_approved_effects != 0U && strcmp(id, "atomic-write") != 0)
        return DAK_SYSTEM_ACCESS_DENIED;
    if (strcmp(id, "sysinfo-snapshot") == 0 && input_size == 0U) status = program_sysinfo(a, caller, output, cap, size, error);
    else if (strcmp(id, "clock-jitter") == 0) status = program_jitter(a, caller, input, input_size, output, cap, size, error);
    else if (strcmp(id, "file-magic-db") == 0) status = program_file_magic(a, caller, input, input_size, output, cap, size);
    else if (strcmp(id, "atomic-write") == 0) status = program_atomic_write(a, caller, request_approved_effects, input, input_size, output, cap, size);
    else { set_error(error, DAK_SYSTEM_UNKNOWN_OPERATION, DAK_SYSTEM_OP_INVALID, "program has no native adapter"); return DAK_SYSTEM_UNKNOWN_OPERATION; }
    if (status != DAK_SYSTEM_OK) set_error(error, status, DAK_SYSTEM_OP_INVALID, "native program request failed");
    else set_error(error, DAK_SYSTEM_OK, DAK_SYSTEM_OP_INVALID, "ok");
    return status;
}
#else
DakSystemStatus dak_native_system_adapter_init(DakNativeSystemAdapterV1 *a, const DakNativeSystemAdapterConfigV1 *c, DakSystemError *e) { (void)a; (void)c; (void)e; return DAK_SYSTEM_HOST_FAILURE; }
void dak_native_system_adapter_destroy(DakNativeSystemAdapterV1 *a) { (void)a; }
DakSystemStatus dak_native_system_adapter_invoke(DakNativeSystemAdapterV1 *a,const DakNativePrincipalV1 *p,DakSystemOperation o,const void *i,size_t is,void *out,size_t cap,size_t *n,DakSystemError *e) { (void)a;(void)p;(void)o;(void)i;(void)is;(void)out;(void)cap;(void)n;(void)e;return DAK_SYSTEM_HOST_FAILURE; }
size_t dak_native_system_program_count(void) { return 0U; }
const char *dak_native_system_program_at(size_t i) { (void)i; return NULL; }
int dak_native_system_program_supported(const char *id) { (void)id; return 0; }
DakSystemStatus dak_native_system_program_execute(DakNativeSystemAdapterV1 *a,const DakNativePrincipalV1 *p,const char *id,uint64_t effects,const void *i,size_t is,void *out,size_t cap,size_t *n,DakSystemError *e) { (void)a;(void)p;(void)id;(void)effects;(void)i;(void)is;(void)out;(void)cap;(void)n;(void)e;return DAK_SYSTEM_HOST_FAILURE; }
#endif
