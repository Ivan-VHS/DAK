#ifndef DAK_RUNTIME_CAPABILITY_H
#define DAK_RUNTIME_CAPABILITY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_RCC_ABI_MAJOR 1u
#define DUCK_RCC_ABI_MINOR 0u
#define DUCK_RCC_MAX_SETTINGS 16u
#define DUCK_RCC_TEXT_MAX 160u

#if defined(_WIN32)
# define DUCK_RCC_EXPORT __declspec(dllexport)
#else
# define DUCK_RCC_EXPORT __attribute__((visibility("default")))
#endif

typedef enum duck_rcc_layer {
    DUCK_RCC_LAYER_KERNEL = 0,
    DUCK_RCC_LAYER_DRIVER = 1,
    DUCK_RCC_LAYER_SERVICE = 2,
    DUCK_RCC_LAYER_SHELL = 3,
    DUCK_RCC_LAYER_APPLICATION = 4,
    DUCK_RCC_LAYER_GAME = 5,
    DUCK_RCC_LAYER_SDK = 6
} duck_rcc_layer;

typedef enum duck_rcc_risk {
    DUCK_RCC_RISK_LOW = 0,
    DUCK_RCC_RISK_MEDIUM = 1,
    DUCK_RCC_RISK_HIGH = 2,
    DUCK_RCC_RISK_CRITICAL = 3
} duck_rcc_risk;

typedef enum duck_rcc_setting_kind {
    DUCK_RCC_SETTING_TOGGLE = 1,
    DUCK_RCC_SETTING_CHOICE = 2,
    DUCK_RCC_SETTING_INTEGER = 3
} duck_rcc_setting_kind;

typedef struct duck_rcc_setting_v1 {
    const char *id;
    const char *title;
    const char *description;
    const char *default_value;
    const char *options;
    const char *required_capability;
    uint32_t kind;
    int32_t minimum;
    int32_t maximum;
    int32_t step;
} duck_rcc_setting_v1;

typedef struct duck_rcc_extension_v1 {
    uint32_t abi_major;
    uint32_t abi_minor;
    uint32_t setting_count;
    const char *extension_id;
    const char *display_name;
    const duck_rcc_setting_v1 *settings;
} duck_rcc_extension_v1;

typedef const duck_rcc_extension_v1 *(*duck_rcc_extension_entry_fn)(void);

/* Generate a reviewed C11 module source; no network or shell is involved. */
int duck_rcc_generate_headphones_source(char *output, size_t capacity,
                                        size_t *written);

/* Validate untrusted module metadata before any UI is modified. */
int duck_rcc_validate_extension(const duck_rcc_extension_v1 *extension,
                                char *error, size_t error_capacity);

/* Generic policy gate: hot activation is for bounded user-space extensions. */
int duck_rcc_allows_user_hot_activation(duck_rcc_layer layer,
                                        duck_rcc_risk risk,
                                        int requires_reboot,
                                        uint64_t requested_permissions);

#ifdef __cplusplus
}
#endif

#endif
