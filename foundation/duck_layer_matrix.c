#include "duck_layer_matrix.h"

static const duck_layer_descriptor LAYERS[DUCK_LAYER_COUNT] = {
    {DUCK_LAYER_BOOTLOADER, "bootloader", "Bootloader", "Assembly", "C"},
    {DUCK_LAYER_CPU_MODES_CONTEXT, "cpu-modes-context", "CPU modes and context switching", "Assembly", "Reaper"},
    {DUCK_LAYER_HAL, "hal", "Hardware abstraction layer", "C11", "Reaper"},
    {DUCK_LAYER_MONOLITHIC_KERNEL, "monolithic-kernel", "Monolithic kernel", "Reaper", "C11"},
    {DUCK_LAYER_MICROKERNEL_COMPONENTS, "microkernel-components", "Microkernel components", "Reaper", "Rust"},
    {DUCK_LAYER_SCHEDULER, "scheduler", "Scheduler", "Reaper", "C11"},
    {DUCK_LAYER_MEMORY_MANAGER, "memory-manager", "Memory manager", "Reaper", "C11, Assembly"},
    {DUCK_LAYER_SYSCALLS, "syscalls", "System calls", "Reaper", "Assembly"},
    {DUCK_LAYER_USB_PCIE_NVME, "usb-pcie-nvme", "USB, PCIe and NVMe", "C11, Rust", "Reaper"},
    {DUCK_LAYER_GPU_DRIVERS, "gpu-drivers", "GPU drivers", "C, Rust", "Assembly"},
    {DUCK_LAYER_FILESYSTEMS, "filesystems", "Filesystems", "Reaper", "C11"},
    {DUCK_LAYER_NETWORK_STACK, "network-stack", "Network stack", "Reaper, Rust", "C11"},
    {DUCK_LAYER_PROCESSES_SERVICES, "processes-services", "Processes and services", "Reaper, Rust", "C++"},
    {DUCK_LAYER_COMPOSITOR_WINDOW_MANAGER, "compositor-window-manager", "Compositor and Window Manager", "C++", "Rust"},
    {DUCK_LAYER_MORA_DESKTOP, "mora-desktop", "Mora Desktop", "C++", "Reaper"},
    {DUCK_LAYER_SYSTEM_UTILITIES, "system-utilities", "System utilities", "Pytyliki", "Reaper"},
    {DUCK_LAYER_BUILD_TEST, "build-test", "Build and testing", "Pytyliki", "Python"},
    {DUCK_LAYER_GAME_RUNTIME, "game-runtime", "Game runtime", "C++", "Rust"},
    {DUCK_LAYER_AI_INFRASTRUCTURE, "ai-infrastructure", "AI infrastructure", "C++, Rust", "Python"}
};

static const uint32_t REQUIRED_EVIDENCE[] = {
    UINT32_C(0),
    DUCK_LAYER_EVIDENCE_SOURCE | DUCK_LAYER_EVIDENCE_BUILD,
    DUCK_LAYER_EVIDENCE_SOURCE | DUCK_LAYER_EVIDENCE_BUILD | DUCK_LAYER_EVIDENCE_TESTS,
    DUCK_LAYER_EVIDENCE_SOURCE | DUCK_LAYER_EVIDENCE_BUILD |
        DUCK_LAYER_EVIDENCE_TESTS | DUCK_LAYER_EVIDENCE_INTEGRATION,
    DUCK_LAYER_EVIDENCE_ALL
};

size_t duck_layer_count(void) {
    return (size_t)DUCK_LAYER_COUNT;
}

const duck_layer_descriptor *duck_layer_get(duck_layer_id id) {
    if (id < DUCK_LAYER_BOOTLOADER || id >= DUCK_LAYER_COUNT) return NULL;
    return &LAYERS[(size_t)id];
}

const char *duck_layer_maturity_name(duck_layer_maturity maturity) {
    switch (maturity) {
        case DUCK_LAYER_SPECIFIED: return "specified";
        case DUCK_LAYER_IMPLEMENTED: return "implemented";
        case DUCK_LAYER_TESTED: return "tested";
        case DUCK_LAYER_INTEGRATED: return "integrated";
        case DUCK_LAYER_RELEASE_VERIFIED: return "release-verified";
        default: return "invalid";
    }
}

static int evidence_is_ordered(uint32_t evidence) {
    if ((evidence & DUCK_LAYER_EVIDENCE_BUILD) != 0U &&
        (evidence & DUCK_LAYER_EVIDENCE_SOURCE) == 0U) return 0;
    if ((evidence & DUCK_LAYER_EVIDENCE_TESTS) != 0U &&
        (evidence & REQUIRED_EVIDENCE[DUCK_LAYER_IMPLEMENTED]) !=
            REQUIRED_EVIDENCE[DUCK_LAYER_IMPLEMENTED]) return 0;
    if ((evidence & DUCK_LAYER_EVIDENCE_INTEGRATION) != 0U &&
        (evidence & REQUIRED_EVIDENCE[DUCK_LAYER_TESTED]) !=
            REQUIRED_EVIDENCE[DUCK_LAYER_TESTED]) return 0;
    if ((evidence & DUCK_LAYER_EVIDENCE_TARGET_QUALIFIED) != 0U &&
        (evidence & REQUIRED_EVIDENCE[DUCK_LAYER_INTEGRATED]) !=
            REQUIRED_EVIDENCE[DUCK_LAYER_INTEGRATED]) return 0;
    return 1;
}

int duck_layer_assess(duck_layer_id id, uint32_t evidence,
                      duck_layer_assessment *assessment) {
    duck_layer_maturity maturity = DUCK_LAYER_SPECIFIED;
    uint32_t missing;
    int ordered;

    if (assessment == NULL || duck_layer_get(id) == NULL ||
        (evidence & (uint32_t)~(uint32_t)DUCK_LAYER_EVIDENCE_ALL) != 0U) return 0;

    ordered = evidence_is_ordered(evidence);
    for (duck_layer_maturity gate = DUCK_LAYER_IMPLEMENTED;
         gate <= DUCK_LAYER_RELEASE_VERIFIED; ++gate) {
        const uint32_t required = REQUIRED_EVIDENCE[(size_t)gate];
        if ((evidence & required) != required) break;
        maturity = gate;
    }

    if (maturity == DUCK_LAYER_RELEASE_VERIFIED) {
        missing = 0U;
    } else {
        missing = REQUIRED_EVIDENCE[(size_t)maturity + 1U] & ~evidence;
    }

    assessment->id = id;
    assessment->maturity = maturity;
    assessment->evidence = evidence;
    assessment->missing_for_next = missing;
    assessment->missing_for_release = DUCK_LAYER_EVIDENCE_ALL & ~evidence;
    assessment->evidence_order_valid = ordered ? 1U : 0U;
    return 1;
}

int duck_layer_matrix_release_ready(const duck_layer_assessment *assessments,
                                    size_t assessment_count) {
    if (assessments == NULL || assessment_count != (size_t)DUCK_LAYER_COUNT)
        return 0;

    for (size_t index = 0U; index < assessment_count; ++index) {
        duck_layer_assessment expected;
        const duck_layer_assessment *provided = &assessments[index];

        if (provided->id != (duck_layer_id)index ||
            !duck_layer_assess((duck_layer_id)index, provided->evidence, &expected)) {
            return 0;
        }

        /*
         * Recompute the record from its evidence instead of trusting caller-
         * supplied maturity fields. A caller cannot forge release readiness
         * by setting maturity=RELEASE_VERIFIED or clearing missing flags.
         */
        if (expected.maturity != DUCK_LAYER_RELEASE_VERIFIED ||
            expected.evidence_order_valid == 0U ||
            expected.missing_for_next != 0U ||
            expected.missing_for_release != 0U ||
            provided->maturity != expected.maturity ||
            provided->evidence != expected.evidence ||
            provided->missing_for_next != expected.missing_for_next ||
            provided->missing_for_release != expected.missing_for_release ||
            provided->evidence_order_valid != expected.evidence_order_valid) {
            return 0;
        }
    }

    return 1;
}
