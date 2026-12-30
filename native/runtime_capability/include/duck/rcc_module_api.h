#ifndef DUCK_RCC_MODULE_API_H
#define DUCK_RCC_MODULE_API_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_RCC_MODULE_API_VERSION 1u
#define DUCK_RCC_MODULE_FRAME_MAX (1024u * 1024u)

#if defined(_WIN32)
#define DUCK_RCC_MODULE_EXPORT __declspec(dllexport)
#else
#define DUCK_RCC_MODULE_EXPORT __attribute__((visibility("default")))
#endif

typedef struct duck_rcc_module_context_v1 {
    uint32_t struct_size;
    uint32_t api_version;
    uint64_t generation;
    const char *feature_id;
} duck_rcc_module_context_v1;

/*
 * Plugin ABI: one bounded request and response per call. The worker process
 * owns stdin/stdout framing; the module receives no OS handles, capabilities,
 * filesystem paths or device pointers.
 */
typedef int (*duck_rcc_module_entry_v1)(
    const duck_rcc_module_context_v1 *context,
    const uint8_t *request,
    size_t request_bytes,
    uint8_t *response,
    size_t response_capacity,
    size_t *response_bytes
);

DUCK_RCC_MODULE_EXPORT int duck_rcc_module_v1_entry(
    const duck_rcc_module_context_v1 *context,
    const uint8_t *request,
    size_t request_bytes,
    uint8_t *response,
    size_t response_capacity,
    size_t *response_bytes
);

#ifdef __cplusplus
}
#endif
#endif
