#define _POSIX_C_SOURCE 200809L

#include "duck/rcc_module_api.h"

#include <dlfcn.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define DUCK_RCC_MODULE_FILE_MAX (64u * 1024u * 1024u)
#define DUCK_RCC_MODULE_REQUEST_LIMIT 4096u

static int read_exact(int descriptor, uint8_t *buffer, size_t bytes)
{
    size_t offset = 0u;
    while (offset < bytes) {
        const ssize_t count = read(descriptor, buffer + offset, bytes - offset);
        if (count == 0) return offset == 0u ? 0 : -1;
        if (count < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        offset += (size_t)count;
    }
    return 1;
}

static int write_exact(int descriptor, const uint8_t *buffer, size_t bytes)
{
    size_t offset = 0u;
    while (offset < bytes) {
        const ssize_t count = write(descriptor, buffer + offset, bytes - offset);
        if (count < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (count == 0) return -1;
        offset += (size_t)count;
    }
    return 0;
}

static uint32_t read_u32_be(const uint8_t value[4])
{
    return ((uint32_t)value[0] << 24u) |
           ((uint32_t)value[1] << 16u) |
           ((uint32_t)value[2] << 8u) |
           (uint32_t)value[3];
}

static void write_u32_be(uint8_t value[4], uint32_t number)
{
    value[0] = (uint8_t)(number >> 24u);
    value[1] = (uint8_t)(number >> 16u);
    value[2] = (uint8_t)(number >> 8u);
    value[3] = (uint8_t)number;
}

static int write_response(uint32_t status, const uint8_t *payload, uint32_t payload_bytes)
{
    uint8_t header[8];
    write_u32_be(header, status);
    write_u32_be(header + 4u, payload_bytes);
    if (write_exact(STDOUT_FILENO, header, sizeof(header)) != 0) return -1;
    return payload_bytes == 0u ? 0 : write_exact(STDOUT_FILENO, payload, payload_bytes);
}

static int parse_generation(const char *value, uint64_t *generation)
{
    char *end = NULL;
    unsigned long long parsed;
    if (value == NULL || value[0] == '\0' || generation == NULL) return 0;
    errno = 0;
    parsed = strtoull(value, &end, 10);
    if (errno != 0 || end == value || *end != '\0' || parsed == 0u) return 0;
    *generation = (uint64_t)parsed;
    return 1;
}

int main(int argc, char **argv)
{
    const char *module_path = NULL;
    const char *feature_id = NULL;
    uint64_t generation = 0u;
    struct stat metadata;
    void *library;
    void *symbol;
    duck_rcc_module_entry_v1 entry = NULL;
    duck_rcc_module_context_v1 context;
    uint8_t *request = NULL;
    uint8_t *response = NULL;
    uint32_t request_count = 0u;
    int index;

    for (index = 1; index + 1 < argc; index += 2) {
        if (strcmp(argv[index], "--module") == 0) module_path = argv[index + 1];
        else if (strcmp(argv[index], "--feature-id") == 0) feature_id = argv[index + 1];
        else if (strcmp(argv[index], "--generation") == 0) {
            if (!parse_generation(argv[index + 1], &generation)) return 64;
        } else {
            return 64;
        }
    }
    if (index != argc || module_path == NULL || feature_id == NULL ||
        feature_id[0] == '\0' || strlen(feature_id) >= 128u ||
        generation == 0u) return 64;
    {
        size_t feature_index;
        for (feature_index = 0u; feature_id[feature_index] != '\0'; ++feature_index) {
            const unsigned char value = (unsigned char)feature_id[feature_index];
            const int allowed = (value >= 'a' && value <= 'z') ||
                                (value >= '0' && value <= '9') ||
                                value == '.' || value == '_' || value == '-';
            if (!allowed) return 64;
        }
    }

    if (lstat(module_path, &metadata) != 0 || !S_ISREG(metadata.st_mode) ||
        metadata.st_size <= 0 || (uint64_t)metadata.st_size > DUCK_RCC_MODULE_FILE_MAX) {
        return 65;
    }
    library = dlopen(module_path, RTLD_NOW | RTLD_LOCAL);
    if (library == NULL) return 66;
    symbol = dlsym(library, "duck_rcc_module_v1_entry");
    if (symbol == NULL || sizeof(entry) != sizeof(symbol)) {
        (void)dlclose(library);
        return 67;
    }
    memcpy(&entry, &symbol, sizeof(entry));
    if (entry == NULL) {
        (void)dlclose(library);
        return 67;
    }

    request = (uint8_t *)malloc(DUCK_RCC_MODULE_FRAME_MAX);
    response = (uint8_t *)malloc(DUCK_RCC_MODULE_FRAME_MAX);
    if (request == NULL || response == NULL) {
        free(request);
        free(response);
        (void)dlclose(library);
        return 68;
    }

    memset(&context, 0, sizeof(context));
    context.struct_size = (uint32_t)sizeof(context);
    context.api_version = DUCK_RCC_MODULE_API_VERSION;
    context.generation = generation;
    context.feature_id = feature_id;

    for (;;) {
        uint8_t length_bytes[4];
        uint32_t request_bytes;
        size_t response_bytes = 0u;
        int read_status = read_exact(STDIN_FILENO, length_bytes, sizeof(length_bytes));
        int module_status;
        if (read_status == 0) break;
        if (read_status < 0) {
            (void)write_response(1u, NULL, 0u);
            break;
        }
        request_bytes = read_u32_be(length_bytes);
        if (request_bytes == 0u || request_bytes > DUCK_RCC_MODULE_FRAME_MAX) {
            (void)write_response(2u, NULL, 0u);
            break;
        }
        if (read_exact(STDIN_FILENO, request, request_bytes) != 1) {
            (void)write_response(3u, NULL, 0u);
            break;
        }

        memset(response, 0, DUCK_RCC_MODULE_FRAME_MAX);
        module_status = entry(&context, request, request_bytes,
                              response, DUCK_RCC_MODULE_FRAME_MAX, &response_bytes);
        if (response_bytes > DUCK_RCC_MODULE_FRAME_MAX) {
            (void)write_response(4u, NULL, 0u);
            break;
        }
        if (module_status != 0) {
            if (write_response((uint32_t)module_status, NULL, 0u) != 0) break;
        } else if (write_response(0u, response, (uint32_t)response_bytes) != 0) {
            break;
        }
        ++request_count;
        if (request_count >= DUCK_RCC_MODULE_REQUEST_LIMIT) break;
    }

    free(request);
    free(response);
    (void)dlclose(library);
    return 0;
}
