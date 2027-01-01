#define _XOPEN_SOURCE 700
#define _POSIX_C_SOURCE 200809L

#include "vhs_language_host.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <userenv.h>
#include <aclapi.h>
#include <wchar.h>
#else
#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#define VLF_KNOWN_CAPABILITIES (PL_VLF_CAP_PROCESS_SPAWN | PL_VLF_CAP_PROCESS_CANCEL | \
                                PL_VLF_CAP_WORKSPACE_READ | PL_VLF_CAP_WORKSPACE_WRITE | \
                                PL_VLF_CAP_CHILD_PROCESS_SPAWN)
#define VLF_KNOWN_EFFECTS (PL_VLF_EFFECT_FILE_READ | PL_VLF_EFFECT_FILE_WRITE | \
                           PL_VLF_EFFECT_PROCESS | PL_VLF_EFFECT_NETWORK | \
                           PL_VLF_EFFECT_CLOCK | PL_VLF_EFFECT_DEVICE | PL_VLF_EFFECT_UNSAFE)

static size_t bounded_length(const char *value, size_t capacity) {
    size_t length = 0u;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int text_present(const char *value, size_t capacity) {
    return value != NULL && capacity != 0u &&
           value[0] != '\0' && bounded_length(value, capacity) < capacity;
}

static void copy_text(char *destination, size_t capacity, const char *source) {
    size_t length;
    if (destination == NULL || capacity == 0u) return;
    destination[0] = '\0';
    if (source == NULL) return;
    length = strlen(source);
    if (length >= capacity) length = capacity - 1u;
    memcpy(destination, source, length);
    destination[length] = '\0';
}

static int identifier_valid(const char *value, size_t capacity) {
    size_t i;
    if (!text_present(value, capacity)) return 0;
    for (i = 0u; value[i] != '\0'; ++i) {
        const unsigned char c = (unsigned char)value[i];
        if (!(isalnum(c) || c == '.' || c == '_' || c == '-')) return 0;
    }
    return 1;
}

static int digest_valid(const char *value) {
    size_t i;
    if (!text_present(value, PL_VLF_DIGEST_CAP) || strlen(value) != 64u) return 0;
    for (i = 0u; i < 64u; ++i) {
        const unsigned char c = (unsigned char)value[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return 0;
    }
    return 1;
}

static int absolute_path_valid(const char *path) {
    size_t i;
    if (!text_present(path, PL_VLF_PATH_CAP)) return 0;
#if defined(_WIN32)
    if (bounded_length(path, PL_VLF_PATH_CAP) < 3u) return 0;
    if (!((isalpha((unsigned char)path[0]) && path[1] == ':' &&
           (path[2] == '\\' || path[2] == '/')) ||
          (path[0] == '\\' && path[1] == '\\'))) return 0;
#else
    if (path[0] != '/') return 0;
#endif
    for (i = 0u; path[i] != '\0'; ++i) {
        if (path[i] == '.' && (i == 0u || path[i - 1u] == '/' || path[i - 1u] == '\\')) {
            if (path[i + 1u] == '.' &&
                (path[i + 2u] == '\0' || path[i + 2u] == '/' || path[i + 2u] == '\\'))
                return 0;
        }
    }
    return 1;
}


typedef struct {
    uint32_t state[8];
    uint64_t bit_count;
    unsigned char block[64];
    size_t block_length;
} pl_vlf_sha256;

static const uint32_t PL_VLF_SHA256_K[64] = {
    0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,
    0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
    0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,
    0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
    0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,
    0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
    0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,
    0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
    0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,
    0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
    0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,
    0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
    0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,
    0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
    0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,
    0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
};

static uint32_t pl_vlf_rotr32(uint32_t value, unsigned amount) {
    return (value >> amount) | (value << (32u - amount));
}

static void pl_vlf_sha256_transform(pl_vlf_sha256 *context,
                                    const unsigned char block[64]) {
    uint32_t words[64];
    uint32_t a,b,c,d,e,f,g,h;
    size_t index;
    for (index = 0u; index < 16u; ++index) {
        const size_t offset = index * 4u;
        words[index] = ((uint32_t)block[offset] << 24u) |
                       ((uint32_t)block[offset + 1u] << 16u) |
                       ((uint32_t)block[offset + 2u] << 8u) |
                       (uint32_t)block[offset + 3u];
    }
    for (index = 16u; index < 64u; ++index) {
        const uint32_t x = words[index - 15u];
        const uint32_t y = words[index - 2u];
        const uint32_t sigma0 = pl_vlf_rotr32(x, 7u) ^ pl_vlf_rotr32(x, 18u) ^ (x >> 3u);
        const uint32_t sigma1 = pl_vlf_rotr32(y, 17u) ^ pl_vlf_rotr32(y, 19u) ^ (y >> 10u);
        words[index] = words[index - 16u] + sigma0 + words[index - 7u] + sigma1;
    }
    a=context->state[0]; b=context->state[1]; c=context->state[2]; d=context->state[3];
    e=context->state[4]; f=context->state[5]; g=context->state[6]; h=context->state[7];
    for (index = 0u; index < 64u; ++index) {
        const uint32_t sum1 = pl_vlf_rotr32(e, 6u) ^ pl_vlf_rotr32(e, 11u) ^ pl_vlf_rotr32(e, 25u);
        const uint32_t choose = (e & f) ^ (~e & g);
        const uint32_t temp1 = h + sum1 + choose + PL_VLF_SHA256_K[index] + words[index];
        const uint32_t sum0 = pl_vlf_rotr32(a, 2u) ^ pl_vlf_rotr32(a, 13u) ^ pl_vlf_rotr32(a, 22u);
        const uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t temp2 = sum0 + majority;
        h=g; g=f; f=e; e=d+temp1; d=c; c=b; b=a; a=temp1+temp2;
    }
    context->state[0]+=a; context->state[1]+=b; context->state[2]+=c; context->state[3]+=d;
    context->state[4]+=e; context->state[5]+=f; context->state[6]+=g; context->state[7]+=h;
}

static void pl_vlf_sha256_init(pl_vlf_sha256 *context) {
    static const uint32_t initial[8] = {
        0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,
        0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u
    };
    memcpy(context->state, initial, sizeof(initial));
    context->bit_count = 0u;
    context->block_length = 0u;
}

static void pl_vlf_sha256_update(pl_vlf_sha256 *context,
                                 const unsigned char *bytes, size_t length) {
    size_t index = 0u;
    while (index < length) {
        const size_t available = 64u - context->block_length;
        const size_t remaining = length - index;
        const size_t amount = remaining < available ? remaining : available;
        memcpy(context->block + context->block_length, bytes + index, amount);
        context->block_length += amount;
        index += amount;
        if (context->block_length == 64u) {
            pl_vlf_sha256_transform(context, context->block);
            context->bit_count += UINT64_C(512);
            context->block_length = 0u;
        }
    }
}

static void pl_vlf_sha256_final(pl_vlf_sha256 *context,
                                unsigned char digest[32]) {
    size_t index = context->block_length;
    context->block[index++] = 0x80u;
    if (index > 56u) {
        while (index < 64u) context->block[index++] = 0u;
        pl_vlf_sha256_transform(context, context->block);
        index = 0u;
    }
    while (index < 56u) context->block[index++] = 0u;
    context->bit_count += (uint64_t)context->block_length * UINT64_C(8);
    for (index = 0u; index < 8u; ++index) {
        context->block[63u - index] = (unsigned char)(context->bit_count >> (index * 8u));
    }
    pl_vlf_sha256_transform(context, context->block);
    for (index = 0u; index < 8u; ++index) {
        digest[index * 4u] = (unsigned char)(context->state[index] >> 24u);
        digest[index * 4u + 1u] = (unsigned char)(context->state[index] >> 16u);
        digest[index * 4u + 2u] = (unsigned char)(context->state[index] >> 8u);
        digest[index * 4u + 3u] = (unsigned char)context->state[index];
    }
}

static int pl_vlf_file_sha256(const char *absolute_path,
                              unsigned char digest[32]) {
    pl_vlf_sha256 context;
    unsigned char buffer[16384];
    uint64_t total_bytes = 0u;
    int success = 0;
    if (absolute_path == NULL || digest == NULL) return 0;
    pl_vlf_sha256_init(&context);
#if defined(_WIN32)
    {
        wchar_t wide_path[PL_VLF_PATH_CAP];
        int wide_length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                               absolute_path, -1, wide_path,
                                               (int)(sizeof(wide_path) / sizeof(wide_path[0])));
        HANDLE file;
        BY_HANDLE_FILE_INFORMATION information;
        if (wide_length <= 0) return 0;
        file = CreateFileW(wide_path, GENERIC_READ, FILE_SHARE_READ, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
                           NULL);
        if (file == INVALID_HANDLE_VALUE) return 0;
        if (!GetFileInformationByHandle(file, &information) ||
            (information.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0u ||
            information.nFileSizeHigh > 0u ||
            information.nFileSizeLow > UINT32_C(1073741824)) {
            CloseHandle(file);
            return 0;
        }
        for (;;) {
            DWORD read_count = 0u;
            if (!ReadFile(file, buffer, (DWORD)sizeof(buffer), &read_count, NULL)) {
                CloseHandle(file);
                return 0;
            }
            if (read_count == 0u) break;
            total_bytes += (uint64_t)read_count;
            if (total_bytes > UINT64_C(1073741824)) {
                CloseHandle(file);
                return 0;
            }
            pl_vlf_sha256_update(&context, buffer, (size_t)read_count);
        }
        CloseHandle(file);
        success = 1;
    }
#else
    {
        int file_descriptor = open(absolute_path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
        struct stat information;
        if (file_descriptor < 0) return 0;
        if (fstat(file_descriptor, &information) != 0 ||
            !S_ISREG(information.st_mode) ||
            information.st_size < 0 ||
            (uint64_t)information.st_size > UINT64_C(1073741824)) {
            close(file_descriptor);
            return 0;
        }
        for (;;) {
            ssize_t read_count = read(file_descriptor, buffer, sizeof(buffer));
            if (read_count < 0) {
                if (errno == EINTR) continue;
                close(file_descriptor);
                return 0;
            }
            if (read_count == 0) break;
            total_bytes += (uint64_t)read_count;
            if (total_bytes > UINT64_C(1073741824)) {
                close(file_descriptor);
                return 0;
            }
            pl_vlf_sha256_update(&context, buffer, (size_t)read_count);
        }
        close(file_descriptor);
        success = 1;
    }
#endif
    if (success) pl_vlf_sha256_final(&context, digest);
    return success;
}

static void pl_vlf_digest_to_hex(const unsigned char digest[32],
                                 char output[PL_VLF_DIGEST_CAP]) {
    static const char hex[] = "0123456789abcdef";
    size_t index;
    for (index = 0u; index < 32u; ++index) {
        output[index * 2u] = hex[digest[index] >> 4u];
        output[index * 2u + 1u] = hex[digest[index] & 0x0fu];
    }
    output[64] = '\0';
}

static int language_index(const pl_vlf_registry_v1 *registry, const char *id) {
    uint32_t i;
    for (i = 0u; i < registry->language_count; ++i)
        if (strcmp(registry->languages[i].id, id) == 0) return (int)i;
    return -1;
}

static int toolchain_index(const pl_vlf_registry_v1 *registry, const char *id) {
    uint32_t i;
    for (i = 0u; i < registry->toolchain_count; ++i)
        if (strcmp(registry->toolchains[i].id, id) == 0) return (int)i;
    return -1;
}

static int adapter_index(const pl_vlf_registry_v1 *registry, const char *id) {
    uint32_t i;
    for (i = 0u; i < registry->adapter_count; ++i)
        if (strcmp(registry->adapters[i].id, id) == 0) return (int)i;
    return -1;
}

void pl_vlf_registry_init(pl_vlf_registry_v1 *registry) {
    if (registry == NULL) return;
    memset(registry, 0, sizeof(*registry));
    registry->struct_size = (uint32_t)sizeof(*registry);
    registry->abi_version = PL_VLF_ABI_VERSION;
}

static int registry_valid(const pl_vlf_registry_v1 *registry) {
    return registry != NULL &&
           registry->abi_version == PL_VLF_ABI_VERSION &&
           registry->struct_size >= (uint32_t)sizeof(*registry) &&
           registry->language_count <= PL_VLF_MAX_LANGUAGES &&
           registry->toolchain_count <= PL_VLF_MAX_TOOLCHAINS &&
           registry->adapter_count <= PL_VLF_MAX_ADAPTERS;
}

pl_vlf_status pl_vlf_language_register(pl_vlf_registry_v1 *registry,
                                       const pl_vlf_language_v1 *language) {
    uint32_t i;
    if (!registry_valid(registry) || language == NULL) return PL_VLF_INVALID_ARGUMENT;
    if (language->abi_version != PL_VLF_ABI_VERSION ||
        language->struct_size < (uint32_t)sizeof(*language)) return PL_VLF_UNSUPPORTED_ABI;
    if (!identifier_valid(language->id, sizeof(language->id)) ||
        !text_present(language->display_name, sizeof(language->display_name)) ||
        language->extension_count == 0u ||
        language->extension_count > PL_VLF_MAX_EXTENSIONS ||
        language->max_source_bytes == 0u) return PL_VLF_INVALID_ARGUMENT;
    if (language_index(registry, language->id) >= 0) return PL_VLF_DUPLICATE;
    if (registry->language_count >= PL_VLF_MAX_LANGUAGES) return PL_VLF_LIMIT_EXCEEDED;
    for (i = 0u; i < language->extension_count; ++i) {
        const char *extension = language->extensions[i];
        if (!text_present(extension, sizeof(language->extensions[i])) ||
            extension[0] != '.' || extension[1] == '\0') return PL_VLF_INVALID_ARGUMENT;
    }
    registry->languages[registry->language_count++] = *language;
    return PL_VLF_OK;
}

static int pl_vlf_buffer_digest_matches(const unsigned char *bytes,
                                        size_t length,
                                        const char *expected_digest) {
    pl_vlf_sha256 context;
    unsigned char digest[32];
    char actual_hex[PL_VLF_DIGEST_CAP];
    if (bytes == NULL || expected_digest == NULL ||
        !digest_valid(expected_digest)) return 0;
    pl_vlf_sha256_init(&context);
    pl_vlf_sha256_update(&context, bytes, length);
    pl_vlf_sha256_final(&context, digest);
    pl_vlf_digest_to_hex(digest, actual_hex);
    return strcmp(actual_hex, expected_digest) == 0;
}

pl_vlf_status pl_vlf_toolchain_digest(const char *absolute_path,
                                      char out_digest[PL_VLF_DIGEST_CAP]) {
    unsigned char digest[32];
    if (!absolute_path_valid(absolute_path) || out_digest == NULL)
        return PL_VLF_INVALID_ARGUMENT;
    if (!pl_vlf_file_sha256(absolute_path, digest)) return PL_VLF_NOT_FOUND;
    pl_vlf_digest_to_hex(digest, out_digest);
    return PL_VLF_OK;
}

pl_vlf_status pl_vlf_toolchain_register(pl_vlf_registry_v1 *registry,
                                        const pl_vlf_toolchain_v1 *toolchain) {
    if (!registry_valid(registry) || toolchain == NULL) return PL_VLF_INVALID_ARGUMENT;
    if (toolchain->abi_version != PL_VLF_ABI_VERSION ||
        toolchain->struct_size < (uint32_t)sizeof(*toolchain)) return PL_VLF_UNSUPPORTED_ABI;
    if (!identifier_valid(toolchain->id, sizeof(toolchain->id)) ||
        !absolute_path_valid(toolchain->absolute_path) ||
        !text_present(toolchain->version, sizeof(toolchain->version)) ||
        !digest_valid(toolchain->executable_digest)) return PL_VLF_INVALID_ARGUMENT;
    if (toolchain_index(registry, toolchain->id) >= 0) return PL_VLF_DUPLICATE;
    if (registry->toolchain_count >= PL_VLF_MAX_TOOLCHAINS) return PL_VLF_LIMIT_EXCEEDED;
    if (toolchain->available != 1u) return PL_VLF_NOT_FOUND;
    {
        char actual_digest[PL_VLF_DIGEST_CAP];
        if (pl_vlf_toolchain_digest(toolchain->absolute_path, actual_digest) != PL_VLF_OK ||
            strcmp(actual_digest, toolchain->executable_digest) != 0) return PL_VLF_UNTRUSTED;
    }
    registry->toolchains[registry->toolchain_count++] = *toolchain;
    return PL_VLF_OK;
}

pl_vlf_status pl_vlf_adapter_install(
    pl_vlf_registry_v1 *registry,
    const pl_vlf_adapter_v1 *adapter,
    const unsigned char *canonical_manifest,
    size_t manifest_size,
    const unsigned char *signature,
    size_t signature_size,
    pl_vlf_signature_verifier_fn verify_signature,
    void *verifier_context
) {
    pl_vlf_adapter_v1 accepted;
    if (!registry_valid(registry) || adapter == NULL || canonical_manifest == NULL ||
        manifest_size == 0u || signature == NULL || signature_size == 0u ||
        verify_signature == NULL) return PL_VLF_INVALID_ARGUMENT;
    if (adapter->abi_version != PL_VLF_ABI_VERSION ||
        adapter->struct_size < (uint32_t)sizeof(*adapter)) return PL_VLF_UNSUPPORTED_ABI;
    if (!identifier_valid(adapter->id, sizeof(adapter->id)) ||
        !identifier_valid(adapter->language_id, sizeof(adapter->language_id)) ||
        !identifier_valid(adapter->toolchain_id, sizeof(adapter->toolchain_id)) ||
        !text_present(adapter->version, sizeof(adapter->version)) ||
        !digest_valid(adapter->manifest_digest) ||
        adapter->frontend_kind < PL_VLF_FRONTEND_COMPILER ||
        adapter->frontend_kind > PL_VLF_FRONTEND_DATA_ONLY ||
        (adapter->declared_effects & ~VLF_KNOWN_EFFECTS) != 0u ||
        (adapter->required_capabilities & ~VLF_KNOWN_CAPABILITIES) != 0u ||
        adapter->max_source_bytes == 0u || adapter->max_memory_bytes == 0u ||
        adapter->max_steps == 0u || adapter->max_wall_time_ms == 0u ||
        adapter->network_denied != 1u) return PL_VLF_INVALID_ARGUMENT;
    if (!pl_vlf_buffer_digest_matches(canonical_manifest, manifest_size,
                                      adapter->manifest_digest)) return PL_VLF_UNTRUSTED;
    if (language_index(registry, adapter->language_id) < 0 ||
        toolchain_index(registry, adapter->toolchain_id) < 0) return PL_VLF_NOT_FOUND;
    if (adapter_index(registry, adapter->id) >= 0) return PL_VLF_DUPLICATE;
    if (registry->adapter_count >= PL_VLF_MAX_ADAPTERS) return PL_VLF_LIMIT_EXCEEDED;
    if (adapter->conformance_passed != 1u || adapter->positive_cases == 0u ||
        adapter->negative_cases == 0u || adapter->boundary_cases == 0u) {
        return PL_VLF_CONFORMANCE_REQUIRED;
    }
    if (verify_signature(canonical_manifest, manifest_size, signature, signature_size,
                         adapter->manifest_digest, verifier_context) != 1) {
        return PL_VLF_UNTRUSTED;
    }
    accepted = *adapter;
    accepted.state = PL_VLF_ADAPTER_VERIFIED;
    accepted.signature_verified = 1u;
    registry->adapters[registry->adapter_count++] = accepted;
    return PL_VLF_OK;
}

pl_vlf_status pl_vlf_adapter_resolve(const pl_vlf_registry_v1 *registry,
                                     const char *adapter_id,
                                     pl_vlf_adapter_v1 *out_adapter,
                                     pl_vlf_toolchain_v1 *out_toolchain) {
    int index;
    int tool_index;
    if (!registry_valid(registry) || !identifier_valid(adapter_id, PL_VLF_ID_CAP) ||
        out_adapter == NULL || out_toolchain == NULL) return PL_VLF_INVALID_ARGUMENT;
    index = adapter_index(registry, adapter_id);
    if (index < 0) return PL_VLF_NOT_FOUND;
    if (registry->adapters[index].state != PL_VLF_ADAPTER_VERIFIED ||
        registry->adapters[index].signature_verified != 1u ||
        registry->adapters[index].conformance_passed != 1u) return PL_VLF_UNTRUSTED;
    tool_index = toolchain_index(registry, registry->adapters[index].toolchain_id);
    if (tool_index < 0 || registry->toolchains[tool_index].available != 1u) return PL_VLF_NOT_FOUND;
    *out_adapter = registry->adapters[index];
    *out_toolchain = registry->toolchains[tool_index];
    return PL_VLF_OK;
}

#if defined(_WIN32)
static int executable_file(const char *path) {
    DWORD attributes;
    wchar_t wide[PL_VLF_PATH_CAP];
    int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1,
                                     wide, (int)(sizeof(wide) / sizeof(wide[0])));
    if (length <= 0) return 0;
    attributes = GetFileAttributesW(wide);
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0u;
}
#else
static int executable_file(const char *path) {
    struct stat info;
    return stat(path, &info) == 0 && S_ISREG(info.st_mode) && access(path, X_OK) == 0;
}
#endif

static int canonical_executable_path(const char *input, char *output,
                                     size_t output_capacity) {
    if (!text_present(input, PL_VLF_PATH_CAP) || output == NULL ||
        output_capacity == 0u) return 0;
#if defined(_WIN32)
    {
        wchar_t wide_input[PL_VLF_PATH_CAP];
        wchar_t wide_output[PL_VLF_PATH_CAP];
        DWORD count;
        int converted = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                             input, -1, wide_input,
                                             (int)(sizeof(wide_input) / sizeof(wide_input[0])));
        int encoded;
        if (converted <= 0) return 0;
        count = GetFullPathNameW(wide_input, (DWORD)(sizeof(wide_output) / sizeof(wide_output[0])),
                                 wide_output, NULL);
        if (count == 0u || count >= (DWORD)(sizeof(wide_output) / sizeof(wide_output[0]))) return 0;
        encoded = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide_output, -1,
                                      output, (int)output_capacity, NULL, NULL);
        return encoded > 0 && executable_file(output);
    }
#else
    {
        char resolved[PATH_MAX];
        if (realpath(input, resolved) == NULL || !executable_file(resolved)) return 0;
        if (strlen(resolved) >= output_capacity) return 0;
        copy_text(output, output_capacity, resolved);
        return 1;
    }
#endif
}

pl_vlf_status pl_vlf_toolchain_discover(const char *const *candidates,
                                        size_t candidate_count,
                                        char *resolved_path,
                                        size_t resolved_path_capacity) {
    size_t candidate_index;
    const char *path_value = NULL;
    pl_vlf_status result = PL_VLF_NOT_FOUND;
#if defined(_WIN32)
    wchar_t wide_path[32768];
    char utf8_path[131072];
    DWORD wide_length;
    int utf8_length;
#endif
    if (candidates == NULL || candidate_count == 0u || resolved_path == NULL ||
        resolved_path_capacity == 0u) return PL_VLF_INVALID_ARGUMENT;
    resolved_path[0] = '\0';

    for (candidate_index = 0u; candidate_index < candidate_count; ++candidate_index) {
        const char *candidate = candidates[candidate_index];
        if (!text_present(candidate, PL_VLF_PATH_CAP)) continue;
        if (absolute_path_valid(candidate) &&
            canonical_executable_path(candidate, resolved_path, resolved_path_capacity)) {
            return PL_VLF_OK;
        }
    }

#if defined(_WIN32)
    wide_length = GetEnvironmentVariableW(L"PATH", wide_path,
        (DWORD)(sizeof(wide_path) / sizeof(wide_path[0])));
    if (wide_length == 0u) return PL_VLF_NOT_FOUND;
    if (wide_length >= (DWORD)(sizeof(wide_path) / sizeof(wide_path[0])))
        return PL_VLF_LIMIT_EXCEEDED;
    utf8_length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        wide_path, -1, utf8_path, (int)sizeof(utf8_path), NULL, NULL);
    if (utf8_length <= 0) return PL_VLF_INVALID_ARGUMENT;
    path_value = utf8_path;
#else
    path_value = getenv("PATH");
    if (path_value == NULL) return PL_VLF_NOT_FOUND;
#endif

    for (candidate_index = 0u; candidate_index < candidate_count; ++candidate_index) {
        const char *candidate = candidates[candidate_index];
        const char *cursor = path_value;
        const size_t candidate_length = text_present(candidate, PL_VLF_PATH_CAP)
            ? strlen(candidate) : 0u;
        if (candidate_length == 0u || strchr(candidate, '/') != NULL ||
            strchr(candidate, '\\') != NULL) continue;
        while (*cursor != '\0') {
            const char *end;
            size_t directory_length;
            char full_path[PL_VLF_PATH_CAP];
            size_t required_length;
#if defined(_WIN32)
            end = strchr(cursor, ';');
#else
            end = strchr(cursor, ':');
#endif
            if (end == NULL) end = cursor + strlen(cursor);
            directory_length = (size_t)(end - cursor);
            required_length = directory_length + 1u + candidate_length;
            if (directory_length != 0u && required_length + 1u <= sizeof(full_path)) {
                memcpy(full_path, cursor, directory_length);
#if defined(_WIN32)
                full_path[directory_length] = '\\';
#else
                full_path[directory_length] = '/';
#endif
                memcpy(full_path + directory_length + 1u, candidate, candidate_length + 1u);
                if (canonical_executable_path(full_path, resolved_path, resolved_path_capacity)) {
                    result = PL_VLF_OK;
                    goto cleanup;
                }
#if defined(_WIN32)
                if (candidate_length + 4u + directory_length + 2u <= sizeof(full_path)) {
                    memcpy(full_path + directory_length + 1u + candidate_length, ".exe", 5u);
                    if (canonical_executable_path(full_path, resolved_path, resolved_path_capacity)) {
                        result = PL_VLF_OK;
                        goto cleanup;
                    }
                }
#endif
            }
            cursor = (*end == '\0') ? end : end + 1;
        }
    }

cleanup:
    return result;
}

pl_vlf_status pl_vlf_execution_admit(const pl_vlf_registry_v1 *registry,
                                     const pl_vlf_execution_request_v1 *request,
                                     pl_vlf_adapter_v1 *out_adapter,
                                     pl_vlf_toolchain_v1 *out_toolchain) {
    pl_vlf_adapter_v1 adapter;
    pl_vlf_toolchain_v1 toolchain;
    pl_vlf_status status;
    uint32_t i;
    if (!registry_valid(registry) || request == NULL || out_adapter == NULL ||
        out_toolchain == NULL) return PL_VLF_INVALID_ARGUMENT;
    if (request->abi_version != PL_VLF_ABI_VERSION ||
        request->struct_size < (uint32_t)sizeof(*request)) return PL_VLF_UNSUPPORTED_ABI;
    if (request->argument_count > PL_VLF_MAX_ARGUMENTS ||
        request->runtime_path_count > PL_VLF_MAX_RUNTIME_PATHS ||
        (request->argument_count != 0u && request->arguments == NULL) ||
        (request->runtime_path_count != 0u && request->runtime_readonly_paths == NULL) ||
        !absolute_path_valid(request->sandbox_directory) ||
        request->explicit_user_consent != 1u ||
        request->require_network_denied != 1u) return PL_VLF_INVALID_ARGUMENT;
    if ((request->requested_effects &
         (PL_VLF_EFFECT_NETWORK | PL_VLF_EFFECT_DEVICE | PL_VLF_EFFECT_UNSAFE)) != 0u ||
        (request->requested_effects & ~VLF_KNOWN_EFFECTS) != 0u) return PL_VLF_CAPABILITY_DENIED;
    if ((request->requested_effects & PL_VLF_EFFECT_FILE_READ) != 0u &&
        (request->granted_capabilities & PL_VLF_CAP_WORKSPACE_READ) == 0u)
        return PL_VLF_CAPABILITY_DENIED;
    if ((request->requested_effects & PL_VLF_EFFECT_FILE_WRITE) != 0u &&
        (request->granted_capabilities & PL_VLF_CAP_WORKSPACE_WRITE) == 0u)
        return PL_VLF_CAPABILITY_DENIED;
    if ((request->requested_effects & PL_VLF_EFFECT_PROCESS) != 0u &&
        (request->granted_capabilities & PL_VLF_CAP_PROCESS_SPAWN) == 0u)
        return PL_VLF_CAPABILITY_DENIED;
    for (i = 0u; i < request->argument_count; ++i) {
        if (request->arguments[i] == NULL || strlen(request->arguments[i]) > 4096u)
            return PL_VLF_INVALID_ARGUMENT;
    }
    /* VLF host v1 exposes only the system runtime roots mounted below.
       Caller-selected extra paths could otherwise reveal arbitrary host data. */
    if (request->runtime_path_count != 0u) return PL_VLF_CAPABILITY_DENIED;
    status = pl_vlf_adapter_resolve(registry, request->adapter_id, &adapter, &toolchain);
    if (status != PL_VLF_OK) return status;
    {
        char actual_digest[PL_VLF_DIGEST_CAP];
        if (pl_vlf_toolchain_digest(toolchain.absolute_path, actual_digest) != PL_VLF_OK ||
            strcmp(actual_digest, toolchain.executable_digest) != 0) return PL_VLF_UNTRUSTED;
    }
    if ((request->requested_effects & ~adapter.declared_effects) != 0u ||
        (adapter.required_capabilities & ~request->granted_capabilities) != 0u ||
        (request->granted_capabilities & PL_VLF_CAP_PROCESS_SPAWN) == 0u) {
        return PL_VLF_CAPABILITY_DENIED;
    }
    if (request->memory_limit_bytes == 0u ||
        request->memory_limit_bytes > adapter.max_memory_bytes ||
        request->step_budget == 0u || request->step_budget > adapter.max_steps ||
        request->wall_time_limit_ms == 0u ||
        request->wall_time_limit_ms > adapter.max_wall_time_ms) return PL_VLF_BUDGET_DENIED;
    *out_adapter = adapter;
    *out_toolchain = toolchain;
    return PL_VLF_OK;
}

#if defined(_WIN32)

static wchar_t *utf8_to_wide(const char *value) {
    int length;
    wchar_t *result;
    if (value == NULL) return NULL;
    length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value, -1, NULL, 0);
    if (length <= 0) return NULL;
    result = (wchar_t *)calloc((size_t)length, sizeof(wchar_t));
    if (result == NULL) return NULL;
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value, -1, result, length) <= 0) {
        free(result);
        return NULL;
    }
    return result;
}

static int append_wide(wchar_t *buffer, size_t capacity, size_t *length,
                       const wchar_t *value) {
    size_t amount = wcslen(value);
    if (*length + amount + 1u > capacity) return 0;
    memcpy(buffer + *length, value, amount * sizeof(wchar_t));
    *length += amount;
    buffer[*length] = L'\0';
    return 1;
}

static int append_environment_entry(wchar_t *buffer, size_t capacity,
                                    size_t *length, const wchar_t *entry) {
    size_t amount;
    if (buffer == NULL || length == NULL || entry == NULL) return 0;
    amount = wcslen(entry) + 1u;
    if (*length > capacity || amount + 1u > capacity - *length) return 0;
    memcpy(buffer + *length, entry, amount * sizeof(wchar_t));
    *length += amount;
    buffer[*length] = L'\0';
    return 1;
}

static int append_quoted_argument(wchar_t *buffer, size_t capacity, size_t *length,
                                  const wchar_t *argument) {
    size_t i = 0u, slashes = 0u;
    int quote = argument[0] == L'\0' || wcspbrk(argument, L" \t\"") != NULL;
    if (!quote) return append_wide(buffer, capacity, length, argument);
    if (!append_wide(buffer, capacity, length, L"\"")) return 0;
    while (argument[i] != L'\0') {
        if (argument[i] == L'\\') {
            ++slashes;
            ++i;
            continue;
        }
        if (argument[i] == L'"') {
            size_t count = slashes * 2u + 1u;
            while (count-- != 0u) if (!append_wide(buffer, capacity, length, L"\\")) return 0;
            if (!append_wide(buffer, capacity, length, L"\"")) return 0;
            slashes = 0u;
            ++i;
            continue;
        }
        while (slashes > 0u) {
            --slashes;
            if (!append_wide(buffer, capacity, length, L"\\")) return 0;
        }
        {
            wchar_t one[2] = { argument[i], L'\0' };
            if (!append_wide(buffer, capacity, length, one)) return 0;
        }
        ++i;
    }
    while (slashes > 0u) {
        --slashes;
        if (!append_wide(buffer, capacity, length, L"\\\\")) return 0;
    }
    return append_wide(buffer, capacity, length, L"\"");
}

typedef struct {
    PACL original_acl;
    PACL granted_acl;
    PSECURITY_DESCRIPTOR descriptor;
    int modified;
} vlf_directory_acl;

static int grant_appcontainer_directory_access(const wchar_t *directory, PSID sid,
                                                int allow_write,
                                                vlf_directory_acl *acl_state) {
    EXPLICIT_ACCESSW access_entry;
    DWORD result;
    if (acl_state == NULL) return 0;
    memset(acl_state, 0, sizeof(*acl_state));
    result = GetNamedSecurityInfoW((LPWSTR)directory, SE_FILE_OBJECT,
                                   DACL_SECURITY_INFORMATION, NULL, NULL,
                                   &acl_state->original_acl, NULL,
                                   &acl_state->descriptor);
    if (result != ERROR_SUCCESS) return 0;
    memset(&access_entry, 0, sizeof(access_entry));
    access_entry.grfAccessPermissions = allow_write
        ? GENERIC_ALL : (GENERIC_READ | GENERIC_EXECUTE);
    access_entry.grfAccessMode = GRANT_ACCESS;
    access_entry.grfInheritance = SUB_CONTAINERS_AND_OBJECTS_INHERIT;
    access_entry.Trustee.TrusteeForm = TRUSTEE_IS_SID;
    access_entry.Trustee.TrusteeType = TRUSTEE_IS_USER;
    access_entry.Trustee.ptstrName = (LPWSTR)sid;
    result = SetEntriesInAclW(1u, &access_entry, acl_state->original_acl,
                              &acl_state->granted_acl);
    if (result == ERROR_SUCCESS) {
        result = SetNamedSecurityInfoW((LPWSTR)directory, SE_FILE_OBJECT,
                                       DACL_SECURITY_INFORMATION,
                                       NULL, NULL, acl_state->granted_acl, NULL);
    }
    if (result != ERROR_SUCCESS) {
        if (acl_state->granted_acl != NULL) LocalFree(acl_state->granted_acl);
        if (acl_state->descriptor != NULL) LocalFree(acl_state->descriptor);
        memset(acl_state, 0, sizeof(*acl_state));
        return 0;
    }
    acl_state->modified = 1;
    return 1;
}

static void restore_appcontainer_directory_access(const wchar_t *directory,
                                                   vlf_directory_acl *acl_state) {
    if (acl_state == NULL) return;
    if (acl_state->modified) {
        (void)SetNamedSecurityInfoW((LPWSTR)directory, SE_FILE_OBJECT,
                                    DACL_SECURITY_INFORMATION,
                                    NULL, NULL, acl_state->original_acl, NULL);
    }
    if (acl_state->granted_acl != NULL) LocalFree(acl_state->granted_acl);
    if (acl_state->descriptor != NULL) LocalFree(acl_state->descriptor);
    memset(acl_state, 0, sizeof(*acl_state));
}

static pl_vlf_status execute_appcontainer(const pl_vlf_toolchain_v1 *toolchain,
                                          const pl_vlf_execution_request_v1 *request,
                                          pl_vlf_execution_result_v1 *result) {
    wchar_t *exe = NULL, *workdir = NULL, *command = NULL;
    PSID app_sid = NULL;
    vlf_directory_acl directory_acl;
    int attributes_initialized = 0;
    HANDLE job = NULL, process = NULL, thread = NULL;
    LPPROC_THREAD_ATTRIBUTE_LIST attributes = NULL;
    STARTUPINFOEXW startup;
    PROCESS_INFORMATION process_info;
    SECURITY_CAPABILITIES capabilities;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits;
    wchar_t profile_name[] = L"VHS.LanguageFabric.Runtime";
    wchar_t profile_display[] = L"VHS Language Fabric";
    wchar_t profile_description[] = L"Isolated external language adapter runtime";
    size_t command_capacity = 32768u, command_length = 0u, i;
    SIZE_T attribute_size = 0u;
    HRESULT profile_result;
    DWORD exit_code = 0u, wait_result;
    ULONGLONG start_tick = GetTickCount64();
    pl_vlf_status status = PL_VLF_SANDBOX_UNAVAILABLE;
    wchar_t env_block[8192];
    size_t env_length = 0u;
    wchar_t system_root[MAX_PATH];

    memset(&directory_acl, 0, sizeof(directory_acl));
    exe = utf8_to_wide(toolchain->absolute_path);
    workdir = utf8_to_wide(request->sandbox_directory);
    if (exe == NULL || workdir == NULL) goto cleanup;

    profile_result = CreateAppContainerProfile(profile_name, profile_display,
        profile_description, NULL, 0u, &app_sid);
    if (FAILED(profile_result)) {
        if (HRESULT_CODE(profile_result) != ERROR_ALREADY_EXISTS ||
            FAILED(DeriveAppContainerSidFromAppContainerName(profile_name, &app_sid))) goto cleanup;
    }
    if (!grant_appcontainer_directory_access(
            workdir, app_sid,
            (request->granted_capabilities & PL_VLF_CAP_WORKSPACE_WRITE) != 0u,
            &directory_acl)) goto cleanup;

    if (request->argument_count + 1u > PL_VLF_MAX_ARGUMENTS) {
        status = PL_VLF_LIMIT_EXCEEDED;
        goto cleanup;
    }
    command = (wchar_t *)calloc(command_capacity, sizeof(wchar_t));
    if (command == NULL) { status = PL_VLF_IO_ERROR; goto cleanup; }
    if (!append_quoted_argument(command, command_capacity, &command_length, exe)) {
        status = PL_VLF_LIMIT_EXCEEDED; goto cleanup;
    }
    for (i = 0u; i < request->argument_count; ++i) {
        wchar_t *wide_argument = utf8_to_wide(request->arguments[i]);
        if (wide_argument == NULL) { status = PL_VLF_INVALID_ARGUMENT; goto cleanup; }
        if (!append_wide(command, command_capacity, &command_length, L" ") ||
            !append_quoted_argument(command, command_capacity, &command_length, wide_argument)) {
            free(wide_argument); status = PL_VLF_LIMIT_EXCEEDED; goto cleanup;
        }
        free(wide_argument);
    }

    if (GetEnvironmentVariableW(L"SystemRoot", system_root, MAX_PATH) == 0u) {
        status = PL_VLF_SANDBOX_UNAVAILABLE; goto cleanup;
    }
    {
        wchar_t executable_directory[PL_VLF_PATH_CAP];
        wchar_t path_value[PL_VLF_PATH_CAP + MAX_PATH + 16u];
        wchar_t temp_value[PL_VLF_PATH_CAP + 16u];
        wchar_t tmp_value[PL_VLF_PATH_CAP + 16u];
        wchar_t home_value[PL_VLF_PATH_CAP + 16u];
        wchar_t root_value[MAX_PATH + 16u];
        wchar_t *last_separator;
        if (wcslen(exe) >= (sizeof(executable_directory) / sizeof(executable_directory[0]))) {
            status = PL_VLF_LIMIT_EXCEEDED; goto cleanup;
        }
        memcpy(executable_directory, exe, (wcslen(exe) + 1u) * sizeof(wchar_t));
        last_separator = wcsrchr(executable_directory, L'\\');
        {
            wchar_t *alternate_separator = wcsrchr(executable_directory, L'/');
            if (alternate_separator != NULL &&
                (last_separator == NULL || alternate_separator > last_separator)) {
                last_separator = alternate_separator;
            }
        }
        if (last_separator == NULL) {
            status = PL_VLF_INVALID_ARGUMENT; goto cleanup;
        }
        *last_separator = L'\0';
        if (swprintf(path_value, sizeof(path_value) / sizeof(path_value[0]),
                     L"PATH=%ls;%ls\\System32", executable_directory, system_root) < 0 ||
            swprintf(temp_value, sizeof(temp_value) / sizeof(temp_value[0]),
                     L"TEMP=%ls", workdir) < 0 ||
            swprintf(tmp_value, sizeof(tmp_value) / sizeof(tmp_value[0]),
                     L"TMP=%ls", workdir) < 0 ||
            swprintf(home_value, sizeof(home_value) / sizeof(home_value[0]),
                     L"HOME=%ls", workdir) < 0 ||
            swprintf(root_value, sizeof(root_value) / sizeof(root_value[0]),
                     L"SystemRoot=%ls", system_root) < 0) {
            status = PL_VLF_LIMIT_EXCEEDED; goto cleanup;
        }
        env_block[0] = L'\0';
        if (!append_environment_entry(env_block, sizeof(env_block) / sizeof(env_block[0]), &env_length, path_value) ||
            !append_environment_entry(env_block, sizeof(env_block) / sizeof(env_block[0]), &env_length, root_value) ||
            !append_environment_entry(env_block, sizeof(env_block) / sizeof(env_block[0]), &env_length, temp_value) ||
            !append_environment_entry(env_block, sizeof(env_block) / sizeof(env_block[0]), &env_length, tmp_value) ||
            !append_environment_entry(env_block, sizeof(env_block) / sizeof(env_block[0]), &env_length, home_value)) {
            status = PL_VLF_LIMIT_EXCEEDED; goto cleanup;
        }
    }

    memset(&startup, 0, sizeof(startup));
    memset(&process_info, 0, sizeof(process_info));
    memset(&capabilities, 0, sizeof(capabilities));
    memset(&limits, 0, sizeof(limits));
    startup.StartupInfo.cb = sizeof(startup);
    capabilities.AppContainerSid = app_sid;

    (void)InitializeProcThreadAttributeList(NULL, 1u, 0u, &attribute_size);
    attributes = (LPPROC_THREAD_ATTRIBUTE_LIST)HeapAlloc(GetProcessHeap(), 0u, attribute_size);
    if (attributes == NULL || !InitializeProcThreadAttributeList(attributes, 1u, 0u, &attribute_size)) {
        status = PL_VLF_SANDBOX_UNAVAILABLE; goto cleanup;
    }
    attributes_initialized = 1;
    if (!UpdateProcThreadAttribute(attributes, 0u, PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES,
                                   &capabilities, sizeof(capabilities), NULL, NULL)) {
        status = PL_VLF_SANDBOX_UNAVAILABLE; goto cleanup;
    }
    startup.lpAttributeList = attributes;

    job = CreateJobObjectW(NULL, NULL);
    if (job == NULL) { status = PL_VLF_SANDBOX_UNAVAILABLE; goto cleanup; }
    limits.BasicLimitInformation.LimitFlags =
        JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE |
        JOB_OBJECT_LIMIT_PROCESS_MEMORY |
        JOB_OBJECT_LIMIT_ACTIVE_PROCESS;
    limits.BasicLimitInformation.ActiveProcessLimit =
        (request->granted_capabilities & PL_VLF_CAP_CHILD_PROCESS_SPAWN) != 0u ? 8u : 1u;
    limits.ProcessMemoryLimit = (SIZE_T)request->memory_limit_bytes;
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation,
                                 &limits, sizeof(limits))) {
        status = PL_VLF_SANDBOX_UNAVAILABLE; goto cleanup;
    }

    if (!CreateProcessW(exe, command, NULL, NULL, FALSE,
                        CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT |
                        EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW,
                        env_block, workdir, &startup.StartupInfo, &process_info)) {
        status = PL_VLF_SANDBOX_UNAVAILABLE; goto cleanup;
    }
    process = process_info.hProcess;
    thread = process_info.hThread;
    if (!AssignProcessToJobObject(job, process)) {
        TerminateProcess(process, 1u);
        status = PL_VLF_SANDBOX_UNAVAILABLE; goto cleanup;
    }
    (void)ResumeThread(thread);
    wait_result = WaitForSingleObject(process, (DWORD)request->wall_time_limit_ms);
    if (wait_result == WAIT_TIMEOUT) {
        (void)TerminateJobObject(job, 124u);
        (void)WaitForSingleObject(process, INFINITE);
        status = PL_VLF_PROCESS_TIMEOUT;
        result->exit_code = 124u;
    } else if (wait_result != WAIT_OBJECT_0 || !GetExitCodeProcess(process, &exit_code)) {
        status = PL_VLF_PROCESS_FAILED;
    } else {
        status = PL_VLF_OK;
        result->exit_code = exit_code;
    }
    result->elapsed_time_ms = (uint64_t)(GetTickCount64() - start_tick);

cleanup:
    if (thread != NULL) CloseHandle(thread);
    if (process != NULL) CloseHandle(process);
    if (job != NULL) CloseHandle(job);
    if (attributes != NULL) {
        if (attributes_initialized) DeleteProcThreadAttributeList(attributes);
        HeapFree(GetProcessHeap(), 0u, attributes);
    }
    restore_appcontainer_directory_access(workdir, &directory_acl);
    if (app_sid != NULL) FreeSid(app_sid);
    free(exe);
    free(workdir);
    free(command);
    if (status != PL_VLF_OK && result->diagnostic[0] == '\0')
        copy_text(result->diagnostic, sizeof(result->diagnostic),
                  status == PL_VLF_PROCESS_TIMEOUT ? "sandboxed process exceeded wall-time budget" :
                  "AppContainer process launch failed closed");
    return status;
}

#else

static uint64_t monotonic_ms(void) {
    struct timespec value;
    if (clock_gettime(CLOCK_MONOTONIC, &value) != 0) return 0u;
    return (uint64_t)value.tv_sec * UINT64_C(1000) + (uint64_t)value.tv_nsec / UINT64_C(1000000);
}

static void set_child_limits(const pl_vlf_execution_request_v1 *request) {
    struct rlimit limit;
    uint64_t cpu_seconds = (request->wall_time_limit_ms + 999u) / 1000u + 1u;
    limit.rlim_cur = 0;
    limit.rlim_max = 0;
    (void)setrlimit(RLIMIT_CORE, &limit);

    limit.rlim_cur = (rlim_t)request->memory_limit_bytes;
    limit.rlim_max = (rlim_t)request->memory_limit_bytes;
    (void)setrlimit(RLIMIT_AS, &limit);

    limit.rlim_cur = (rlim_t)cpu_seconds;
    limit.rlim_max = (rlim_t)cpu_seconds;
    (void)setrlimit(RLIMIT_CPU, &limit);

#ifdef RLIMIT_NPROC
    {
        const rlim_t process_limit =
            (request->granted_capabilities & PL_VLF_CAP_CHILD_PROCESS_SPAWN) != 0u ? 16u : 1u;
        limit.rlim_cur = process_limit;
        limit.rlim_max = process_limit;
        (void)setrlimit(RLIMIT_NPROC, &limit);
    }
#endif
    limit.rlim_cur = 32;
    limit.rlim_max = 32;
    (void)setrlimit(RLIMIT_NOFILE, &limit);
}

static pl_vlf_status execute_bubblewrap(const pl_vlf_toolchain_v1 *toolchain,
                                        const pl_vlf_execution_request_v1 *request,
                                        pl_vlf_execution_result_v1 *result) {
    static const char *bwrap_candidates[] = { "bwrap" };
    char bwrap_path[PL_VLF_PATH_CAP];
    char *arguments[96];
    size_t count = 0u, i;
    pid_t child;
    int child_status = 0;
    uint64_t started = monotonic_ms();
    pl_vlf_status status;
    struct stat sandbox_info;
    char canonical_workspace[PL_VLF_PATH_CAP];

    if (realpath(request->sandbox_directory, canonical_workspace) == NULL ||
        lstat(canonical_workspace, &sandbox_info) != 0 ||
        !S_ISDIR(sandbox_info.st_mode) || S_ISLNK(sandbox_info.st_mode) ||
        strlen(canonical_workspace) >= sizeof(canonical_workspace)) {
        copy_text(result->diagnostic, sizeof(result->diagnostic),
                  "sandbox workspace must resolve to an existing non-symlink directory");
        return PL_VLF_INVALID_ARGUMENT;
    }
    status = pl_vlf_toolchain_discover(bwrap_candidates, 1u, bwrap_path, sizeof(bwrap_path));
    if (status != PL_VLF_OK) {
        copy_text(result->diagnostic, sizeof(result->diagnostic),
                  "bubblewrap is required; execution remains disabled without a namespace sandbox");
        return PL_VLF_SANDBOX_UNAVAILABLE;
    }
#define PUSH_ARG(value) do { if (count + 1u >= sizeof(arguments) / sizeof(arguments[0])) return PL_VLF_LIMIT_EXCEEDED; arguments[count++] = (char *)(value); } while (0)
    PUSH_ARG(bwrap_path);
    PUSH_ARG("--die-with-parent");
    PUSH_ARG("--new-session");
    PUSH_ARG("--unshare-all");
    PUSH_ARG("--ro-bind-try"); PUSH_ARG("/usr"); PUSH_ARG("/usr");
    PUSH_ARG("--ro-bind-try"); PUSH_ARG("/bin"); PUSH_ARG("/bin");
    PUSH_ARG("--ro-bind-try"); PUSH_ARG("/lib"); PUSH_ARG("/lib");
    PUSH_ARG("--ro-bind-try"); PUSH_ARG("/lib64"); PUSH_ARG("/lib64");
    PUSH_ARG("--ro-bind-try"); PUSH_ARG("/etc/ld.so.cache"); PUSH_ARG("/etc/ld.so.cache");
    PUSH_ARG("--proc"); PUSH_ARG("/proc");
    PUSH_ARG("--dev"); PUSH_ARG("/dev");
    PUSH_ARG("--tmpfs"); PUSH_ARG("/tmp");
    if ((request->granted_capabilities & PL_VLF_CAP_WORKSPACE_WRITE) != 0u) {
        PUSH_ARG("--bind");
    } else {
        PUSH_ARG("--ro-bind");
    }
    PUSH_ARG(canonical_workspace); PUSH_ARG("/workspace");
    PUSH_ARG("--chdir"); PUSH_ARG("/workspace");
    PUSH_ARG("--setenv"); PUSH_ARG("HOME"); PUSH_ARG("/workspace");
    PUSH_ARG("--setenv"); PUSH_ARG("TMPDIR"); PUSH_ARG("/tmp");
    PUSH_ARG("--setenv"); PUSH_ARG("PATH"); PUSH_ARG("/usr/bin:/bin");
    PUSH_ARG("--");
    PUSH_ARG(toolchain->absolute_path);
    for (i = 0u; i < request->argument_count; ++i) PUSH_ARG(request->arguments[i]);
    arguments[count] = NULL;
#undef PUSH_ARG

    child = fork();
    if (child < 0) {
        copy_text(result->diagnostic, sizeof(result->diagnostic), "fork failed");
        return PL_VLF_PROCESS_FAILED;
    }
    if (child == 0) {
        (void)setpgid(0, 0);
        set_child_limits(request);
        (void)execv(bwrap_path, arguments);
        _exit(127);
    }
    (void)setpgid(child, child);
    for (;;) {
        pid_t waited = waitpid(child, &child_status, WNOHANG);
        if (waited == child) break;
        if (waited < 0 && errno != EINTR) {
            (void)kill(-child, SIGKILL);
            (void)waitpid(child, &child_status, 0);
            return PL_VLF_PROCESS_FAILED;
        }
        if (monotonic_ms() - started >= request->wall_time_limit_ms) {
            (void)kill(-child, SIGKILL);
            (void)waitpid(child, &child_status, 0);
            result->elapsed_time_ms = monotonic_ms() - started;
            result->exit_code = 124u;
            copy_text(result->diagnostic, sizeof(result->diagnostic),
                      "sandboxed process exceeded wall-time budget");
            return PL_VLF_PROCESS_TIMEOUT;
        }
        {
            struct timespec pause_time = { 0, 10000000L };
            (void)nanosleep(&pause_time, NULL);
        }
    }
    result->elapsed_time_ms = monotonic_ms() - started;
    if (WIFEXITED(child_status)) {
        result->exit_code = (uint32_t)WEXITSTATUS(child_status);
        return PL_VLF_OK;
    }
    if (WIFSIGNALED(child_status)) {
        result->exit_code = 128u + (uint32_t)WTERMSIG(child_status);
        copy_text(result->diagnostic, sizeof(result->diagnostic), "sandboxed process terminated by signal");
    }
    return PL_VLF_PROCESS_FAILED;
}

#endif


static int vlf_path_component_valid(const char *value, size_t capacity) {
    size_t index;
    if (!text_present(value, capacity) || strcmp(value, ".") == 0 ||
        strcmp(value, "..") == 0) return 0;
    for (index = 0u; value[index] != '\0'; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (!(isalnum(ch) || ch == '.' || ch == '_' || ch == '-')) return 0;
    }
    return 1;
}

static void vlf_store_u32_be(unsigned char output[4], uint32_t value) {
    output[0] = (unsigned char)(value >> 24u);
    output[1] = (unsigned char)(value >> 16u);
    output[2] = (unsigned char)(value >> 8u);
    output[3] = (unsigned char)value;
}

static void vlf_store_header(unsigned char header[16],
                             uint32_t manifest_size,
                             uint32_t signature_size) {
    static const unsigned char magic[8] = {'V','H','S','A','D','P','1',0};
    memcpy(header, magic, sizeof(magic));
    vlf_store_u32_be(header + 8u, manifest_size);
    vlf_store_u32_be(header + 12u, signature_size);
}

#if defined(_WIN32)
static int vlf_write_handle(HANDLE file, const unsigned char *bytes, size_t length) {
    size_t offset = 0u;
    while (offset < length) {
        DWORD amount = (DWORD)((length - offset) > UINT32_C(65536)
            ? UINT32_C(65536) : (uint32_t)(length - offset));
        DWORD written = 0u;
        if (!WriteFile(file, bytes + offset, amount, &written, NULL) ||
            written != amount) return 0;
        offset += (size_t)written;
    }
    return 1;
}

static pl_vlf_status vlf_store_adapter_manifest(
    const pl_vlf_adapter_v1 *adapter,
    const char *registry_directory,
    const unsigned char *manifest, size_t manifest_size,
    const unsigned char *signature, size_t signature_size,
    char *installed_path, size_t installed_path_capacity
) {
    wchar_t *root = NULL, *wide_id = NULL, *wide_version = NULL;
    wchar_t final_path[PL_VLF_PATH_CAP * 2u] = {0};
    wchar_t temporary_path[PL_VLF_PATH_CAP * 2u] = {0};
    unsigned char header[16];
    HANDLE file = INVALID_HANDLE_VALUE;
    pl_vlf_status status = PL_VLF_IO_ERROR;
    unsigned attempt;
    DWORD attributes;
    root = utf8_to_wide(registry_directory);
    wide_id = utf8_to_wide(adapter->id);
    wide_version = utf8_to_wide(adapter->version);
    if (root == NULL || wide_id == NULL || wide_version == NULL) {
        status = PL_VLF_INVALID_ARGUMENT;
        goto cleanup;
    }
    attributes = GetFileAttributesW(root);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0u ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0u) {
        status = PL_VLF_UNTRUSTED;
        goto cleanup;
    }
    if (swprintf(final_path, sizeof(final_path) / sizeof(final_path[0]),
                 L"%ls\\%ls-%ls.vlfp", root, wide_id, wide_version) < 0) {
        status = PL_VLF_LIMIT_EXCEEDED;
        goto cleanup;
    }
    if (GetFileAttributesW(final_path) != INVALID_FILE_ATTRIBUTES) {
        status = PL_VLF_DUPLICATE;
        goto cleanup;
    }
    vlf_store_header(header, (uint32_t)manifest_size, (uint32_t)signature_size);
    for (attempt = 0u; attempt < 32u; ++attempt) {
        if (swprintf(temporary_path, sizeof(temporary_path) / sizeof(temporary_path[0]),
                     L"%ls.tmp.%lu.%llu.%u", final_path,
                     (unsigned long)GetCurrentProcessId(),
                     (unsigned long long)GetTickCount64(), attempt) < 0) {
            status = PL_VLF_LIMIT_EXCEEDED;
            goto cleanup;
        }
        file = CreateFileW(temporary_path, GENERIC_WRITE, 0u, NULL, CREATE_NEW,
                           FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
        if (file != INVALID_HANDLE_VALUE) break;
        if (GetLastError() != ERROR_FILE_EXISTS) {
            status = PL_VLF_IO_ERROR;
            goto cleanup;
        }
    }
    if (file == INVALID_HANDLE_VALUE) {
        status = PL_VLF_LIMIT_EXCEEDED;
        goto cleanup;
    }
    if (!vlf_write_handle(file, header, sizeof(header)) ||
        !vlf_write_handle(file, manifest, manifest_size) ||
        !vlf_write_handle(file, signature, signature_size) ||
        !FlushFileBuffers(file)) {
        status = PL_VLF_IO_ERROR;
        goto cleanup;
    }
    CloseHandle(file);
    file = INVALID_HANDLE_VALUE;
    if (!MoveFileExW(temporary_path, final_path, MOVEFILE_WRITE_THROUGH)) {
        status = (GetLastError() == ERROR_ALREADY_EXISTS ||
                  GetLastError() == ERROR_FILE_EXISTS)
            ? PL_VLF_DUPLICATE : PL_VLF_IO_ERROR;
        goto cleanup;
    }
    {
        int required = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
                                           final_path, -1, installed_path,
                                           (int)installed_path_capacity, NULL, NULL);
        if (required <= 0) {
            (void)DeleteFileW(final_path);
            status = PL_VLF_LIMIT_EXCEEDED;
            goto cleanup;
        }
    }
    status = PL_VLF_OK;
cleanup:
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    if (status != PL_VLF_OK && temporary_path[0] != L'\0')
        (void)DeleteFileW(temporary_path);
    free(root);
    free(wide_id);
    free(wide_version);
    return status;
}
#else
static int vlf_write_fd(int file, const unsigned char *bytes, size_t length) {
    size_t offset = 0u;
    while (offset < length) {
        ssize_t amount = write(file, bytes + offset, length - offset);
        if (amount < 0) {
            if (errno == EINTR) continue;
            return 0;
        }
        if (amount == 0) return 0;
        offset += (size_t)amount;
    }
    return 1;
}

static pl_vlf_status vlf_store_adapter_manifest(
    const pl_vlf_adapter_v1 *adapter,
    const char *registry_directory,
    const unsigned char *manifest, size_t manifest_size,
    const unsigned char *signature, size_t signature_size,
    char *installed_path, size_t installed_path_capacity
) {
    char canonical_root[PATH_MAX];
    char final_name[PL_VLF_ID_CAP + PL_VLF_VERSION_CAP + 16u];
    char temporary_name[PL_VLF_ID_CAP + PL_VLF_VERSION_CAP + 64u];
    unsigned char header[16];
    struct stat directory_info;
    int directory_fd = -1, file_fd = -1;
    int temporary_created = 0, installed = 0;
    unsigned attempt;
    pl_vlf_status status = PL_VLF_IO_ERROR;

    if (realpath(registry_directory, canonical_root) == NULL ||
        lstat(canonical_root, &directory_info) != 0 ||
        !S_ISDIR(directory_info.st_mode) || S_ISLNK(directory_info.st_mode) ||
        directory_info.st_uid != geteuid() ||
        (directory_info.st_mode & 0022u) != 0u) {
        return PL_VLF_UNTRUSTED;
    }
    {
        int name_length = snprintf(final_name, sizeof(final_name), "%s-%s.vlfp",
                                   adapter->id, adapter->version);
        if (name_length < 0 || (size_t)name_length >= sizeof(final_name))
            return PL_VLF_LIMIT_EXCEEDED;
    }

    directory_fd = open(canonical_root, O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW);
    if (directory_fd < 0) return PL_VLF_UNTRUSTED;
    {
        struct stat existing;
        if (fstatat(directory_fd, final_name, &existing, AT_SYMLINK_NOFOLLOW) == 0) {
            status = PL_VLF_DUPLICATE;
            goto cleanup;
        }
        if (errno != ENOENT) goto cleanup;
    }
    vlf_store_header(header, (uint32_t)manifest_size, (uint32_t)signature_size);
    for (attempt = 0u; attempt < 32u; ++attempt) {
        if (snprintf(temporary_name, sizeof(temporary_name), ".%s.%ld.%u.tmp",
                     final_name, (long)getpid(), attempt) < 0 ||
            strlen(temporary_name) >= sizeof(temporary_name)) {
            status = PL_VLF_LIMIT_EXCEEDED;
            goto cleanup;
        }
        file_fd = openat(directory_fd, temporary_name,
                         O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW,
                         S_IRUSR | S_IWUSR);
        if (file_fd >= 0) {
            temporary_created = 1;
            break;
        }
        if (errno != EEXIST) goto cleanup;
    }
    if (file_fd < 0) {
        status = PL_VLF_LIMIT_EXCEEDED;
        goto cleanup;
    }
    if (!vlf_write_fd(file_fd, header, sizeof(header)) ||
        !vlf_write_fd(file_fd, manifest, manifest_size) ||
        !vlf_write_fd(file_fd, signature, signature_size) ||
        fsync(file_fd) != 0) goto cleanup;
    if (close(file_fd) != 0) {
        file_fd = -1;
        goto cleanup;
    }
    file_fd = -1;
    if (linkat(directory_fd, temporary_name, directory_fd, final_name, 0) != 0) {
        status = errno == EEXIST ? PL_VLF_DUPLICATE : PL_VLF_IO_ERROR;
        goto cleanup;
    }
    installed = 1;
    if (unlinkat(directory_fd, temporary_name, 0) != 0) goto cleanup;
    temporary_created = 0;
    if (fsync(directory_fd) != 0) goto cleanup;
    {
        int path_length = snprintf(installed_path, installed_path_capacity, "%s/%s",
                                   canonical_root, final_name);
        if (path_length < 0 || (size_t)path_length >= installed_path_capacity) {
            status = PL_VLF_LIMIT_EXCEEDED;
            goto cleanup;
        }
    }
    status = PL_VLF_OK;
cleanup:
    if (file_fd >= 0) close(file_fd);
    if (temporary_created) (void)unlinkat(directory_fd, temporary_name, 0);
    if (status != PL_VLF_OK && installed) {
        (void)unlinkat(directory_fd, final_name, 0);
        (void)fsync(directory_fd);
    }
    if (directory_fd >= 0) close(directory_fd);
    return status;
}
#endif

pl_vlf_status pl_vlf_adapter_install_persistent(
    pl_vlf_registry_v1 *registry,
    const pl_vlf_adapter_v1 *adapter,
    const char *registry_directory,
    const unsigned char *canonical_manifest,
    size_t manifest_size,
    const unsigned char *signature,
    size_t signature_size,
    pl_vlf_signature_verifier_fn verify_signature,
    void *verifier_context,
    char *installed_path,
    size_t installed_path_capacity
) {
    pl_vlf_status status;
    const uint32_t previous_adapter_count = registry == NULL ? 0u : registry->adapter_count;
    if (!registry_valid(registry) || adapter == NULL ||
        !absolute_path_valid(registry_directory) ||
        !vlf_path_component_valid(adapter->id, sizeof(adapter->id)) ||
        !vlf_path_component_valid(adapter->version, sizeof(adapter->version)) ||
        canonical_manifest == NULL || manifest_size == 0u ||
        manifest_size > UINT32_C(4194304) ||
        signature == NULL || signature_size == 0u ||
        signature_size > PL_VLF_SIGNATURE_CAP ||
        verify_signature == NULL || installed_path == NULL ||
        installed_path_capacity == 0u) return PL_VLF_INVALID_ARGUMENT;

    installed_path[0] = '\0';

    /* Verify digest, signer and conformance before writing any persistent artifact. */
    status = pl_vlf_adapter_install(registry, adapter,
        canonical_manifest, manifest_size, signature, signature_size,
        verify_signature, verifier_context);
    if (status != PL_VLF_OK) return status;

    status = vlf_store_adapter_manifest(adapter, registry_directory,
        canonical_manifest, manifest_size, signature, signature_size,
        installed_path, installed_path_capacity);
    if (status != PL_VLF_OK) {
        if (registry->adapter_count == previous_adapter_count + 1u) {
            memset(&registry->adapters[previous_adapter_count], 0,
                   sizeof(registry->adapters[previous_adapter_count]));
            registry->adapter_count = previous_adapter_count;
        }
        installed_path[0] = '\0';
        return status;
    }
    return PL_VLF_OK;
}


pl_vlf_status pl_vlf_execute(const pl_vlf_registry_v1 *registry,
                             const pl_vlf_execution_request_v1 *request,
                             pl_vlf_execution_result_v1 *result) {
    pl_vlf_adapter_v1 adapter;
    pl_vlf_toolchain_v1 toolchain;
    pl_vlf_status status;
    if (result == NULL) return PL_VLF_INVALID_ARGUMENT;
    memset(result, 0, sizeof(*result));
    result->struct_size = (uint32_t)sizeof(*result);
    result->abi_version = PL_VLF_ABI_VERSION;
    status = pl_vlf_execution_admit(registry, request, &adapter, &toolchain);
    if (status != PL_VLF_OK) {
        result->status = (uint32_t)status;
        copy_text(result->diagnostic, sizeof(result->diagnostic), pl_vlf_status_name(status));
        return status;
    }
#if defined(_WIN32)
    status = execute_appcontainer(&toolchain, request, result);
#else
    status = execute_bubblewrap(&toolchain, request, result);
#endif
    result->status = (uint32_t)status;
    return status;
}

pl_vlf_status pl_vlf_ir_verify(const pl_vhs_ir_module_v1 *module,
                                  pl_vhs_ir_diagnostic_v1 *diagnostic) {
    return pl_vhs_ir_verify_v1(module, diagnostic) == PL_VHS_IR_OK
        ? PL_VLF_OK : PL_VLF_IR_REJECTED;
}

const char *pl_vlf_status_name(pl_vlf_status status) {
    switch (status) {
        case PL_VLF_OK: return "ok";
        case PL_VLF_INVALID_ARGUMENT: return "invalid_argument";
        case PL_VLF_UNSUPPORTED_ABI: return "unsupported_abi";
        case PL_VLF_LIMIT_EXCEEDED: return "limit_exceeded";
        case PL_VLF_DUPLICATE: return "duplicate";
        case PL_VLF_NOT_FOUND: return "not_found";
        case PL_VLF_UNTRUSTED: return "untrusted";
        case PL_VLF_CONFORMANCE_REQUIRED: return "conformance_required";
        case PL_VLF_CAPABILITY_DENIED: return "capability_denied";
        case PL_VLF_BUDGET_DENIED: return "budget_denied";
        case PL_VLF_SANDBOX_UNAVAILABLE: return "sandbox_unavailable";
        case PL_VLF_PROCESS_FAILED: return "process_failed";
        case PL_VLF_PROCESS_TIMEOUT: return "process_timeout";
        case PL_VLF_IO_ERROR: return "io_error";
        case PL_VLF_IR_REJECTED: return "ir_rejected";
        default: return "unknown_status";
    }
}
