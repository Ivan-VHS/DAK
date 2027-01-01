#include "platform_support.h"

#include <string.h>

#define LANG_BIT(language) DAK_LANGUAGE_BIT(language)
#define ARCH_X86 DAK_ARCH_MASK_X86_64
#define ARCH_PORTABLE (DAK_ARCH_MASK_X86_64 | DAK_ARCH_MASK_E2K)

static const dak_component_spec_v1 component_specs[] = {
    {DAK_COMPONENT_BOOTLOADER, DAK_DOMAIN_BOOT, DAK_LANGUAGE_ASSEMBLY,
     LANG_BIT(DAK_LANGUAGE_C), ARCH_X86, 1u, "Bootloader"},
    {DAK_COMPONENT_CPU_CONTEXT, DAK_DOMAIN_KERNEL, DAK_LANGUAGE_ASSEMBLY,
     LANG_BIT(DAK_LANGUAGE_REAPER), ARCH_X86, 1u, "CPU modes and context switching"},
    {DAK_COMPONENT_HAL, DAK_DOMAIN_KERNEL, DAK_LANGUAGE_C11,
     LANG_BIT(DAK_LANGUAGE_REAPER), ARCH_PORTABLE, 1u, "Hardware abstraction layer"},
    {DAK_COMPONENT_MONOLITHIC_KERNEL, DAK_DOMAIN_KERNEL, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_C11), ARCH_PORTABLE, 1u, "Monolithic kernel"},
    {DAK_COMPONENT_MICROKERNEL_PARTS, DAK_DOMAIN_KERNEL, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_RUST), ARCH_PORTABLE, 1u, "Microkernel components"},
    {DAK_COMPONENT_SCHEDULER, DAK_DOMAIN_KERNEL, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_C11), ARCH_PORTABLE, 1u, "Scheduler"},
    {DAK_COMPONENT_MEMORY_MANAGER, DAK_DOMAIN_KERNEL, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_C11) | LANG_BIT(DAK_LANGUAGE_ASSEMBLY), ARCH_PORTABLE, 1u, "Memory manager"},
    {DAK_COMPONENT_SYSCALLS, DAK_DOMAIN_KERNEL, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_ASSEMBLY), ARCH_X86, 1u, "System calls"},
    {DAK_COMPONENT_USB_PCIE_NVME, DAK_DOMAIN_DRIVER, DAK_LANGUAGE_C11,
     LANG_BIT(DAK_LANGUAGE_RUST) | LANG_BIT(DAK_LANGUAGE_REAPER), ARCH_PORTABLE, 1u, "USB, PCIe and NVMe"},
    {DAK_COMPONENT_GPU_DRIVERS, DAK_DOMAIN_DRIVER, DAK_LANGUAGE_C,
     LANG_BIT(DAK_LANGUAGE_RUST) | LANG_BIT(DAK_LANGUAGE_ASSEMBLY), ARCH_PORTABLE, 1u, "GPU drivers"},
    {DAK_COMPONENT_FILESYSTEMS, DAK_DOMAIN_KERNEL, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_C11), ARCH_PORTABLE, 1u, "Filesystems"},
    {DAK_COMPONENT_NETWORK_STACK, DAK_DOMAIN_KERNEL, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_RUST) | LANG_BIT(DAK_LANGUAGE_C11), ARCH_PORTABLE, 1u, "Network stack"},
    {DAK_COMPONENT_PROCESSES_SERVICES, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_RUST) | LANG_BIT(DAK_LANGUAGE_CPP), ARCH_PORTABLE, 1u, "Processes and services"},
    {DAK_COMPONENT_COMPOSITOR, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_RUST,
     LANG_BIT(DAK_LANGUAGE_CPP) | LANG_BIT(DAK_LANGUAGE_C11), ARCH_PORTABLE, 1u, "Compositor"},
    {DAK_COMPONENT_WINDOW_MANAGER, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_RUST,
     LANG_BIT(DAK_LANGUAGE_REAPER) | LANG_BIT(DAK_LANGUAGE_CPP), ARCH_PORTABLE, 1u, "Window manager"},
    {DAK_COMPONENT_MORA_DESKTOP, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_REAPER), ARCH_PORTABLE, 1u, "Mora desktop"},
    {DAK_COMPONENT_SYSTEM_UTILITIES, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_PYTYLIKI,
     LANG_BIT(DAK_LANGUAGE_REAPER), ARCH_PORTABLE, 1u, "System utilities"},
    {DAK_COMPONENT_BUILD_TEST, DAK_DOMAIN_HOST_TOOLING, DAK_LANGUAGE_PYTYLIKI,
     LANG_BIT(DAK_LANGUAGE_PYTHON), ARCH_PORTABLE, 1u, "Build and test orchestration"},
    {DAK_COMPONENT_GAME_RUNTIME, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_RUST), ARCH_PORTABLE, 1u, "Game runtime"},
    {DAK_COMPONENT_AI_INFRASTRUCTURE, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_RUST) | LANG_BIT(DAK_LANGUAGE_PYTHON), ARCH_PORTABLE, 1u, "AI infrastructure"},
    {DAK_COMPONENT_GPU_ABSTRACTION, DAK_DOMAIN_DRIVER, DAK_LANGUAGE_C11,
     LANG_BIT(DAK_LANGUAGE_CPP) | LANG_BIT(DAK_LANGUAGE_REAPER), ARCH_PORTABLE, 1u, "GPU abstraction layer"},
    {DAK_COMPONENT_DISPLAY_MANAGER, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_RUST,
     LANG_BIT(DAK_LANGUAGE_C11), ARCH_PORTABLE, 1u, "Display manager"},
    {DAK_COMPONENT_GRAPHICS_RENDERER, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_RUST) | LANG_BIT(DAK_LANGUAGE_ZIG), ARCH_PORTABLE, 1u, "Graphics renderer"},
    {DAK_COMPONENT_RENDERER_2D, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_RUST), ARCH_PORTABLE, 1u, "2D rendering engine"},
    {DAK_COMPONENT_RENDERER_3D, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_RUST) | LANG_BIT(DAK_LANGUAGE_ODIN), ARCH_PORTABLE, 1u, "3D rendering engine"},
    {DAK_COMPONENT_MORA_SHELL, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_CPP) | LANG_BIT(DAK_LANGUAGE_TYPESCRIPT), ARCH_PORTABLE, 1u, "Mora desktop shell"},
    {DAK_COMPONENT_DESKTOP_WIDGETS, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_REAPER) | LANG_BIT(DAK_LANGUAGE_QML), ARCH_PORTABLE, 1u, "Desktop widgets"},
    {DAK_COMPONENT_ANIMATION_ENGINE, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_RUST) | LANG_BIT(DAK_LANGUAGE_DART), ARCH_PORTABLE, 1u, "Animation engine"},
    {DAK_COMPONENT_THEME_ENGINE, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_TYPESCRIPT), ARCH_PORTABLE, 1u, "Theme engine"},
    {DAK_COMPONENT_FONT_ENGINE, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_C,
     LANG_BIT(DAK_LANGUAGE_CPP), ARCH_PORTABLE, 1u, "Font engine"},
    {DAK_COMPONENT_INPUT_MANAGER, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_C11,
     LANG_BIT(DAK_LANGUAGE_RUST), ARCH_PORTABLE, 1u, "Input manager"},
    {DAK_COMPONENT_TOUCHSCREEN_MANAGER, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_C11,
     LANG_BIT(DAK_LANGUAGE_RUST), ARCH_PORTABLE, 1u, "Touchscreen manager"},
    {DAK_COMPONENT_ACCESSIBILITY_ENGINE, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_RUST), ARCH_PORTABLE, 1u, "Accessibility engine"},
    {DAK_COMPONENT_NOTIFICATION_CENTER, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_CPP), ARCH_PORTABLE, 1u, "Notification center"},
    {DAK_COMPONENT_SETTINGS_CENTER, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_CSHARP) | LANG_BIT(DAK_LANGUAGE_CPP), ARCH_PORTABLE, 1u, "Settings center"},
    {DAK_COMPONENT_FILE_MANAGER, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_REAPER), ARCH_PORTABLE, 1u, "File manager"},
    {DAK_COMPONENT_SYSTEM_MONITOR, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_C11,
     LANG_BIT(DAK_LANGUAGE_RUST), ARCH_PORTABLE, 1u, "System monitor"},
    {DAK_COMPONENT_APPLICATION_LAUNCHER, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_CPP), ARCH_PORTABLE, 1u, "Application launcher"},
    {DAK_COMPONENT_APP_SDK, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_REAPER,
     LANG_BIT(DAK_LANGUAGE_C) | LANG_BIT(DAK_LANGUAGE_CPP), ARCH_PORTABLE, 1u, "Application SDK"},
    {DAK_COMPONENT_GUI_SCRIPTING, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_LUA,
     LANG_BIT(DAK_LANGUAGE_REAPER), ARCH_PORTABLE, 1u, "GUI scripting"},
    {DAK_COMPONENT_UI_AUTOMATION, DAK_DOMAIN_HOST_TOOLING, DAK_LANGUAGE_PYTHON,
     LANG_BIT(DAK_LANGUAGE_REAPER), ARCH_PORTABLE, 1u, "UI automation"},
    {DAK_COMPONENT_VISUAL_EFFECTS, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_GLSL) | LANG_BIT(DAK_LANGUAGE_ODIN), ARCH_PORTABLE, 1u, "Visual effects"},
    {DAK_COMPONENT_3D_DESKTOP, DAK_DOMAIN_USERSPACE, DAK_LANGUAGE_CPP,
     LANG_BIT(DAK_LANGUAGE_RUST) | LANG_BIT(DAK_LANGUAGE_ODIN), ARCH_PORTABLE, 1u, "3D desktop"}
};

static const uint32_t known_evidence_flags =
    DAK_EVIDENCE_CONTRACT_PRESENT |
    DAK_EVIDENCE_SOURCE_BUILT |
    DAK_EVIDENCE_HOST_TESTS_PASSED |
    DAK_EVIDENCE_NATIVE_PATH_ACTIVE |
    DAK_EVIDENCE_QEMU_TESTS_PASSED |
    DAK_EVIDENCE_NEGATIVE_TESTS_PASSED |
    DAK_EVIDENCE_HARDWARE_MATRIX_PASSED |
    DAK_EVIDENCE_SECURITY_REVIEW_PASSED;

static int architecture_valid(uint32_t architecture) {
    return architecture == (uint32_t)DAK_ARCH_X86_64 ||
        architecture == (uint32_t)DAK_ARCH_E2K ||
        architecture == (uint32_t)DAK_ARCH_AARCH64;
}

static int maturity_valid(uint32_t maturity) {
    return maturity >= (uint32_t)DAK_MATURITY_SPECIFIED &&
        maturity <= (uint32_t)DAK_MATURITY_HARDWARE_QUALIFIED;
}

size_t dak_component_count_v1(void) {
    return sizeof(component_specs) / sizeof(component_specs[0]);
}

const dak_component_spec_v1 *dak_component_spec_at_v1(size_t index) {
    if (index >= dak_component_count_v1()) return NULL;
    return &component_specs[index];
}

const dak_component_spec_v1 *dak_component_spec_find_v1(uint32_t component_id) {
    for (size_t index = 0u; index < dak_component_count_v1(); ++index) {
        if (component_specs[index].id == component_id) return &component_specs[index];
    }
    return NULL;
}

int dak_component_language_allowed_v1(uint32_t component_id, uint16_t language) {
    const dak_component_spec_v1 *spec = dak_component_spec_find_v1(component_id);
    if (spec == NULL || language == (uint16_t)DAK_LANGUAGE_NONE ||
        language > (uint16_t)DAK_LANGUAGE_LUA) return 0;
    if (spec->primary_language == language) return 1;
    return (spec->secondary_language_mask & DAK_LANGUAGE_BIT(language)) != 0u;
}

const char *dak_architecture_name_v1(uint32_t architecture) {
    switch (architecture) {
        case DAK_ARCH_X86_64: return "x86_64";
        case DAK_ARCH_E2K: return "E2K";
        case DAK_ARCH_AARCH64: return "AArch64";
        default: return "unknown";
    }
}

const char *dak_language_name_v1(uint16_t language) {
    switch (language) {
        case DAK_LANGUAGE_ASSEMBLY: return "Assembly";
        case DAK_LANGUAGE_C: return "C";
        case DAK_LANGUAGE_C11: return "C11";
        case DAK_LANGUAGE_REAPER: return "Reaper";
        case DAK_LANGUAGE_RUST: return "Rust";
        case DAK_LANGUAGE_CPP: return "C++";
        case DAK_LANGUAGE_PYTYLIKI: return "Pytyliki";
        case DAK_LANGUAGE_PYTHON: return "Python";
        case DAK_LANGUAGE_ZIG: return "Zig";
        case DAK_LANGUAGE_ODIN: return "Odin";
        case DAK_LANGUAGE_QML: return "QML";
        case DAK_LANGUAGE_DART: return "Dart";
        case DAK_LANGUAGE_TYPESCRIPT: return "TypeScript";
        case DAK_LANGUAGE_GLSL: return "GLSL";
        case DAK_LANGUAGE_CSHARP: return "C#";
        case DAK_LANGUAGE_LUA: return "Lua";
        default: return "none/unknown";
    }
}

const char *dak_maturity_name_v1(uint32_t maturity) {
    switch (maturity) {
        case DAK_MATURITY_SPECIFIED: return "specified";
        case DAK_MATURITY_HOST_TESTED: return "host-tested";
        case DAK_MATURITY_NATIVE_IMPLEMENTED: return "native-implemented";
        case DAK_MATURITY_QEMU_VERIFIED: return "qemu-verified";
        case DAK_MATURITY_HARDWARE_QUALIFIED: return "hardware-qualified";
        default: return "invalid";
    }
}

const char *dak_support_status_name_v1(uint32_t status) {
    switch (status) {
        case DAK_SUPPORT_AVAILABLE: return "available";
        case DAK_SUPPORT_INVALID_ARGUMENT: return "invalid argument";
        case DAK_SUPPORT_INVALID_EVIDENCE: return "invalid evidence";
        case DAK_SUPPORT_UNKNOWN_COMPONENT: return "unknown component";
        case DAK_SUPPORT_ARCHITECTURE_UNSUPPORTED: return "architecture unsupported";
        case DAK_SUPPORT_ARCHITECTURE_MISMATCH: return "evidence architecture mismatch";
        case DAK_SUPPORT_ABI_MISMATCH: return "ABI mismatch";
        case DAK_SUPPORT_MATURITY_INSUFFICIENT: return "maturity insufficient";
        case DAK_SUPPORT_EVIDENCE_INCOMPLETE: return "evidence incomplete";
        case DAK_SUPPORT_CPU_FEATURE_MISSING: return "CPU feature missing";
        case DAK_SUPPORT_DEVICE_FEATURE_MISSING: return "device feature missing";
        default: return "unknown status";
    }
}

uint32_t dak_support_required_evidence_flags_v1(uint32_t maturity) {
    const uint32_t contract_and_build =
        DAK_EVIDENCE_CONTRACT_PRESENT | DAK_EVIDENCE_SOURCE_BUILT;

    switch (maturity) {
        case DAK_MATURITY_SPECIFIED:
            return DAK_EVIDENCE_CONTRACT_PRESENT;
        case DAK_MATURITY_HOST_TESTED:
            return contract_and_build | DAK_EVIDENCE_HOST_TESTS_PASSED;
        case DAK_MATURITY_NATIVE_IMPLEMENTED:
            return contract_and_build | DAK_EVIDENCE_NATIVE_PATH_ACTIVE;
        case DAK_MATURITY_QEMU_VERIFIED:
            return contract_and_build | DAK_EVIDENCE_NATIVE_PATH_ACTIVE |
                DAK_EVIDENCE_QEMU_TESTS_PASSED | DAK_EVIDENCE_NEGATIVE_TESTS_PASSED;
        case DAK_MATURITY_HARDWARE_QUALIFIED:
            return contract_and_build | DAK_EVIDENCE_NATIVE_PATH_ACTIVE |
                DAK_EVIDENCE_QEMU_TESTS_PASSED | DAK_EVIDENCE_NEGATIVE_TESTS_PASSED |
                DAK_EVIDENCE_HARDWARE_MATRIX_PASSED | DAK_EVIDENCE_SECURITY_REVIEW_PASSED;
        default:
            return 0u;
    }
}

static int reserved_words_are_zero(const uint32_t *words, size_t count) {
    for (size_t index = 0u; index < count; ++index) {
        if (words[index] != 0u) return 0;
    }
    return 1;
}

static void result_init(dak_support_result_v1 *result) {
    memset(result, 0, sizeof(*result));
    result->struct_size = (uint32_t)sizeof(*result);
    result->version = DAK_PLATFORM_SUPPORT_VERSION;
}

static dak_support_status_v1 finish(
    dak_support_result_v1 *result,
    dak_support_status_v1 status
) {
    result->status = (uint32_t)status;
    result->available = status == DAK_SUPPORT_AVAILABLE ? 1u : 0u;
    return status;
}

dak_support_status_v1 dak_component_support_evaluate_v1(
    uint32_t component_id,
    const dak_support_request_v1 *request,
    const dak_support_evidence_v1 *evidence,
    dak_support_result_v1 *result
) {
    const dak_component_spec_v1 *spec;
    uint32_t architecture_bit;
    uint32_t required_flags;

    if (result == NULL) return DAK_SUPPORT_INVALID_ARGUMENT;
    result_init(result);

    if (request == NULL || evidence == NULL ||
        request->struct_size < (uint32_t)sizeof(*request) ||
        evidence->struct_size < (uint32_t)sizeof(*evidence) ||
        request->version != DAK_PLATFORM_SUPPORT_VERSION ||
        evidence->version != DAK_PLATFORM_SUPPORT_VERSION ||
        !architecture_valid(request->architecture) ||
        !architecture_valid(evidence->architecture) ||
        !maturity_valid(request->minimum_maturity) ||
        !maturity_valid(evidence->maturity) ||
        !reserved_words_are_zero(request->reserved, DAK_PLATFORM_SUPPORT_MAX_RESERVED_WORDS) ||
        !reserved_words_are_zero(evidence->reserved, DAK_PLATFORM_SUPPORT_MAX_RESERVED_WORDS) ||
        (evidence->evidence_flags & ~known_evidence_flags) != 0u) {
        return finish(result, DAK_SUPPORT_INVALID_ARGUMENT);
    }

    spec = dak_component_spec_find_v1(component_id);
    if (spec == NULL) return finish(result, DAK_SUPPORT_UNKNOWN_COMPONENT);

    architecture_bit = UINT32_C(1) << request->architecture;
    if ((spec->architecture_mask & architecture_bit) == 0u) {
        return finish(result, DAK_SUPPORT_ARCHITECTURE_UNSUPPORTED);
    }
    if (evidence->architecture != request->architecture) {
        return finish(result, DAK_SUPPORT_ARCHITECTURE_MISMATCH);
    }
    if (evidence->abi_version < spec->contract_version) {
        return finish(result, DAK_SUPPORT_ABI_MISMATCH);
    }
    if (evidence->maturity < request->minimum_maturity) {
        return finish(result, DAK_SUPPORT_MATURITY_INSUFFICIENT);
    }

    required_flags = dak_support_required_evidence_flags_v1(evidence->maturity);
    result->missing_evidence_flags = required_flags & ~evidence->evidence_flags;
    if (result->missing_evidence_flags != 0u) {
        return finish(result, DAK_SUPPORT_EVIDENCE_INCOMPLETE);
    }

    result->missing_cpu_features = request->required_cpu_features & ~evidence->cpu_features;
    if (result->missing_cpu_features != 0u) {
        return finish(result, DAK_SUPPORT_CPU_FEATURE_MISSING);
    }

    result->missing_device_features = request->required_device_features & ~evidence->device_features;
    if (result->missing_device_features != 0u) {
        return finish(result, DAK_SUPPORT_DEVICE_FEATURE_MISSING);
    }

    return finish(result, DAK_SUPPORT_AVAILABLE);
}
