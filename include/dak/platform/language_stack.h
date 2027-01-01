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
#define DUCK_LANGUAGE_STACK_DESKTOP_COUNT 25U
#define DUCK_LANGUAGE_STACK_TOTAL_COUNT \
    (DUCK_LANGUAGE_STACK_LAYER_COUNT + DUCK_LANGUAGE_STACK_DESKTOP_COUNT)
#define DUCK_LANGUAGE_STACK_MAX_LAYERS 64U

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
    DUCK_LANG_PYTYLIKI   = 1U << 6,
    DUCK_LANG_PYTHON     = 1U << 7,
    DUCK_LANG_TYPESCRIPT = 1U << 8,
    DUCK_LANG_QML        = 1U << 9,
    DUCK_LANG_CSHARP     = 1U << 10,
    DUCK_LANG_ZIG        = 1U << 11,
    DUCK_LANG_ODIN       = 1U << 12,
    DUCK_LANG_DART       = 1U << 13,
    DUCK_LANG_LUA        = 1U << 14,
    DUCK_LANG_GLSL       = 1U << 15
};

#define DUCK_LANG_ALL_MASK ( \
    DUCK_LANG_ASSEMBLY | DUCK_LANG_C | DUCK_LANG_C11 | DUCK_LANG_REAPER | \
    DUCK_LANG_RUST | DUCK_LANG_CPP | DUCK_LANG_PYTYLIKI | DUCK_LANG_PYTHON | \
    DUCK_LANG_TYPESCRIPT | DUCK_LANG_QML | DUCK_LANG_CSHARP | DUCK_LANG_ZIG | \
    DUCK_LANG_ODIN | DUCK_LANG_DART | DUCK_LANG_LUA | DUCK_LANG_GLSL)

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
    DUCK_LAYER_AI_INFRASTRUCTURE,
    DUCK_LAYER_GPU_ABSTRACTION,
    DUCK_LAYER_DISPLAY_MANAGER,
    DUCK_LAYER_GRAPHICS_RENDERER,
    DUCK_LAYER_RENDERER_2D,
    DUCK_LAYER_RENDERER_3D,
    DUCK_LAYER_COMPOSITOR,
    DUCK_LAYER_WINDOW_MANAGER,
    DUCK_LAYER_MORA_SHELL,
    DUCK_LAYER_DESKTOP_WIDGETS,
    DUCK_LAYER_ANIMATION_ENGINE,
    DUCK_LAYER_THEME_ENGINE,
    DUCK_LAYER_FONT_ENGINE,
    DUCK_LAYER_INPUT_MANAGER,
    DUCK_LAYER_TOUCHSCREEN_MANAGER,
    DUCK_LAYER_ACCESSIBILITY_ENGINE,
    DUCK_LAYER_NOTIFICATION_CENTER,
    DUCK_LAYER_SETTINGS_CENTER,
    DUCK_LAYER_FILE_MANAGER,
    DUCK_LAYER_SYSTEM_MONITOR,
    DUCK_LAYER_APPLICATION_LAUNCHER,
    DUCK_LAYER_APP_SDK,
    DUCK_LAYER_GUI_SCRIPTING,
    DUCK_LAYER_UI_AUTOMATION,
    DUCK_LAYER_VISUAL_EFFECTS,
    DUCK_LAYER_DESKTOP_3D
} DuckLayerId;

/* Stable IDs 20-44 extend the original 19 OS-layer IDs without changing their values. */
typedef enum DuckDesktopSubsystemId {
    DUCK_DESKTOP_GPU_ABSTRACTION = 20,
    DUCK_DESKTOP_DISPLAY_MANAGER,
    DUCK_DESKTOP_GRAPHICS_RENDERER,
    DUCK_DESKTOP_RENDER_2D,
    DUCK_DESKTOP_RENDER_3D,
    DUCK_DESKTOP_COMPOSITOR,
    DUCK_DESKTOP_WINDOW_MANAGER,
    DUCK_DESKTOP_MORA_SHELL,
    DUCK_DESKTOP_WIDGETS,
    DUCK_DESKTOP_ANIMATION_ENGINE,
    DUCK_DESKTOP_THEME_ENGINE,
    DUCK_DESKTOP_FONT_ENGINE,
    DUCK_DESKTOP_INPUT_MANAGER,
    DUCK_DESKTOP_TOUCHSCREEN_MANAGER,
    DUCK_DESKTOP_ACCESSIBILITY_ENGINE,
    DUCK_DESKTOP_NOTIFICATION_CENTER,
    DUCK_DESKTOP_SETTINGS_CENTER,
    DUCK_DESKTOP_FILE_MANAGER,
    DUCK_DESKTOP_SYSTEM_MONITOR,
    DUCK_DESKTOP_APPLICATION_LAUNCHER,
    DUCK_DESKTOP_APP_SDK,
    DUCK_DESKTOP_GUI_SCRIPTING,
    DUCK_DESKTOP_UI_AUTOMATION,
    DUCK_DESKTOP_VISUAL_EFFECTS,
    DUCK_DESKTOP_3D_DESKTOP
} DuckDesktopSubsystemId;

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

/* Validate the original 19 OS layers; IDs and this API remain ABI-stable. */
bool duck_language_stack_validate_current(void);

/* The 25 graphics/desktop entries use stable IDs 20-44. */
size_t duck_desktop_stack_count(void);
const DuckLayerDescriptorV1 *duck_desktop_stack_at(size_t index);
const DuckLayerDescriptorV1 *duck_desktop_stack_find(uint32_t subsystem_id);
bool duck_desktop_stack_validate_current(void);

/* Validate both catalogues and their complete, non-overlapping ID ranges. */
bool duck_language_stack_validate_all(void);

const char *duck_language_name(uint32_t language_mask);
const char *duck_layer_maturity_name(uint32_t maturity);

/* Only qualified/release-verified entries may claim physical hardware support. */
bool duck_layer_is_hardware_qualified(const DuckLayerDescriptorV1 *layer);

#ifdef __cplusplus
}
#endif

#endif
