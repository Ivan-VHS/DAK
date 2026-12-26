#include "layer_matrix.h"

#include <string.h>

#define PROFILE(layer_id, label, p1, p2, p3, pc, a1, a2, a3, ac, hw) \
    { \
        (uint32_t)sizeof(dak_layer_profile_v1), DAK_LAYER_MATRIX_VERSION, \
        (layer_id), (label), \
        {(p1), (p2), (p3)}, (pc), \
        {(a1), (a2), (a3)}, (ac), (hw), {0u, 0u}, \
        DAK_LAYER_INTEGRATION_GATE_MASK, DAK_LAYER_TARGET_GATE_MASK \
    }

static const dak_layer_profile_v1 layer_profiles[] = {
    PROFILE(DAK_LAYER_BOOTLOADER, "Bootloader",
        DAK_LAYER_LANG_ASSEMBLY, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_C, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_CPU_MODES_CONTEXT, "CPU modes and context switching",
        DAK_LAYER_LANG_ASSEMBLY, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_HAL, "Hardware abstraction layer",
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_MONOLITHIC_KERNEL, "Monolithic kernel",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_MICROKERNEL_COMPONENTS, "Microkernel components",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_SCHEDULER, "Scheduler",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_MEMORY_MANAGER, "Memory manager",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_ASSEMBLY, DAK_LAYER_LANG_NONE, 2u, 1u),
    PROFILE(DAK_LAYER_SYSCALLS, "System calls",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_ASSEMBLY, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_BUS_STORAGE, "USB, PCIe and NVMe",
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 2u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_GPU_DRIVERS, "GPU drivers",
        DAK_LAYER_LANG_C, DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 2u,
        DAK_LAYER_LANG_ASSEMBLY, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_FILESYSTEMS, "Filesystems",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_NETWORK_STACK, "Network stack",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 2u,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_PROCESSES_SERVICES, "Processes and services",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 2u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_COMPOSITOR_WINDOW_MANAGER, "Compositor and window manager",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_MORA_DESKTOP, "Mora Desktop",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_SYSTEM_UTILITIES, "System utilities",
        DAK_LAYER_LANG_PYTYLIKI, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_BUILD_TEST, "Build and test",
        DAK_LAYER_LANG_PYTYLIKI, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_PYTHON, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_GAME_RUNTIME, "Game runtime",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_AI_INFRASTRUCTURE, "AI infrastructure",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, 2u,
        DAK_LAYER_LANG_PYTHON, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),

    /* Detailed Mora and graphics modules; IDs 20-44 extend the original ABI. */
    PROFILE(DAK_LAYER_GPU_ABSTRACTION, "GPU abstraction layer",
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, 2u, 1u),
    PROFILE(DAK_LAYER_DISPLAY_MANAGER, "Display manager",
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_GRAPHICS_RENDERER, "Graphics renderer",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_ZIG, DAK_LAYER_LANG_NONE, 2u, 1u),
    PROFILE(DAK_LAYER_RENDERER_2D, "2D rendering engine",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_RENDERER_3D, "3D rendering engine",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_ODIN, DAK_LAYER_LANG_NONE, 2u, 1u),
    PROFILE(DAK_LAYER_COMPOSITOR, "Compositor",
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, 2u, 1u),
    PROFILE(DAK_LAYER_WINDOW_MANAGER, "Window manager",
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 2u, 0u),
    PROFILE(DAK_LAYER_MORA_SHELL, "Mora desktop shell",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_TYPESCRIPT, DAK_LAYER_LANG_NONE, 2u, 0u),
    PROFILE(DAK_LAYER_DESKTOP_WIDGETS, "Desktop widgets",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_QML, DAK_LAYER_LANG_NONE, 2u, 0u),
    PROFILE(DAK_LAYER_ANIMATION_ENGINE, "Animation engine",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_DART, DAK_LAYER_LANG_NONE, 2u, 0u),
    PROFILE(DAK_LAYER_THEME_ENGINE, "Theme engine",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_TYPESCRIPT, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_FONT_ENGINE, "Font engine",
        DAK_LAYER_LANG_C, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_INPUT_MANAGER, "Input manager",
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_TOUCHSCREEN_MANAGER, "Touchscreen manager",
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_ACCESSIBILITY_ENGINE, "Accessibility engine",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_NOTIFICATION_CENTER, "Notification center",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_SETTINGS_CENTER, "Settings center",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CSHARP, DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 2u, 0u),
    PROFILE(DAK_LAYER_FILE_MANAGER, "File manager",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_SYSTEM_MONITOR, "System monitor",
        DAK_LAYER_LANG_C11, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 1u),
    PROFILE(DAK_LAYER_APPLICATION_LAUNCHER, "Application launcher",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_APP_SDK, "App SDK",
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_C, DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, 2u, 0u),
    PROFILE(DAK_LAYER_GUI_SCRIPTING, "GUI scripting",
        DAK_LAYER_LANG_LUA, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_UI_AUTOMATION, "UI automation",
        DAK_LAYER_LANG_PYTHON, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_REAPER, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u, 0u),
    PROFILE(DAK_LAYER_VISUAL_EFFECTS, "Visual effects",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_GLSL, DAK_LAYER_LANG_ODIN, DAK_LAYER_LANG_NONE, 2u, 1u),
    PROFILE(DAK_LAYER_3D_DESKTOP, "3D desktop",
        DAK_LAYER_LANG_CPP, DAK_LAYER_LANG_NONE, DAK_LAYER_LANG_NONE, 1u,
        DAK_LAYER_LANG_RUST, DAK_LAYER_LANG_ODIN, DAK_LAYER_LANG_NONE, 2u, 1u)
};

size_t dak_layer_matrix_count(void) {
    return sizeof(layer_profiles) / sizeof(layer_profiles[0]);
}

const dak_layer_profile_v1 *dak_layer_matrix_get(dak_layer_id id) {
    for (size_t index = 0u; index < dak_layer_matrix_count(); ++index) {
        if (layer_profiles[index].id == id) {
            return &layer_profiles[index];
        }
    }
    return NULL;
}

const char *dak_layer_language_name(dak_layer_language language) {
    switch (language) {
        case DAK_LAYER_LANG_ASSEMBLY: return "Assembly";
        case DAK_LAYER_LANG_C: return "C";
        case DAK_LAYER_LANG_C11: return "C11";
        case DAK_LAYER_LANG_REAPER: return "Reaper";
        case DAK_LAYER_LANG_RUST: return "Rust";
        case DAK_LAYER_LANG_CPP: return "C++";
        case DAK_LAYER_LANG_PYTYLIKI: return "Pytyliki";
        case DAK_LAYER_LANG_PYTHON: return "Python";
        case DAK_LAYER_LANG_ZIG: return "Zig";
        case DAK_LAYER_LANG_ODIN: return "Odin";
        case DAK_LAYER_LANG_QML: return "QML";
        case DAK_LAYER_LANG_DART: return "Dart";
        case DAK_LAYER_LANG_TYPESCRIPT: return "TypeScript";
        case DAK_LAYER_LANG_GLSL: return "GLSL";
        case DAK_LAYER_LANG_CSHARP: return "C#";
        case DAK_LAYER_LANG_LUA: return "Lua";
        case DAK_LAYER_LANG_NONE: return "None";
        default: return "Unknown";
    }
}

const char *dak_layer_maturity_name(dak_layer_maturity maturity) {
    switch (maturity) {
        case DAK_LAYER_MATURITY_UNASSESSED: return "unassessed";
        case DAK_LAYER_MATURITY_SPECIFIED: return "specified";
        case DAK_LAYER_MATURITY_SOURCE_PRESENT: return "source-present";
        case DAK_LAYER_MATURITY_CONTRACT_TESTED: return "contract-tested";
        case DAK_LAYER_MATURITY_INTEGRATED: return "integrated";
        case DAK_LAYER_MATURITY_TARGET_TESTED: return "target-tested";
        case DAK_LAYER_MATURITY_HARDWARE_QUALIFIED: return "hardware-qualified";
        default: return "unknown";
    }
}

dak_layer_matrix_status dak_layer_matrix_assess(
    dak_layer_id id,
    uint32_t evidence,
    dak_layer_assessment_v1 *assessment
) {
    if (assessment == NULL) {
        return DAK_LAYER_MATRIX_INVALID_ARGUMENT;
    }

    (void)memset(assessment, 0, sizeof(*assessment));
    assessment->struct_size = (uint32_t)sizeof(*assessment);
    assessment->version = DAK_LAYER_MATRIX_VERSION;
    assessment->id = id;
    assessment->maturity = DAK_LAYER_MATURITY_UNASSESSED;

    if ((evidence & (uint32_t)~DAK_LAYER_EVIDENCE_KNOWN_MASK) != 0u) {
        return DAK_LAYER_MATRIX_UNKNOWN_EVIDENCE;
    }

    const dak_layer_profile_v1 *profile = dak_layer_matrix_get(id);
    if (profile == NULL) {
        return DAK_LAYER_MATRIX_UNKNOWN_LAYER;
    }

    assessment->evidence = evidence;
    assessment->missing_integration_evidence =
        profile->integration_gate_mask & (uint32_t)~evidence;
    assessment->missing_target_evidence =
        profile->target_gate_mask & (uint32_t)~evidence;
    assessment->missing_hardware_evidence =
        profile->physical_hardware_required != 0u &&
        (evidence & DAK_LAYER_EVIDENCE_HARDWARE) == 0u
            ? DAK_LAYER_EVIDENCE_HARDWARE : 0u;

    if ((evidence & DAK_LAYER_EVIDENCE_SOURCE) != 0u) {
        assessment->maturity = DAK_LAYER_MATURITY_SOURCE_PRESENT;
    } else {
        assessment->maturity = DAK_LAYER_MATURITY_SPECIFIED;
    }

    const uint32_t contract_gate = DAK_LAYER_EVIDENCE_SOURCE |
        DAK_LAYER_EVIDENCE_CONTRACT | DAK_LAYER_EVIDENCE_BUILD |
        DAK_LAYER_EVIDENCE_TEST;
    if ((evidence & contract_gate) == contract_gate) {
        assessment->maturity = DAK_LAYER_MATURITY_CONTRACT_TESTED;
    }

    if (assessment->missing_integration_evidence == 0u) {
        assessment->maturity = DAK_LAYER_MATURITY_INTEGRATED;
    }

    if (assessment->missing_target_evidence == 0u) {
        assessment->maturity = DAK_LAYER_MATURITY_TARGET_TESTED;
    }

    if (profile->physical_hardware_required != 0u &&
        assessment->missing_target_evidence == 0u &&
        assessment->missing_hardware_evidence == 0u) {
        assessment->maturity = DAK_LAYER_MATURITY_HARDWARE_QUALIFIED;
    }

    return DAK_LAYER_MATRIX_OK;
}
