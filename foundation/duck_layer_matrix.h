#ifndef DUCK_LAYER_MATRIX_H
#define DUCK_LAYER_MATRIX_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DUCK_LAYER_BOOTLOADER = 0, DUCK_LAYER_CPU_MODES_CONTEXT, DUCK_LAYER_HAL,
    DUCK_LAYER_MONOLITHIC_KERNEL, DUCK_LAYER_MICROKERNEL_COMPONENTS,
    DUCK_LAYER_SCHEDULER, DUCK_LAYER_MEMORY_MANAGER, DUCK_LAYER_SYSCALLS,
    DUCK_LAYER_USB_PCIE_NVME, DUCK_LAYER_GPU_DRIVERS, DUCK_LAYER_FILESYSTEMS,
    DUCK_LAYER_NETWORK_STACK, DUCK_LAYER_PROCESSES_SERVICES,
    DUCK_LAYER_COMPOSITOR_WINDOW_MANAGER, DUCK_LAYER_MORA_DESKTOP,
    DUCK_LAYER_SYSTEM_UTILITIES, DUCK_LAYER_BUILD_TEST, DUCK_LAYER_GAME_RUNTIME,
    DUCK_LAYER_AI_INFRASTRUCTURE, DUCK_LAYER_COUNT
} duck_layer_id;

typedef enum {
    DUCK_LAYER_SPECIFIED = 0, DUCK_LAYER_IMPLEMENTED, DUCK_LAYER_TESTED,
    DUCK_LAYER_INTEGRATED, DUCK_LAYER_RELEASE_VERIFIED
} duck_layer_maturity;

enum {
    DUCK_LAYER_EVIDENCE_SOURCE = UINT32_C(1) << 0,
    DUCK_LAYER_EVIDENCE_BUILD = UINT32_C(1) << 1,
    DUCK_LAYER_EVIDENCE_TESTS = UINT32_C(1) << 2,
    DUCK_LAYER_EVIDENCE_INTEGRATION = UINT32_C(1) << 3,
    DUCK_LAYER_EVIDENCE_TARGET_QUALIFIED = UINT32_C(1) << 4
};

#define DUCK_LAYER_EVIDENCE_ALL \
    (DUCK_LAYER_EVIDENCE_SOURCE | DUCK_LAYER_EVIDENCE_BUILD | \
     DUCK_LAYER_EVIDENCE_TESTS | DUCK_LAYER_EVIDENCE_INTEGRATION | \
     DUCK_LAYER_EVIDENCE_TARGET_QUALIFIED)

typedef struct {
    duck_layer_id id;
    const char *key;
    const char *name;
    const char *primary_languages;
    const char *secondary_languages;
} duck_layer_descriptor;

typedef struct {
    duck_layer_id id;
    duck_layer_maturity maturity;
    uint32_t evidence;
    uint32_t missing_for_next;
    uint32_t missing_for_release;
    uint8_t evidence_order_valid;
} duck_layer_assessment;

size_t duck_layer_count(void);
const duck_layer_descriptor *duck_layer_get(duck_layer_id id);
const char *duck_layer_maturity_name(duck_layer_maturity maturity);

/* Evidence is cumulative; out-of-order flags never promote a layer. */
int duck_layer_assess(duck_layer_id id, uint32_t evidence,
                      duck_layer_assessment *assessment);

/* Recomputes evidence; rejects forged fields and requires all 19 release-verified layers. */
int duck_layer_matrix_release_ready(const duck_layer_assessment *assessments,
                                    size_t assessment_count);

#ifdef __cplusplus
}
#endif
#endif
