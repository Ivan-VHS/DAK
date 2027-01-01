#ifndef DAK_PLATFORM_LANGUAGE_STACK_H
#define DAK_PLATFORM_LANGUAGE_STACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_LANGUAGE_STACK_ABI_VERSION 1U
#define DUCK_LANGUAGE_STACK_LAYER_COUNT 19U
#define DUCK_LANGUAGE_STACK_MAX_LAYERS 32U

/*
 * Language identifiers are bit flags so a layer can intentionally have more
 * than one primary implementation language. C and C11 are separate entries:
 * C means a target-approved C dialect; C11 means strict ISO C11.
 */
enum DuckLanguageMask {
    DUCK_LANG_ASSEMBLY = 1U << 0,
    DUCK_LANG_C        = 1U << 1,
    DUCK_LANG_C11      = 1U << 2,
    DUCK_LANG_REAPER   = 1U << 3,
    DUCK_LANG_RUST     = 1U << 4,
    DUCK_LANG_CPP      = 1U << 5,
    DUCK_LANG_PYTYLIKI = 1U << 6,
    DUCK_LANG_PYTHON   = 1U << 7
};

#define DUCK_LANG_ALL_MASK ( \
    DUCK_LANG_ASSEMBLY | DUCK_LANG_C | DUCK_LANG_C11 | DUCK_LANG_REAPER | \
    DUCK_LANG_RUST | DUCK_LANG_CPP | DUCK_LANG_PYTYLIKI | DUCK_LANG_PYTHON)

typedef enum DuckLayerId {
    DUCK_LAYER_BOOTLOADER = 1,
    DUCK_LAYER_CPU_CONTEXT,
    DUCK_LAYER_HAL,
    DUCK_LAYER_MONOLITHIC_KERNEL,
    DUCK_LAYER_MICROKERNEL_COMPONENTS,
    DUCK_LAYER_SCHEDULER,
    DUCK_LAYER_MEMORY_MANAGER,
    DUCK_LAYER_SYSCALLS,
    DUCK_LAYER_DEVICE_BUSES,
    DUCK_LAYER_GPU_DRIVERS,
    DUCK_LAYER_FILESYSTEMS,
    DUCK_LAYER_NETWORK_STACK,
    DUCK_LAYER_PROCESSES_SERVICES,
    DUCK_LAYER_COMPOSITOR_WM,
    DUCK_LAYER_MORA_DESKTOP,
    DUCK_LAYER_SYSTEM_UTILITIES,
    DUCK_LAYER_BUILD_TEST,
    DUCK_LAYER_GAME_RUNTIME,
    DUCK_LAYER_AI_INFRASTRUCTURE
} DuckLayerId;

typedef enum DuckLayerMaturity {
    DUCK_LAYER_SPECIFIED = 1,
    DUCK_LAYER_POLICY_IMPLEMENTED = 2,
    DUCK_LAYER_HOST_TESTED = 3,
    DUCK_LAYER_BUILD_INTEGRATED = 4,
    DUCK_LAYER_HARDWARE_QUALIFIED = 5,
    DUCK_LAYER_RELEASE_VERIFIED = 6
} DuckLayerMaturity;

typedef struct DuckLayerDescriptorV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t layer_id;
    uint32_t primary_languages;
    uint32_t additional_languages;
    uint32_t maturity;
    const char *name;
    const char *evidence;
    const char *qualification_gate;
} DuckLayerDescriptorV1;

/* Returns the immutable, statically allocated language/layer catalogue. */
size_t duck_language_stack_count(void);
const DuckLayerDescriptorV1 *duck_language_stack_at(size_t index);
const DuckLayerDescriptorV1 *duck_language_stack_find(uint32_t layer_id);

/* Validate caller-supplied catalogues before consuming their descriptors. */
bool duck_language_stack_validate(
    const DuckLayerDescriptorV1 *layers,
    size_t layer_count
);

/* Validate the canonical catalogue, including all 19 required layer IDs. */
bool duck_language_stack_validate_current(void);

const char *duck_language_name(uint32_t language_mask);
const char *duck_layer_maturity_name(uint32_t maturity);

/* Only qualified/release-verified entries may claim physical hardware support. */
bool duck_layer_is_hardware_qualified(const DuckLayerDescriptorV1 *layer);

#ifdef __cplusplus
}
#endif

#endif
