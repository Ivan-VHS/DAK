#ifndef DAK_LAYER_MATRIX_H
#define DAK_LAYER_MATRIX_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_LAYER_MATRIX_VERSION 1u
#define DAK_LAYER_LANGUAGE_CAPACITY 3u

typedef enum dak_layer_id {
    DAK_LAYER_BOOTLOADER = 1,
    DAK_LAYER_CPU_MODES_CONTEXT = 2,
    DAK_LAYER_HAL = 3,
    DAK_LAYER_MONOLITHIC_KERNEL = 4,
    DAK_LAYER_MICROKERNEL_COMPONENTS = 5,
    DAK_LAYER_SCHEDULER = 6,
    DAK_LAYER_MEMORY_MANAGER = 7,
    DAK_LAYER_SYSCALLS = 8,
    DAK_LAYER_BUS_STORAGE = 9,
    DAK_LAYER_GPU_DRIVERS = 10,
    DAK_LAYER_FILESYSTEMS = 11,
    DAK_LAYER_NETWORK_STACK = 12,
    DAK_LAYER_PROCESSES_SERVICES = 13,
    DAK_LAYER_COMPOSITOR_WINDOW_MANAGER = 14,
    DAK_LAYER_MORA_DESKTOP = 15,
    DAK_LAYER_SYSTEM_UTILITIES = 16,
    DAK_LAYER_BUILD_TEST = 17,
    DAK_LAYER_GAME_RUNTIME = 18,
    DAK_LAYER_AI_INFRASTRUCTURE = 19,
    DAK_LAYER_GPU_ABSTRACTION = 20,
    DAK_LAYER_DISPLAY_MANAGER = 21,
    DAK_LAYER_GRAPHICS_RENDERER = 22,
    DAK_LAYER_RENDERER_2D = 23,
    DAK_LAYER_RENDERER_3D = 24,
    DAK_LAYER_COMPOSITOR = 25,
    DAK_LAYER_WINDOW_MANAGER = 26,
    DAK_LAYER_DESKTOP_SHELL_MORA = 27,
    DAK_LAYER_DESKTOP_WIDGETS = 28,
    DAK_LAYER_ANIMATION_ENGINE = 29,
    DAK_LAYER_THEME_ENGINE = 30,
    DAK_LAYER_FONT_ENGINE = 31,
    DAK_LAYER_INPUT_MANAGER = 32,
    DAK_LAYER_TOUCHSCREEN_MANAGER = 33,
    DAK_LAYER_ACCESSIBILITY_ENGINE = 34,
    DAK_LAYER_NOTIFICATION_CENTER = 35,
    DAK_LAYER_SETTINGS_CENTER = 36,
    DAK_LAYER_FILE_MANAGER = 37,
    DAK_LAYER_SYSTEM_MONITOR = 38,
    DAK_LAYER_APPLICATION_LAUNCHER = 39,
    DAK_LAYER_APP_SDK = 40,
    DAK_LAYER_GUI_SCRIPTING = 41,
    DAK_LAYER_UI_AUTOMATION = 42,
    DAK_LAYER_VISUAL_EFFECTS = 43,
    DAK_LAYER_3D_DESKTOP = 44
} dak_layer_id;

typedef enum dak_layer_language {
    DAK_LAYER_LANG_NONE = 0,
    DAK_LAYER_LANG_ASSEMBLY = 1,
    DAK_LAYER_LANG_C = 2,
    DAK_LAYER_LANG_C11 = 3,
    DAK_LAYER_LANG_REAPER = 4,
    DAK_LAYER_LANG_RUST = 5,
    DAK_LAYER_LANG_CPP = 6,
    DAK_LAYER_LANG_PYTYLIKI = 7,
    DAK_LAYER_LANG_PYTHON = 8,
    DAK_LAYER_LANG_ZIG = 9,
    DAK_LAYER_LANG_ODIN = 10,
    DAK_LAYER_LANG_TYPESCRIPT = 11,
    DAK_LAYER_LANG_QML = 12,
    DAK_LAYER_LANG_DART = 13,
    DAK_LAYER_LANG_GLSL = 14,
    DAK_LAYER_LANG_LUA = 15,
    DAK_LAYER_LANG_CSHARP = 16
} dak_layer_language;

typedef enum dak_layer_maturity {
    DAK_LAYER_MATURITY_UNASSESSED = 0,
    DAK_LAYER_MATURITY_SPECIFIED = 1,
    DAK_LAYER_MATURITY_SOURCE_PRESENT = 2,
    DAK_LAYER_MATURITY_CONTRACT_TESTED = 3,
    DAK_LAYER_MATURITY_INTEGRATED = 4,
    DAK_LAYER_MATURITY_TARGET_TESTED = 5,
    DAK_LAYER_MATURITY_HARDWARE_QUALIFIED = 6
} dak_layer_maturity;

typedef enum dak_layer_matrix_status {
    DAK_LAYER_MATRIX_OK = 0,
    DAK_LAYER_MATRIX_INVALID_ARGUMENT = -1,
    DAK_LAYER_MATRIX_UNKNOWN_LAYER = -2,
    DAK_LAYER_MATRIX_UNKNOWN_EVIDENCE = -3
} dak_layer_matrix_status;

enum {
    DAK_LAYER_EVIDENCE_SOURCE = UINT32_C(1) << 0,
    DAK_LAYER_EVIDENCE_CONTRACT = UINT32_C(1) << 1,
    DAK_LAYER_EVIDENCE_BUILD = UINT32_C(1) << 2,
    DAK_LAYER_EVIDENCE_TEST = UINT32_C(1) << 3,
    DAK_LAYER_EVIDENCE_ABI = UINT32_C(1) << 4,
    DAK_LAYER_EVIDENCE_TARGET = UINT32_C(1) << 5,
    DAK_LAYER_EVIDENCE_HARDWARE = UINT32_C(1) << 6,
    DAK_LAYER_EVIDENCE_SAFETY = UINT32_C(1) << 7
};

#define DAK_LAYER_EVIDENCE_KNOWN_MASK UINT32_C(0x000000ff)
#define DAK_LAYER_INTEGRATION_GATE_MASK ( \
    DAK_LAYER_EVIDENCE_SOURCE | DAK_LAYER_EVIDENCE_CONTRACT | \
    DAK_LAYER_EVIDENCE_BUILD | DAK_LAYER_EVIDENCE_TEST | \
    DAK_LAYER_EVIDENCE_ABI | DAK_LAYER_EVIDENCE_SAFETY)
#define DAK_LAYER_TARGET_GATE_MASK ( \
    DAK_LAYER_INTEGRATION_GATE_MASK | DAK_LAYER_EVIDENCE_TARGET)

typedef struct dak_layer_profile_v1 {
    uint32_t struct_size;
    uint32_t version;
    dak_layer_id id;
    const char *name;
    dak_layer_language primary[DAK_LAYER_LANGUAGE_CAPACITY];
    uint8_t primary_count;
    dak_layer_language additional[DAK_LAYER_LANGUAGE_CAPACITY];
    uint8_t additional_count;
    uint8_t physical_hardware_required;
    uint8_t reserved[2];
    uint32_t integration_gate_mask;
    uint32_t target_gate_mask;
} dak_layer_profile_v1;

typedef struct dak_layer_assessment_v1 {
    uint32_t struct_size;
    uint32_t version;
    dak_layer_id id;
    dak_layer_maturity maturity;
    uint32_t evidence;
    uint32_t missing_integration_evidence;
    uint32_t missing_target_evidence;
    uint32_t missing_hardware_evidence;
} dak_layer_assessment_v1;

size_t dak_layer_matrix_count(void);
const dak_layer_profile_v1 *dak_layer_matrix_get(dak_layer_id id);
const char *dak_layer_language_name(dak_layer_language language);
const char *dak_layer_maturity_name(dak_layer_maturity maturity);

/*
 * This is an evidence classifier, not an authority source. Callers must supply
 * evidence produced by trusted build/test infrastructure. A file's presence,
 * a manifest entry or a successful host-only policy test cannot stand in for
 * a target or physical-hardware result.
 */
dak_layer_matrix_status dak_layer_matrix_assess(
    dak_layer_id id,
    uint32_t evidence,
    dak_layer_assessment_v1 *assessment
);

#ifdef __cplusplus
}
#endif

#endif
