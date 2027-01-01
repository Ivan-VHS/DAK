#define _POSIX_C_SOURCE 200809L
#include "reaper/host.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#else
#include <sys/types.h>
#endif

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <wchar.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#endif

#define REAPER_HOST_MAX_EXECUTABLE_BYTES (UINT64_C(8) * 1024u * 1024u * 1024u)
#define REAPER_HOST_MAX_PE_OFFSET (1024u * 1024u)
#define REAPER_HOST_SHA256_BLOCK 64u

static ReaperHostStatus host_fail(
    ReaperHostError *error,
    ReaperHostStatus status,
    int system_error,
    const char *message
) {
    if (error != NULL) {
        error->code = status;
        error->system_error = system_error;
        (void)snprintf(error->message, sizeof error->message, "%s",
                       message != NULL ? message : "");
    }
    return status;
}

static void host_clear_error(ReaperHostError *error) {
    if (error != NULL) {
        error->code = REAPER_HOST_OK;
        error->system_error = 0;
        error->message[0] = '\0';
    }
}

static int bounded_path(const char *path) {
    size_t length;
    if (path == NULL || path[0] == '\0') return 0;
    length = strlen(path);
    return length < REAPER_HOST_PATH_MAX && strchr(path, '\0') != NULL;
}

uint32_t reaper_host_api_version(void) {
    return REAPER_HOST_API_VERSION;
}

const char *reaper_host_status_name(ReaperHostStatus status) {
    switch (status) {
    case REAPER_HOST_OK: return "ok";
    case REAPER_HOST_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_HOST_NOT_FOUND: return "not-found";
    case REAPER_HOST_PERMISSION_DENIED: return "permission-denied";
    case REAPER_HOST_NOT_REGULAR_FILE: return "not-regular-file";
    case REAPER_HOST_LIMIT_EXCEEDED: return "limit-exceeded";
    case REAPER_HOST_IO_ERROR: return "io-error";
    case REAPER_HOST_UNSUPPORTED: return "unsupported";
    case REAPER_HOST_PROCESS_ERROR: return "process-error";
    case REAPER_HOST_PROCESS_RUNNING: return "process-running";
    default: return "invalid-status";
    }
}

const char *reaper_host_binary_format_name(ReaperHostBinaryFormat format) {
    switch (format) {
    case REAPER_HOST_FORMAT_PE32: return "PE32";
    case REAPER_HOST_FORMAT_PE32_PLUS: return "PE32+";
    case REAPER_HOST_FORMAT_ELF32: return "ELF32";
    case REAPER_HOST_FORMAT_ELF64: return "ELF64";
    default: return "unknown";
    }
}

const char *reaper_host_architecture_name(ReaperHostArchitecture architecture) {
    switch (architecture) {
    case REAPER_HOST_ARCH_X86: return "x86";
    case REAPER_HOST_ARCH_X86_64: return "x86_64";
    case REAPER_HOST_ARCH_ARM: return "arm";
    case REAPER_HOST_ARCH_ARMV7: return "armv7";
    case REAPER_HOST_ARCH_AARCH64: return "aarch64";
    case REAPER_HOST_ARCH_MIPS: return "mips";
    case REAPER_HOST_ARCH_PPC: return "ppc";
    case REAPER_HOST_ARCH_PPC64: return "ppc64";
    case REAPER_HOST_ARCH_RISCV32: return "riscv32";
    case REAPER_HOST_ARCH_RISCV64: return "riscv64";
    default: return "unknown";
    }
}

ReaperHostStatus reaper_host_path_info(
    const char *path, ReaperHostFileInfo *info, ReaperHostError *error
) {
    if (!bounded_path(path) || info == NULL) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "path and file-info output are required");
    }
    memset(info, 0, sizeof *info);
#ifdef _WIN32
    {
        const DWORD attributes = GetFileAttributesA(path);
        struct _stat64 metadata;
        if (attributes == INVALID_FILE_ATTRIBUTES) {
            const DWORD code = GetLastError();
            if (code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND) {
                host_clear_error(error);
                return REAPER_HOST_OK;
            }
            return host_fail(error, REAPER_HOST_IO_ERROR, (int)code,
                             "cannot inspect path attributes");
        }
        info->exists = 1;
        info->is_symlink = (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u;
        info->is_directory = (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0u;
        if (_stat64(path, &metadata) == 0) {
            info->is_regular_file = (metadata.st_mode & _S_IFREG) != 0;
            info->size_bytes = info->is_regular_file
                ? (uint64_t)metadata.st_size : UINT64_C(0);
            info->modified_seconds = (uint64_t)metadata.st_mtime;
            info->executable = info->is_regular_file;
        }
    }
#else
    {
        struct stat link_metadata;
        struct stat metadata;
        if (lstat(path, &link_metadata) != 0) {
            if (errno == ENOENT || errno == ENOTDIR) {
                host_clear_error(error);
                return REAPER_HOST_OK;
            }
            return host_fail(error, errno == EACCES ? REAPER_HOST_PERMISSION_DENIED
                                                    : REAPER_HOST_IO_ERROR,
                             errno, "cannot inspect path metadata");
        }
        info->exists = 1;
        info->is_symlink = S_ISLNK(link_metadata.st_mode) ? 1 : 0;
        if (stat(path, &metadata) == 0) {
            info->is_regular_file = S_ISREG(metadata.st_mode) ? 1 : 0;
            info->is_directory = S_ISDIR(metadata.st_mode) ? 1 : 0;
            info->size_bytes = info->is_regular_file
                ? (uint64_t)metadata.st_size : UINT64_C(0);
            info->modified_seconds = (uint64_t)metadata.st_mtime;
            info->executable = info->is_regular_file &&
                (metadata.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH)) != 0;
        }
    }
#endif
    host_clear_error(error);
    return REAPER_HOST_OK;
}

ReaperHostStatus reaper_host_read_bytes(
    const char *path, uint64_t offset, size_t count,
    unsigned char *output, size_t output_capacity, size_t *bytes_read,
    ReaperHostError *error
) {
    ReaperHostFileInfo info;
    FILE *stream;
    size_t read_count;
    if (bytes_read != NULL) *bytes_read = 0u;
    if (!bounded_path(path) || bytes_read == NULL ||
        (count > 0u && output == NULL) || count > output_capacity ||
        count > REAPER_HOST_READ_MAX) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "read_bytes arguments are invalid or exceed the 16 MiB limit");
    }
    if (reaper_host_path_info(path, &info, error) != REAPER_HOST_OK)
        return error != NULL ? error->code : REAPER_HOST_IO_ERROR;
    if (!info.exists) {
        return host_fail(error, REAPER_HOST_NOT_FOUND, 0, "file does not exist");
    }
    if (info.is_symlink) {
        return host_fail(error, REAPER_HOST_PERMISSION_DENIED, 0,
                         "symbolic-link input is not accepted");
    }
    if (!info.is_regular_file) {
        return host_fail(error, REAPER_HOST_NOT_REGULAR_FILE, 0,
                         "input must be a regular file");
    }
    if (offset > info.size_bytes) {
        host_clear_error(error);
        return REAPER_HOST_OK;
    }
    stream = fopen(path, "rb");
    if (stream == NULL) {
        return host_fail(error, errno == EACCES ? REAPER_HOST_PERMISSION_DENIED
                                                : REAPER_HOST_IO_ERROR,
                         errno, "cannot open file for binary reading");
    }
#ifdef _WIN32
    if (offset > (uint64_t)INT64_MAX ||
        _fseeki64(stream, (__int64)offset, SEEK_SET) != 0) {
#else
    if (offset > (uint64_t)INT64_MAX ||
        fseeko(stream, (off_t)offset, SEEK_SET) != 0) {
#endif
        const int code = errno;
        (void)fclose(stream);
        return host_fail(error, REAPER_HOST_IO_ERROR, code,
                         "cannot seek to requested file offset");
    }
    read_count = fread(output, 1u, count, stream);
    if (ferror(stream)) {
        const int code = errno;
        (void)fclose(stream);
        return host_fail(error, REAPER_HOST_IO_ERROR, code,
                         "binary file read failed");
    }
    (void)fclose(stream);
    *bytes_read = read_count;
    host_clear_error(error);
    return REAPER_HOST_OK;
}

ReaperHostStatus reaper_host_write_atomic(
    const char *path, const void *data, size_t data_size,
    ReaperHostError *error
) {
    char temporary[REAPER_HOST_PATH_MAX];
    char parent[REAPER_HOST_PATH_MAX];
    char *separator;
    ReaperHostFileInfo target_info;
    if (!bounded_path(path) || (data_size > 0u && data == NULL) ||
        data_size > REAPER_HOST_READ_MAX) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "atomic-write arguments are invalid or exceed 16 MiB");
    }
    if (reaper_host_path_info(path, &target_info, error) != REAPER_HOST_OK)
        return error != NULL ? error->code : REAPER_HOST_IO_ERROR;
    if (target_info.is_symlink || target_info.is_directory) {
        return host_fail(error, REAPER_HOST_PERMISSION_DENIED, 0,
                         "atomic-write target cannot be a symbolic link or directory");
    }
    if (strlen(path) >= sizeof parent) {
        return host_fail(error, REAPER_HOST_LIMIT_EXCEEDED, 0,
                         "destination path is too long");
    }
    (void)snprintf(parent, sizeof parent, "%s", path);
    separator = strrchr(parent, '/');
#ifdef _WIN32
    {
        char *backslash = strrchr(parent, '\\');
        if (backslash != NULL && (separator == NULL || backslash > separator))
            separator = backslash;
    }
#endif
    if (separator == NULL) {
        (void)snprintf(parent, sizeof parent, ".");
    } else if (separator == parent) {
        separator[1] = '\0';
    } else {
        *separator = '\0';
    }
#ifdef _WIN32
    {
        FILE *stream;
        DWORD moved;
        if (GetTempFileNameA(parent, "rpr", 0u, temporary) == 0u) {
            return host_fail(error, REAPER_HOST_IO_ERROR, (int)GetLastError(),
                             "cannot create same-directory temporary file");
        }
        stream = fopen(temporary, "wb");
        if (stream == NULL) {
            const int code = errno;
            (void)DeleteFileA(temporary);
            return host_fail(error, REAPER_HOST_IO_ERROR, code,
                             "cannot open temporary output file");
        }
        if (data_size > 0u && fwrite(data, 1u, data_size, stream) != data_size) {
            const int code = errno;
            (void)fclose(stream);
            (void)DeleteFileA(temporary);
            return host_fail(error, REAPER_HOST_IO_ERROR, code,
                             "cannot write temporary output file");
        }
        if (fflush(stream) != 0 || _commit(_fileno(stream)) != 0) {
            const int code = errno;
            (void)fclose(stream);
            (void)DeleteFileA(temporary);
            return host_fail(error, REAPER_HOST_IO_ERROR, code,
                             "cannot flush temporary output file");
        }
        (void)fclose(stream);
        moved = MoveFileExA(temporary, path,
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
        if (moved == 0u) {
            const DWORD code = GetLastError();
            (void)DeleteFileA(temporary);
            return host_fail(error, REAPER_HOST_IO_ERROR, (int)code,
                             "cannot atomically replace destination file");
        }
    }
#else
    {
        int descriptor;
        FILE *stream;
        const size_t template_length = strlen(parent) + sizeof "/.reaper-XXXXXX";
        char *template_path = (char *)malloc(template_length);
        if (template_path == NULL) {
            return host_fail(error, REAPER_HOST_IO_ERROR, ENOMEM,
                             "out of memory creating temporary path");
        }
        (void)snprintf(template_path, template_length, "%s/.reaper-XXXXXX", parent);
        descriptor = mkstemp(template_path);
        if (descriptor < 0) {
            const int code = errno;
            free(template_path);
            return host_fail(error, code == EACCES ? REAPER_HOST_PERMISSION_DENIED
                                                    : REAPER_HOST_IO_ERROR,
                             code, "cannot create same-directory temporary file");
        }
        (void)fchmod(descriptor, S_IRUSR | S_IWUSR);
        stream = fdopen(descriptor, "wb");
        if (stream == NULL) {
            const int code = errno;
            (void)close(descriptor);
            (void)unlink(template_path);
            free(template_path);
            return host_fail(error, REAPER_HOST_IO_ERROR, code,
                             "cannot open temporary output stream");
        }
        if (data_size > 0u && fwrite(data, 1u, data_size, stream) != data_size) {
            const int code = errno;
            (void)fclose(stream);
            (void)unlink(template_path);
            free(template_path);
            return host_fail(error, REAPER_HOST_IO_ERROR, code,
                             "cannot write temporary output file");
        }
        if (fflush(stream) != 0 || fsync(fileno(stream)) != 0) {
            const int code = errno;
            (void)fclose(stream);
            (void)unlink(template_path);
            free(template_path);
            return host_fail(error, REAPER_HOST_IO_ERROR, code,
                             "cannot flush temporary output file");
        }
        if (fclose(stream) != 0) {
            const int code = errno;
            (void)unlink(template_path);
            free(template_path);
            return host_fail(error, REAPER_HOST_IO_ERROR, code,
                             "cannot close temporary output file");
        }
        if (rename(template_path, path) != 0) {
            const int code = errno;
            (void)unlink(template_path);
            free(template_path);
            return host_fail(error, REAPER_HOST_IO_ERROR, code,
                             "cannot atomically replace destination file");
        }
        free(template_path);
        {
            int directory_fd = open(parent, O_RDONLY);
            if (directory_fd >= 0) {
                (void)fsync(directory_fd);
                (void)close(directory_fd);
            }
        }
    }
#endif
    host_clear_error(error);
    return REAPER_HOST_OK;
}

/* Compact, dependency-free SHA-256 implementation; all arithmetic is unsigned. */
typedef struct {
    uint32_t state[8];
    uint64_t bit_count;
    unsigned char block[REAPER_HOST_SHA256_BLOCK];
    size_t block_length;
} ReaperSha256;

static const uint32_t SHA256_K[64] = {
    UINT32_C(0x428a2f98), UINT32_C(0x71374491), UINT32_C(0xb5c0fbcf), UINT32_C(0xe9b5dba5),
    UINT32_C(0x3956c25b), UINT32_C(0x59f111f1), UINT32_C(0x923f82a4), UINT32_C(0xab1c5ed5),
    UINT32_C(0xd807aa98), UINT32_C(0x12835b01), UINT32_C(0x243185be), UINT32_C(0x550c7dc3),
    UINT32_C(0x72be5d74), UINT32_C(0x80deb1fe), UINT32_C(0x9bdc06a7), UINT32_C(0xc19bf174),
    UINT32_C(0xe49b69c1), UINT32_C(0xefbe4786), UINT32_C(0x0fc19dc6), UINT32_C(0x240ca1cc),
    UINT32_C(0x2de92c6f), UINT32_C(0x4a7484aa), UINT32_C(0x5cb0a9dc), UINT32_C(0x76f988da),
    UINT32_C(0x983e5152), UINT32_C(0xa831c66d), UINT32_C(0xb00327c8), UINT32_C(0xbf597fc7),
    UINT32_C(0xc6e00bf3), UINT32_C(0xd5a79147), UINT32_C(0x06ca6351), UINT32_C(0x14292967),
    UINT32_C(0x27b70a85), UINT32_C(0x2e1b2138), UINT32_C(0x4d2c6dfc), UINT32_C(0x53380d13),
    UINT32_C(0x650a7354), UINT32_C(0x766a0abb), UINT32_C(0x81c2c92e), UINT32_C(0x92722c85),
    UINT32_C(0xa2bfe8a1), UINT32_C(0xa81a664b), UINT32_C(0xc24b8b70), UINT32_C(0xc76c51a3),
    UINT32_C(0xd192e819), UINT32_C(0xd6990624), UINT32_C(0xf40e3585), UINT32_C(0x106aa070),
    UINT32_C(0x19a4c116), UINT32_C(0x1e376c08), UINT32_C(0x2748774c), UINT32_C(0x34b0bcb5),
    UINT32_C(0x391c0cb3), UINT32_C(0x4ed8aa4a), UINT32_C(0x5b9cca4f), UINT32_C(0x682e6ff3),
    UINT32_C(0x748f82ee), UINT32_C(0x78a5636f), UINT32_C(0x84c87814), UINT32_C(0x8cc70208),
    UINT32_C(0x90befffa), UINT32_C(0xa4506ceb), UINT32_C(0xbef9a3f7), UINT32_C(0xc67178f2)
};

static uint32_t rotate_right(uint32_t value, unsigned amount) {
    return (value >> amount) | (value << (32u - amount));
}

static uint32_t read_u32_be(const unsigned char *bytes) {
    return ((uint32_t)bytes[0] << 24u) |
           ((uint32_t)bytes[1] << 16u) |
           ((uint32_t)bytes[2] << 8u) |
           (uint32_t)bytes[3];
}

static void write_u32_be(unsigned char *bytes, uint32_t value) {
    bytes[0] = (unsigned char)(value >> 24u);
    bytes[1] = (unsigned char)(value >> 16u);
    bytes[2] = (unsigned char)(value >> 8u);
    bytes[3] = (unsigned char)value;
}

static void sha256_transform(ReaperSha256 *context, const unsigned char *block) {
    uint32_t words[64];
    uint32_t a, b, c, d, e, f, g, h;
    size_t index;
    for (index = 0u; index < 16u; ++index)
        words[index] = read_u32_be(block + index * 4u);
    for (index = 16u; index < 64u; ++index) {
        const uint32_t x = words[index - 15u];
        const uint32_t y = words[index - 2u];
        const uint32_t s0 = rotate_right(x, 7u) ^ rotate_right(x, 18u) ^ (x >> 3u);
        const uint32_t s1 = rotate_right(y, 17u) ^ rotate_right(y, 19u) ^ (y >> 10u);
        words[index] = words[index - 16u] + s0 + words[index - 7u] + s1;
    }
    a = context->state[0]; b = context->state[1];
    c = context->state[2]; d = context->state[3];
    e = context->state[4]; f = context->state[5];
    g = context->state[6]; h = context->state[7];
    for (index = 0u; index < 64u; ++index) {
        const uint32_t sum1 = rotate_right(e, 6u) ^ rotate_right(e, 11u) ^ rotate_right(e, 25u);
        const uint32_t choose = (e & f) ^ ((~e) & g);
        const uint32_t temp1 = h + sum1 + choose + SHA256_K[index] + words[index];
        const uint32_t sum0 = rotate_right(a, 2u) ^ rotate_right(a, 13u) ^ rotate_right(a, 22u);
        const uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t temp2 = sum0 + majority;
        h = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
    }
    context->state[0] += a; context->state[1] += b;
    context->state[2] += c; context->state[3] += d;
    context->state[4] += e; context->state[5] += f;
    context->state[6] += g; context->state[7] += h;
}

static void sha256_init(ReaperSha256 *context) {
    static const uint32_t initial[8] = {
        UINT32_C(0x6a09e667), UINT32_C(0xbb67ae85), UINT32_C(0x3c6ef372),
        UINT32_C(0xa54ff53a), UINT32_C(0x510e527f), UINT32_C(0x9b05688c),
        UINT32_C(0x1f83d9ab), UINT32_C(0x5be0cd19)
    };
    memcpy(context->state, initial, sizeof initial);
    context->bit_count = 0u;
    context->block_length = 0u;
}

static void sha256_update(ReaperSha256 *context, const unsigned char *data, size_t size) {
    size_t offset = 0u;
    while (offset < size) {
        const size_t remaining = REAPER_HOST_SHA256_BLOCK - context->block_length;
        const size_t amount = size - offset < remaining ? size - offset : remaining;
        memcpy(context->block + context->block_length, data + offset, amount);
        context->block_length += amount;
        offset += amount;
        context->bit_count += (uint64_t)amount * UINT64_C(8);
        if (context->block_length == REAPER_HOST_SHA256_BLOCK) {
            sha256_transform(context, context->block);
            context->block_length = 0u;
        }
    }
}

static void sha256_final(ReaperSha256 *context, unsigned char digest[32]) {
    size_t index;
    context->block[context->block_length++] = 0x80u;
    if (context->block_length > 56u) {
        memset(context->block + context->block_length, 0,
               REAPER_HOST_SHA256_BLOCK - context->block_length);
        sha256_transform(context, context->block);
        context->block_length = 0u;
    }
    memset(context->block + context->block_length, 0, 56u - context->block_length);
    for (index = 0u; index < 8u; ++index)
        context->block[63u - index] = (unsigned char)(context->bit_count >> (index * 8u));
    sha256_transform(context, context->block);
    for (index = 0u; index < 8u; ++index)
        write_u32_be(digest + index * 4u, context->state[index]);
}

static void digest_to_hex(const unsigned char digest[32], char output[65]) {
    static const char digits[] = "0123456789abcdef";
    size_t index;
    for (index = 0u; index < 32u; ++index) {
        output[index * 2u] = digits[digest[index] >> 4u];
        output[index * 2u + 1u] = digits[digest[index] & 0x0fu];
    }
    output[64] = '\0';
}

ReaperHostStatus reaper_host_sha256_bytes(
    const void *data, size_t data_size, char output_hex[65],
    ReaperHostError *error
) {
    ReaperSha256 context;
    unsigned char digest[32];
    if ((data_size > 0u && data == NULL) || output_hex == NULL) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "SHA-256 data and output are required");
    }
    sha256_init(&context);
    if (data_size > 0u) sha256_update(&context, (const unsigned char *)data, data_size);
    sha256_final(&context, digest);
    digest_to_hex(digest, output_hex);
    host_clear_error(error);
    return REAPER_HOST_OK;
}

ReaperHostStatus reaper_host_sha256_file(
    const char *path, char output_hex[65], ReaperHostError *error
) {
    ReaperHostFileInfo info;
    FILE *stream;
    ReaperSha256 context;
    unsigned char buffer[65536];
    unsigned char digest[32];
    if (!bounded_path(path) || output_hex == NULL) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "SHA-256 path and output are required");
    }
    if (reaper_host_path_info(path, &info, error) != REAPER_HOST_OK)
        return error != NULL ? error->code : REAPER_HOST_IO_ERROR;
    if (!info.exists) return host_fail(error, REAPER_HOST_NOT_FOUND, 0, "hash input does not exist");
    if (info.is_symlink) return host_fail(error, REAPER_HOST_PERMISSION_DENIED, 0, "symbolic-link input is not accepted");
    if (!info.is_regular_file) return host_fail(error, REAPER_HOST_NOT_REGULAR_FILE, 0, "hash input must be a regular file");
    stream = fopen(path, "rb");
    if (stream == NULL) return host_fail(error, REAPER_HOST_IO_ERROR, errno, "cannot open file for hashing");
    sha256_init(&context);
    for (;;) {
        const size_t count = fread(buffer, 1u, sizeof buffer, stream);
        if (count > 0u) sha256_update(&context, buffer, count);
        if (count < sizeof buffer) {
            if (ferror(stream)) {
                const int code = errno;
                (void)fclose(stream);
                return host_fail(error, REAPER_HOST_IO_ERROR, code, "file hashing read failed");
            }
            break;
        }
    }
    (void)fclose(stream);
    sha256_final(&context, digest);
    digest_to_hex(digest, output_hex);
    host_clear_error(error);
    return REAPER_HOST_OK;
}

static uint16_t read_u16_le(const unsigned char *bytes) {
    return (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8u));
}

static uint32_t read_u32_le(const unsigned char *bytes) {
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8u) |
           ((uint32_t)bytes[2] << 16u) |
           ((uint32_t)bytes[3] << 24u);
}

static uint16_t read_u16_order(const unsigned char *bytes, int little_endian) {
    if (little_endian) return read_u16_le(bytes);
    return (uint16_t)(((uint16_t)bytes[0] << 8u) | (uint16_t)bytes[1]);
}

static ReaperHostArchitecture pe_architecture(uint16_t machine) {
    switch (machine) {
    case 0x014cu: return REAPER_HOST_ARCH_X86;
    case 0x8664u: return REAPER_HOST_ARCH_X86_64;
    case 0x01c0u: return REAPER_HOST_ARCH_ARM;
    case 0x01c4u: return REAPER_HOST_ARCH_ARMV7;
    case 0xaa64u: return REAPER_HOST_ARCH_AARCH64;
    default: return REAPER_HOST_ARCH_UNKNOWN;
    }
}

static ReaperHostArchitecture elf_architecture(uint16_t machine, unsigned elf_class) {
    switch (machine) {
    case 3u: return REAPER_HOST_ARCH_X86;
    case 62u: return REAPER_HOST_ARCH_X86_64;
    case 40u: return REAPER_HOST_ARCH_ARM;
    case 183u: return REAPER_HOST_ARCH_AARCH64;
    case 8u: return REAPER_HOST_ARCH_MIPS;
    case 20u: return REAPER_HOST_ARCH_PPC;
    case 21u: return REAPER_HOST_ARCH_PPC64;
    case 243u: return elf_class == 1u ? REAPER_HOST_ARCH_RISCV32 : REAPER_HOST_ARCH_RISCV64;
    default: return REAPER_HOST_ARCH_UNKNOWN;
    }
}

ReaperHostStatus reaper_host_inspect_executable(
    const char *path, ReaperHostBinaryInfo *info, ReaperHostError *error
) {
    ReaperHostFileInfo file_info;
    unsigned char header[64];
    size_t count = 0u;
    if (!bounded_path(path) || info == NULL) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "executable path and output are required");
    }
    memset(info, 0, sizeof *info);
    if (reaper_host_path_info(path, &file_info, error) != REAPER_HOST_OK)
        return error != NULL ? error->code : REAPER_HOST_IO_ERROR;
    if (!file_info.exists) return host_fail(error, REAPER_HOST_NOT_FOUND, 0, "executable does not exist");
    if (file_info.is_symlink) return host_fail(error, REAPER_HOST_PERMISSION_DENIED, 0, "symbolic-link executables are not accepted");
    if (!file_info.is_regular_file || file_info.size_bytes == 0u ||
        file_info.size_bytes > REAPER_HOST_MAX_EXECUTABLE_BYTES)
        return host_fail(error, REAPER_HOST_NOT_REGULAR_FILE, 0,
                         "executable must be a non-empty regular file no larger than 8 GiB");
    if (reaper_host_read_bytes(path, 0u, sizeof header, header, sizeof header,
                               &count, error) != REAPER_HOST_OK)
        return error != NULL ? error->code : REAPER_HOST_IO_ERROR;
    if (count < 20u) return host_fail(error, REAPER_HOST_IO_ERROR, 0, "executable header is truncated");

    if (header[0] == 'M' && header[1] == 'Z') {
        unsigned char pe_header[26];
        size_t pe_count = 0u;
        uint32_t pe_offset;
        uint16_t machine;
        uint16_t optional_magic;
        if (count < 64u) return host_fail(error, REAPER_HOST_IO_ERROR, 0, "DOS executable header is truncated");
        pe_offset = read_u32_le(header + 0x3cu);
        if (pe_offset < 64u || pe_offset > REAPER_HOST_MAX_PE_OFFSET ||
            (uint64_t)pe_offset + sizeof pe_header > file_info.size_bytes)
            return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0, "PE header offset is outside the accepted range");
        if (reaper_host_read_bytes(path, pe_offset, sizeof pe_header, pe_header,
                                   sizeof pe_header, &pe_count, error) != REAPER_HOST_OK)
            return error != NULL ? error->code : REAPER_HOST_IO_ERROR;
        if (pe_count != sizeof pe_header || pe_header[0] != 'P' ||
            pe_header[1] != 'E' || pe_header[2] != 0u || pe_header[3] != 0u)
            return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0, "valid PE signature was not found");
        machine = read_u16_le(pe_header + 4u);
        optional_magic = read_u16_le(pe_header + 24u);
        if (optional_magic != 0x010bu && optional_magic != 0x020bu)
            return host_fail(error, REAPER_HOST_UNSUPPORTED, 0, "unsupported PE optional-header format");
        info->architecture = pe_architecture(machine);
        if (info->architecture == REAPER_HOST_ARCH_UNKNOWN)
            return host_fail(error, REAPER_HOST_UNSUPPORTED, (int)machine, "unsupported PE machine architecture");
        info->format = optional_magic == 0x010bu
            ? REAPER_HOST_FORMAT_PE32 : REAPER_HOST_FORMAT_PE32_PLUS;
        info->machine = machine;
    } else if (header[0] == 0x7fu && header[1] == 'E' &&
               header[2] == 'L' && header[3] == 'F') {
        unsigned elf_class, data_encoding;
        uint16_t elf_type, machine;
        int little_endian;
        if (count < sizeof header) return host_fail(error, REAPER_HOST_IO_ERROR, 0, "ELF header is truncated");
        elf_class = header[4];
        data_encoding = header[5];
        if ((elf_class != 1u && elf_class != 2u) ||
            (data_encoding != 1u && data_encoding != 2u))
            return host_fail(error, REAPER_HOST_UNSUPPORTED, 0, "unsupported ELF class or byte order");
        little_endian = data_encoding == 1u;
        elf_type = read_u16_order(header + 16u, little_endian);
        machine = read_u16_order(header + 18u, little_endian);
        if (elf_type != 2u && elf_type != 3u)
            return host_fail(error, REAPER_HOST_UNSUPPORTED, (int)elf_type,
                             "ELF is not an executable or shared-object entry point");
        info->architecture = elf_architecture(machine, elf_class);
        if (info->architecture == REAPER_HOST_ARCH_UNKNOWN)
            return host_fail(error, REAPER_HOST_UNSUPPORTED, (int)machine,
                             "unsupported ELF machine architecture");
        info->format = elf_class == 1u ? REAPER_HOST_FORMAT_ELF32 : REAPER_HOST_FORMAT_ELF64;
        info->machine = machine;
    } else {
        return host_fail(error, REAPER_HOST_UNSUPPORTED, 0,
                         "file is neither a supported PE nor ELF executable");
    }

    info->file_size_bytes = file_info.size_bytes;
    info->executable = file_info.executable;
    if (reaper_host_sha256_file(path, info->sha256, error) != REAPER_HOST_OK)
        return error != NULL ? error->code : REAPER_HOST_IO_ERROR;
    host_clear_error(error);
    return REAPER_HOST_OK;
}

static int safe_program_name(const char *name) {
    const unsigned char *cursor = (const unsigned char *)name;
    if (name == NULL || name[0] == '\0') return 0;
    if (strlen(name) > 256u) return 0;
    for (; *cursor != '\0'; ++cursor) {
        if (*cursor < 0x20u || *cursor == 0x7fu) return 0;
#ifndef _WIN32
        if (*cursor == '/') return 0;
#else
        if (*cursor == '/' || *cursor == '\\') return 0;
#endif
    }
    return 1;
}

ReaperHostStatus reaper_host_find_program(
    const char *name, char *output_path, size_t output_capacity,
    ReaperHostError *error
) {
    const char *path_value;
    char *path_copy;
    char *cursor;
    if (!safe_program_name(name) || output_path == NULL || output_capacity == 0u) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "find_program expects a bare executable name and output buffer");
    }
    output_path[0] = '\0';
    path_value = getenv("PATH");
    if (path_value == NULL) path_value = "";
    if (strlen(path_value) > 1024u * 1024u)
        return host_fail(error, REAPER_HOST_LIMIT_EXCEEDED, 0, "PATH environment is too large");
    path_copy = (char *)malloc(strlen(path_value) + 1u);
    if (path_copy == NULL) return host_fail(error, REAPER_HOST_IO_ERROR, ENOMEM, "out of memory copying PATH");
    (void)strcpy(path_copy, path_value);
    cursor = path_copy;
    while (cursor != NULL) {
        char *next = strchr(cursor,
#ifdef _WIN32
                            ';'
#else
                            ':'
#endif
        );
        char candidate[REAPER_HOST_PATH_MAX];
        const char *folder = cursor;
        size_t folder_length;
        int written = -1;
        if (next != NULL) {
            *next = '\0';
            cursor = next + 1;
        } else {
            cursor = NULL;
        }
        if (*folder == '\0') folder = ".";
        folder_length = strlen(folder);
#ifdef _WIN32
        {
            static const char *const extensions[] = {".COM", ".EXE", ".BAT", ".CMD", ""};
            size_t index;
            for (index = 0u; index < sizeof extensions / sizeof extensions[0]; ++index) {
                const size_t name_length = strlen(name);
                const size_t extension_length = extensions[index][0] == '\0' ? 0u : strlen(extensions[index]);
                if (folder_length + name_length + extension_length + 2u > sizeof candidate) continue;
                written = snprintf(candidate, sizeof candidate, "%s\\%s%s",
                                    folder, name, extensions[index]);
                if (written > 0 && (size_t)written < sizeof candidate &&
                    GetFileAttributesA(candidate) != INVALID_FILE_ATTRIBUTES) {
                    if ((size_t)written + 1u > output_capacity) {
                        free(path_copy);
                        return host_fail(error, REAPER_HOST_LIMIT_EXCEEDED, 0, "program path output buffer is too small");
                    }
                    (void)memcpy(output_path, candidate, (size_t)written + 1u);
                    free(path_copy);
                    host_clear_error(error);
                    return REAPER_HOST_OK;
                }
            }
        }
#else
        if (folder_length + strlen(name) + 2u > sizeof candidate) continue;
        written = snprintf(candidate, sizeof candidate, "%s/%s", folder, name);
        if (written > 0 && (size_t)written < sizeof candidate && access(candidate, X_OK) == 0) {
            struct stat metadata;
            if (stat(candidate, &metadata) == 0 && S_ISREG(metadata.st_mode)) {
                if ((size_t)written + 1u > output_capacity) {
                    free(path_copy);
                    return host_fail(error, REAPER_HOST_LIMIT_EXCEEDED, 0, "program path output buffer is too small");
                }
                (void)memcpy(output_path, candidate, (size_t)written + 1u);
                free(path_copy);
                host_clear_error(error);
                return REAPER_HOST_OK;
            }
        }
#endif
    }
    free(path_copy);
    return host_fail(error, REAPER_HOST_NOT_FOUND, 0, "program was not found on PATH");
}

#ifdef _WIN32
static wchar_t *utf8_to_wide(const char *value) {
    int required;
    wchar_t *output;
    if (value == NULL) return NULL;
    required = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value, -1, NULL, 0);
    if (required <= 0) return NULL;
    output = (wchar_t *)malloc((size_t)required * sizeof *output);
    if (output == NULL) return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value, -1, output, required) != required) {
        free(output);
        return NULL;
    }
    return output;
}

static int append_windows_argument(wchar_t *buffer, size_t capacity,
                                   size_t *length, const wchar_t *argument) {
    size_t slashes = 0u;
    const wchar_t *cursor = argument;
    if (*length + 1u >= capacity) return 0;
    if (*length > 0u) buffer[(*length)++] = L' ';
    buffer[(*length)++] = L'"';
    while (*cursor != L'\0') {
        if (*cursor == L'\\') {
            ++slashes;
            ++cursor;
            continue;
        }
        if (*cursor == L'"') {
            size_t index;
            for (index = 0u; index < slashes * 2u + 1u; ++index) {
                if (*length + 1u >= capacity) return 0;
                buffer[(*length)++] = L'\\';
            }
            if (*length + 1u >= capacity) return 0;
            buffer[(*length)++] = L'"';
            slashes = 0u;
            ++cursor;
            continue;
        }
        {
            size_t index;
            for (index = 0u; index < slashes; ++index) {
                if (*length + 1u >= capacity) return 0;
                buffer[(*length)++] = L'\\';
            }
        }
        slashes = 0u;
        if (*length + 1u >= capacity) return 0;
        buffer[(*length)++] = *cursor++;
    }
    {
        size_t index;
        for (index = 0u; index < slashes * 2u; ++index) {
            if (*length + 1u >= capacity) return 0;
            buffer[(*length)++] = L'\\';
        }
    }
    if (*length + 2u >= capacity) return 0;
    buffer[(*length)++] = L'"';
    buffer[*length] = L'\0';
    return 1;
}
#endif

ReaperHostStatus reaper_host_process_spawn(
    const char *const *argv, size_t argc, const char *working_directory,
    ReaperHostProcess *process, ReaperHostError *error
) {
    size_t index, total_bytes = 0u;
    if (argv == NULL || argc == 0u || argc > REAPER_HOST_PROCESS_ARG_MAX ||
        process == NULL) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "process argv must contain 1..128 entries");
    }
    for (index = 0u; index < argc; ++index) {
        if (argv[index] == NULL) {
            return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                             "process argv entries must be NUL-terminated text");
        }
        if (strlen(argv[index]) + 1u > REAPER_HOST_PROCESS_TEXT_MAX - total_bytes) {
            return host_fail(error, REAPER_HOST_LIMIT_EXCEEDED, 0,
                             "process argv exceeds 64 KiB");
        }
        total_bytes += strlen(argv[index]) + 1u;
        if (total_bytes > REAPER_HOST_PROCESS_TEXT_MAX) {
            return host_fail(error, REAPER_HOST_LIMIT_EXCEEDED, 0,
                             "process argv exceeds 64 KiB");
        }
    }
    if (working_directory != NULL && !bounded_path(working_directory)) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "working directory is not a valid bounded path");
    }
    memset(process, 0, sizeof *process);
    process->exit_code = -1;
#ifdef _WIN32
    {
        wchar_t *wide_argv[REAPER_HOST_PROCESS_ARG_MAX] = {0};
        wchar_t *wide_cwd = NULL;
        wchar_t *command_line = NULL;
        size_t command_capacity = REAPER_HOST_PROCESS_TEXT_MAX;
        size_t command_length = 0u;
        STARTUPINFOW startup;
        PROCESS_INFORMATION information;
        BOOL created;
        for (index = 0u; index < argc; ++index) {
            wide_argv[index] = utf8_to_wide(argv[index]);
            if (wide_argv[index] == NULL) goto windows_spawn_invalid;
        }
        if (working_directory != NULL) {
            wide_cwd = utf8_to_wide(working_directory);
            if (wide_cwd == NULL) goto windows_spawn_invalid;
        }
        command_line = (wchar_t *)calloc(command_capacity, sizeof *command_line);
        if (command_line == NULL) goto windows_spawn_invalid;
        for (index = 0u; index < argc; ++index) {
            if (!append_windows_argument(command_line, command_capacity,
                                         &command_length, wide_argv[index]))
                goto windows_spawn_invalid;
        }
        memset(&startup, 0, sizeof startup);
        memset(&information, 0, sizeof information);
        startup.cb = (DWORD)sizeof startup;
        created = CreateProcessW(NULL, command_line, NULL, NULL, FALSE,
                                 CREATE_NEW_PROCESS_GROUP, NULL, wide_cwd,
                                 &startup, &information);
        if (created == 0) {
            const DWORD code = GetLastError();
            for (index = 0u; index < argc; ++index) free(wide_argv[index]);
            free(wide_cwd);
            free(command_line);
            return host_fail(error, REAPER_HOST_PROCESS_ERROR, (int)code,
                             "CreateProcessW could not start the requested executable");
        }
        (void)CloseHandle(information.hThread);
        process->native_handle = (uintptr_t)information.hProcess;
        process->process_id = (uint64_t)information.dwProcessId;
        process->running = 1;
        for (index = 0u; index < argc; ++index) free(wide_argv[index]);
        free(wide_cwd);
        free(command_line);
        host_clear_error(error);
        return REAPER_HOST_OK;

windows_spawn_invalid:
        for (index = 0u; index < argc; ++index) free(wide_argv[index]);
        free(wide_cwd);
        free(command_line);
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, (int)GetLastError(),
                         "process arguments could not be converted to UTF-16");
    }
#else
    {
        int exec_pipe[2];
        pid_t child;
        int child_error = 0;
        ssize_t received;
        if (pipe(exec_pipe) != 0)
            return host_fail(error, REAPER_HOST_PROCESS_ERROR, errno,
                             "cannot create child-exec status pipe");
        if (fcntl(exec_pipe[1], F_SETFD, FD_CLOEXEC) != 0) {
            const int code = errno;
            (void)close(exec_pipe[0]);
            (void)close(exec_pipe[1]);
            return host_fail(error, REAPER_HOST_PROCESS_ERROR, code,
                             "cannot mark child-exec status pipe close-on-exec");
        }
        child = fork();
        if (child < 0) {
            const int code = errno;
            (void)close(exec_pipe[0]);
            (void)close(exec_pipe[1]);
            return host_fail(error, REAPER_HOST_PROCESS_ERROR, code,
                             "fork could not create the child process");
        }
        if (child == 0) {
            (void)close(exec_pipe[0]);
            if (working_directory != NULL && chdir(working_directory) != 0) {
                child_error = errno;
                (void)write(exec_pipe[1], &child_error, sizeof child_error);
                _exit(127);
            }
            execvp(argv[0], (char *const *)argv);
            child_error = errno;
            (void)write(exec_pipe[1], &child_error, sizeof child_error);
            _exit(127);
        }
        (void)close(exec_pipe[1]);
        do {
            received = read(exec_pipe[0], &child_error, sizeof child_error);
        } while (received < 0 && errno == EINTR);
        (void)close(exec_pipe[0]);
        if (received > 0) {
            int ignored_status;
            while (waitpid(child, &ignored_status, 0) < 0 && errno == EINTR) { }
            return host_fail(error, REAPER_HOST_PROCESS_ERROR, child_error,
                             "execvp could not start the requested executable");
        }
        if (received < 0) {
            const int code = errno;
            int ignored_status;
            (void)kill(child, SIGTERM);
            while (waitpid(child, &ignored_status, 0) < 0 && errno == EINTR) { }
            return host_fail(error, REAPER_HOST_PROCESS_ERROR, code,
                             "could not read child-exec status");
        }
        process->process_id = (uint64_t)child;
        process->running = 1;
        host_clear_error(error);
        return REAPER_HOST_OK;
    }
#endif
}

ReaperHostStatus reaper_host_process_poll(
    ReaperHostProcess *process, ReaperHostError *error
) {
    if (process == NULL || process->process_id == 0u) {
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "a live Reaper process handle is required");
    }
    if (!process->running) {
        host_clear_error(error);
        return REAPER_HOST_OK;
    }
#ifdef _WIN32
    {
        DWORD code = STILL_ACTIVE;
        HANDLE handle = (HANDLE)process->native_handle;
        if (handle == NULL || GetExitCodeProcess(handle, &code) == 0)
            return host_fail(error, REAPER_HOST_PROCESS_ERROR, (int)GetLastError(),
                             "cannot query child-process status");
        if (code == STILL_ACTIVE) {
            host_clear_error(error);
            return REAPER_HOST_PROCESS_RUNNING;
        }
        process->running = 0;
        process->exit_code = (int)code;
        host_clear_error(error);
        return REAPER_HOST_OK;
    }
#else
    {
        int status = 0;
        pid_t result;
        do {
            result = waitpid((pid_t)process->process_id, &status, WNOHANG);
        } while (result < 0 && errno == EINTR);
        if (result == 0) {
            host_clear_error(error);
            return REAPER_HOST_PROCESS_RUNNING;
        }
        if (result < 0) {
            return host_fail(error, REAPER_HOST_PROCESS_ERROR, errno,
                             "waitpid could not query the child process");
        }
        process->running = 0;
        if (WIFEXITED(status)) process->exit_code = WEXITSTATUS(status);
        else if (WIFSIGNALED(status)) process->exit_code = 128 + WTERMSIG(status);
        else process->exit_code = -1;
        host_clear_error(error);
        return REAPER_HOST_OK;
    }
#endif
}

ReaperHostStatus reaper_host_process_wait(
    ReaperHostProcess *process, uint32_t timeout_ms,
    ReaperHostError *error
) {
#ifdef _WIN32
    DWORD wait_result;
    DWORD code = STILL_ACTIVE;
    HANDLE handle;
    if (process == NULL || process->process_id == 0u)
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "a live Reaper process handle is required");
    if (!process->running) {
        host_clear_error(error);
        return REAPER_HOST_OK;
    }
    handle = (HANDLE)process->native_handle;
    wait_result = WaitForSingleObject(handle, (DWORD)timeout_ms);
    if (wait_result == WAIT_TIMEOUT) {
        host_clear_error(error);
        return REAPER_HOST_PROCESS_RUNNING;
    }
    if (wait_result != WAIT_OBJECT_0 || GetExitCodeProcess(handle, &code) == 0)
        return host_fail(error, REAPER_HOST_PROCESS_ERROR, (int)GetLastError(),
                         "waiting for child process failed");
    process->running = 0;
    process->exit_code = (int)code;
    host_clear_error(error);
    return REAPER_HOST_OK;
#else
    const struct timespec pause_time = {0, 10 * 1000 * 1000};
    uint32_t elapsed = 0u;
    if (process == NULL || process->process_id == 0u)
        return host_fail(error, REAPER_HOST_INVALID_ARGUMENT, 0,
                         "a live Reaper process handle is required");
    for (;;) {
        ReaperHostStatus status = reaper_host_process_poll(process, error);
        if (status != REAPER_HOST_PROCESS_RUNNING) return status;
        if (timeout_ms == 0u || elapsed >= timeout_ms) {
            host_clear_error(error);
            return REAPER_HOST_PROCESS_RUNNING;
        }
        (void)nanosleep(&pause_time, NULL);
        elapsed = timeout_ms - elapsed < 10u ? timeout_ms : elapsed + 10u;
    }
#endif
}

void reaper_host_process_close(ReaperHostProcess *process) {
    if (process == NULL) return;
#ifdef _WIN32
    if (process->native_handle != 0u)
        (void)CloseHandle((HANDLE)process->native_handle);
#endif
    memset(process, 0, sizeof *process);
    process->exit_code = -1;
}
