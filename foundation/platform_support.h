#ifndef DAK_PLATFORM_SUPPORT_H
#define DAK_PLATFORM_SUPPORT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_PLATFORM_SUPPORT_VERSION 1u
#define DAK_PLATFORM_SUPPORT_MAX_COMPONENTS 64u
#define DAK_PLATFORM_SUPPORT_MAX_RESERVED_WORDS 4u

#define DAK_ARCH_MASK_X86_64 (UINT32_C(1) << DAK_ARCH_X86_64)
#define DAK_ARCH_MASK_E2K (UINT32_C(1) << DAK_ARCH_E2K)
#define DAK_ARCH_MASK_AARCH64 (UINT32_C(1) << DAK_ARCH_AARCH64)
#define DAK_LANGUAGE_BIT(language) (UINT64_C(1) << (uint32_t)(language))

typedef enum dak_architecture_v1 {
    DAK_ARCH_UNKNOWN = 0,
    DAK_ARCH_X86_64 = 1,
    DAK_ARCH_E2K = 2,
    DAK_ARCH_AARCH64 = 3
} dak_architecture_v1;

typedef enum dak_execution_domain_v1 {
    DAK_DOMAIN_BOOT = 1,
    DAK_DOMAIN_KERNEL = 2,
    DAK_DOMAIN_DRIVER = 3,
    DAK_DOMAIN_USERSPACE = 4,
    DAK_DOMAIN_HOST_TOOLING = 5,
    DAK_DOMAIN_RESEARCH = 6
} dak_execution_domain_v1;

typedef enum dak_language_v1 {
    DAK_LANGUAGE_NONE = 0,
    DAK_LANGUAGE_ASSEMBLY = 1,
    DAK_LANGUAGE_C = 2,
    DAK_LANGUAGE_C11 = 3,
    DAK_LANGUAGE_REAPER = 4,
    DAK_LANGUAGE_RUST = 5,
    DAK_LANGUAGE_CPP = 6,
    DAK_LANGUAGE_PYTYLIKI = 7,
    DAK_LANGUAGE_PYTHON = 8,
    DAK_LANGUAGE_ZIG = 9,
    DAK_LANGUAGE_ODIN = 10,
    DAK_LANGUAGE_QML = 11,
    DAK_LANGUAGE_DART = 12,
    DAK_LANGUAGE_TYPESCRIPT = 13,
    DAK_LANGUAGE_GLSL = 14,
    DAK_LANGUAGE_CSHARP = 15,
    DAK_LANGUAGE_LUA = 16
} dak_language_v1;

typedef enum dak_component_id_v1 {
    DAK_COMPONENT_BOOTLOADER = 1,
    DAK_COMPONENT_CPU_CONTEXT = 2,
    DAK_COMPONENT_HAL = 3,
    DAK_COMPONENT_MONOLITHIC_KERNEL = 4,
    DAK_COMPONENT_MICROKERNEL_PARTS = 5,
    DAK_COMPONENT_SCHEDULER = 6,
    DAK_COMPONENT_MEMORY_MANAGER = 7,
    DAK_COMPONENT_SYSCALLS = 8,
    DAK_COMPONENT_USB_PCIE_NVME = 9,
    DAK_COMPONENT_GPU_DRIVERS = 10,
    DAK_COMPONENT_FILESYSTEMS = 11,
    DAK_COMPONENT_NETWORK_STACK = 12,
    DAK_COMPONENT_PROCESSES_SERVICES = 13,
    DAK_COMPONENT_COMPOSITOR = 14,
    DAK_COMPONENT_WINDOW_MANAGER = 15,
    DAK_COMPONENT_MORA_DESKTOP = 16,
    DAK_COMPONENT_SYSTEM_UTILITIES = 17,
    DAK_COMPONENT_BUILD_TEST = 18,
    DAK_COMPONENT_GAME_RUNTIME = 19,
    DAK_COMPONENT_AI_INFRASTRUCTURE = 20,
    DAK_COMPONENT_GPU_ABSTRACTION = 21,
    DAK_COMPONENT_DISPLAY_MANAGER = 22,
    DAK_COMPONENT_GRAPHICS_RENDERER = 23,
    DAK_COMPONENT_RENDERER_2D = 24,
    DAK_COMPONENT_RENDERER_3D = 25,
    DAK_COMPONENT_MORA_SHELL = 26,
    DAK_COMPONENT_DESKTOP_WIDGETS = 27,
    DAK_COMPONENT_ANIMATION_ENGINE = 28,
    DAK_COMPONENT_THEME_ENGINE = 29,
    DAK_COMPONENT_FONT_ENGINE = 30,
    DAK_COMPONENT_INPUT_MANAGER = 31,
    DAK_COMPONENT_TOUCHSCREEN_MANAGER = 32,
    DAK_COMPONENT_ACCESSIBILITY_ENGINE = 33,
    DAK_COMPONENT_NOTIFICATION_CENTER = 34,
    DAK_COMPONENT_SETTINGS_CENTER = 35,
    DAK_COMPONENT_FILE_MANAGER = 36,
    DAK_COMPONENT_SYSTEM_MONITOR = 37,
    DAK_COMPONENT_APPLICATION_LAUNCHER = 38,
    DAK_COMPONENT_APP_SDK = 39,
    DAK_COMPONENT_GUI_SCRIPTING = 40,
    DAK_COMPONENT_UI_AUTOMATION = 41,
    DAK_COMPONENT_VISUAL_EFFECTS = 42,
    DAK_COMPONENT_3D_DESKTOP = 43
} dak_component_id_v1;

typedef enum dak_support_maturity_v1 {
    DAK_MATURITY_INVALID = 0,
    DAK_MATURITY_SPECIFIED = 1,
    DAK_MATURITY_HOST_TESTED = 2,
    DAK_MATURITY_NATIVE_IMPLEMENTED = 3,
    DAK_MATURITY_QEMU_VERIFIED = 4,
    DAK_MATURITY_HARDWARE_QUALIFIED = 5
} dak_support_maturity_v1;

typedef enum dak_support_evidence_flag_v1 {
    DAK_EVIDENCE_CONTRACT_PRESENT = UINT32_C(1) << 0,
    DAK_EVIDENCE_SOURCE_BUILT = UINT32_C(1) << 1,
    DAK_EVIDENCE_HOST_TESTS_PASSED = UINT32_C(1) << 2,
    DAK_EVIDENCE_NATIVE_PATH_ACTIVE = UINT32_C(1) << 3,
    DAK_EVIDENCE_QEMU_TESTS_PASSED = UINT32_C(1) << 4,
    DAK_EVIDENCE_NEGATIVE_TESTS_PASSED = UINT32_C(1) << 5,
    DAK_EVIDENCE_HARDWARE_MATRIX_PASSED = UINT32_C(1) << 6,
    DAK_EVIDENCE_SECURITY_REVIEW_PASSED = UINT32_C(1) << 7
} dak_support_evidence_flag_v1;

typedef enum dak_support_status_v1 {
    DAK_SUPPORT_AVAILABLE = 0,
    DAK_SUPPORT_INVALID_ARGUMENT = 1,
    DAK_SUPPORT_INVALID_EVIDENCE = 2,
    DAK_SUPPORT_UNKNOWN_COMPONENT = 3,
    DAK_SUPPORT_ARCHITECTURE_UNSUPPORTED = 4,
    DAK_SUPPORT_ARCHITECTURE_MISMATCH = 5,
    DAK_SUPPORT_ABI_MISMATCH = 6,
    DAK_SUPPORT_MATURITY_INSUFFICIENT = 7,
    DAK_SUPPORT_EVIDENCE_INCOMPLETE = 8,
    DAK_SUPPORT_CPU_FEATURE_MISSING = 9,
    DAK_SUPPORT_DEVICE_FEATURE_MISSING = 10
} dak_support_status_v1;

typedef struct dak_component_spec_v1 {
    uint32_t id;
    uint16_t execution_domain;
    uint16_t primary_language;
    uint64_t secondary_language_mask;
    uint32_t architecture_mask;
    uint32_t contract_version;
    const char *name;
} dak_component_spec_v1;

typedef struct dak_support_request_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t architecture;
    uint32_t minimum_maturity;
    uint64_t required_cpu_features;
    uint64_t required_device_features;
    uint32_t reserved[DAK_PLATFORM_SUPPORT_MAX_RESERVED_WORDS];
} dak_support_request_v1;

typedef struct dak_support_evidence_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t architecture;
    uint32_t maturity;
    uint32_t abi_version;
    uint32_t evidence_flags;
    uint64_t cpu_features;
    uint64_t device_features;
    uint32_t reserved[DAK_PLATFORM_SUPPORT_MAX_RESERVED_WORDS];
} dak_support_evidence_v1;

typedef struct dak_support_result_v1 {
    uint32_t struct_size;
    uint32_t version;
    uint32_t status;
    uint32_t missing_evidence_flags;
    uint64_t missing_cpu_features;
    uint64_t missing_device_features;
    uint32_t available;
    uint32_t reserved;
} dak_support_result_v1;

/* Read-only registry: the language matrix is a target allocation, not proof of
 * compiler availability or runtime support on a particular machine. */
size_t dak_component_count_v1(void);
const dak_component_spec_v1 *dak_component_spec_at_v1(size_t index);
const dak_component_spec_v1 *dak_component_spec_find_v1(uint32_t component_id);
int dak_component_language_allowed_v1(uint32_t component_id, uint16_t language);

const char *dak_architecture_name_v1(uint32_t architecture);
const char *dak_language_name_v1(uint16_t language);
const char *dak_maturity_name_v1(uint32_t maturity);
const char *dak_support_status_name_v1(uint32_t status);
uint32_t dak_support_required_evidence_flags_v1(uint32_t maturity);

/*
 * A component is available only when the supplied target evidence meets the
 * requested maturity, architecture, ABI, CPU and device requirements.
 * This function is a fail-closed qualification gate; it does not discover
 * hardware, load drivers, grant capabilities or replace kernel enforcement.
 */
dak_support_status_v1 dak_component_support_evaluate_v1(
    uint32_t component_id,
    const dak_support_request_v1 *request,
    const dak_support_evidence_v1 *evidence,
    dak_support_result_v1 *result
);

#ifdef __cplusplus
}
#endif

#endif
