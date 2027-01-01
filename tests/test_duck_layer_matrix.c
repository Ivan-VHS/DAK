#include "duck_layer_matrix.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #expression); \
        return 0; \
    } \
} while (0)

static int test_registry(void) {
    static const char *const keys[DUCK_LAYER_COUNT] = {
        "bootloader", "cpu-modes-context", "hal", "monolithic-kernel",
        "microkernel-components", "scheduler", "memory-manager", "syscalls",
        "usb-pcie-nvme", "gpu-drivers", "filesystems", "network-stack",
        "processes-services", "compositor-window-manager", "mora-desktop",
        "system-utilities", "build-test", "game-runtime", "ai-infrastructure"
    };
    static const char *const primary[DUCK_LAYER_COUNT] = {
        "Assembly", "Assembly", "C11", "Reaper", "Reaper", "Reaper",
        "Reaper", "Reaper", "C11, Rust", "C, Rust", "Reaper",
        "Reaper, Rust", "Reaper, Rust", "C++", "C++", "Pytyliki",
        "Pytyliki", "C++", "C++, Rust"
    };
    static const char *const secondary[DUCK_LAYER_COUNT] = {
        "C", "Reaper", "Reaper", "C11", "Rust", "C11", "C11, Assembly",
        "Assembly", "Reaper", "Assembly", "C11", "C11", "C++", "Rust",
        "Reaper", "Reaper", "Python", "Rust", "Python"
    };
    CHECK(duck_layer_count() == 19U);
    for (size_t i = 0U; i < duck_layer_count(); ++i) {
        const duck_layer_descriptor *layer = duck_layer_get((duck_layer_id)i);
        CHECK(layer != NULL && layer->id == (duck_layer_id)i);
        CHECK(strcmp(layer->key, keys[i]) == 0);
        CHECK(strcmp(layer->primary_languages, primary[i]) == 0);
        CHECK(strcmp(layer->secondary_languages, secondary[i]) == 0);
    }
    CHECK(duck_layer_get((duck_layer_id)-1) == NULL);
    CHECK(duck_layer_get(DUCK_LAYER_COUNT) == NULL);
    return 1;
}

static int test_cumulative_maturity(void) {
    duck_layer_assessment a;
    const uint32_t implemented = DUCK_LAYER_EVIDENCE_SOURCE | DUCK_LAYER_EVIDENCE_BUILD;
    const uint32_t tested = implemented | DUCK_LAYER_EVIDENCE_TESTS;
    const uint32_t integrated = tested | DUCK_LAYER_EVIDENCE_INTEGRATION;

    CHECK(duck_layer_assess(DUCK_LAYER_HAL, 0U, &a));
    CHECK(a.maturity == DUCK_LAYER_SPECIFIED);
    CHECK(a.missing_for_next == implemented);
    CHECK(duck_layer_assess(DUCK_LAYER_HAL, implemented, &a));
    CHECK(a.maturity == DUCK_LAYER_IMPLEMENTED);
    CHECK(a.missing_for_next == DUCK_LAYER_EVIDENCE_TESTS);
    CHECK(duck_layer_assess(DUCK_LAYER_HAL, tested, &a));
    CHECK(a.maturity == DUCK_LAYER_TESTED);
    CHECK(a.missing_for_next == DUCK_LAYER_EVIDENCE_INTEGRATION);
    CHECK(duck_layer_assess(DUCK_LAYER_HAL, integrated, &a));
    CHECK(a.maturity == DUCK_LAYER_INTEGRATED);
    CHECK(a.missing_for_next == DUCK_LAYER_EVIDENCE_TARGET_QUALIFIED);
    CHECK(duck_layer_assess(DUCK_LAYER_HAL, DUCK_LAYER_EVIDENCE_ALL, &a));
    CHECK(a.maturity == DUCK_LAYER_RELEASE_VERIFIED);
    CHECK(a.missing_for_next == 0U && a.missing_for_release == 0U);
    CHECK(strcmp(duck_layer_maturity_name(a.maturity), "release-verified") == 0);
    return 1;
}

static int test_out_of_order_evidence_does_not_promote(void) {
    duck_layer_assessment a;
    const uint32_t invalid = DUCK_LAYER_EVIDENCE_SOURCE |
        DUCK_LAYER_EVIDENCE_BUILD | DUCK_LAYER_EVIDENCE_INTEGRATION;
    CHECK(duck_layer_assess(DUCK_LAYER_SCHEDULER, invalid, &a));
    CHECK(a.evidence_order_valid == 0U);
    CHECK(a.maturity == DUCK_LAYER_IMPLEMENTED);
    CHECK(a.missing_for_next == DUCK_LAYER_EVIDENCE_TESTS);
    CHECK(duck_layer_assess(DUCK_LAYER_GPU_DRIVERS,
        DUCK_LAYER_EVIDENCE_TARGET_QUALIFIED, &a));
    CHECK(a.evidence_order_valid == 0U && a.maturity == DUCK_LAYER_SPECIFIED);
    return 1;
}

static int test_release_requires_all_ordered_layers(void) {
    duck_layer_assessment all[DUCK_LAYER_COUNT];
    for (size_t i = 0U; i < duck_layer_count(); ++i)
        CHECK(duck_layer_assess((duck_layer_id)i, DUCK_LAYER_EVIDENCE_ALL, &all[i]));
    CHECK(duck_layer_matrix_release_ready(all, DUCK_LAYER_COUNT));
    CHECK(!duck_layer_matrix_release_ready(all, DUCK_LAYER_COUNT - 1U));
    {
        duck_layer_assessment temporary = all[0];
        all[0] = all[1];
        all[1] = temporary;
        CHECK(!duck_layer_matrix_release_ready(all, DUCK_LAYER_COUNT));
        all[1] = all[0];
        all[0] = temporary;
    }
    CHECK(!duck_layer_matrix_release_ready(NULL, DUCK_LAYER_COUNT));
    CHECK(duck_layer_assess(DUCK_LAYER_GPU_DRIVERS,
        DUCK_LAYER_EVIDENCE_SOURCE | DUCK_LAYER_EVIDENCE_BUILD,
        &all[DUCK_LAYER_GPU_DRIVERS]));
    CHECK(!duck_layer_matrix_release_ready(all, DUCK_LAYER_COUNT));

    /* A forged assessment must not bypass evidence recomputation. */
    CHECK(duck_layer_assess(DUCK_LAYER_GPU_DRIVERS,
        DUCK_LAYER_EVIDENCE_SOURCE | DUCK_LAYER_EVIDENCE_BUILD,
        &all[DUCK_LAYER_GPU_DRIVERS]));
    all[DUCK_LAYER_GPU_DRIVERS].maturity = DUCK_LAYER_RELEASE_VERIFIED;
    all[DUCK_LAYER_GPU_DRIVERS].evidence_order_valid = 1U;
    all[DUCK_LAYER_GPU_DRIVERS].missing_for_next = 0U;
    all[DUCK_LAYER_GPU_DRIVERS].missing_for_release = 0U;
    CHECK(!duck_layer_matrix_release_ready(all, DUCK_LAYER_COUNT));

    /* A valid evidence mask with caller-corrupted metadata is still rejected. */
    CHECK(duck_layer_assess(DUCK_LAYER_GPU_DRIVERS,
        DUCK_LAYER_EVIDENCE_ALL, &all[DUCK_LAYER_GPU_DRIVERS]));
    all[DUCK_LAYER_GPU_DRIVERS].missing_for_release = DUCK_LAYER_EVIDENCE_TESTS;
    CHECK(!duck_layer_matrix_release_ready(all, DUCK_LAYER_COUNT));

    /* Unknown evidence bits are rejected instead of silently ignored. */
    CHECK(!duck_layer_assess(DUCK_LAYER_GPU_DRIVERS,
        DUCK_LAYER_EVIDENCE_ALL | (UINT32_C(1) << 12U),
        &all[DUCK_LAYER_GPU_DRIVERS]));
    return 1;
}

int main(void) {
    if (!test_registry() || !test_cumulative_maturity() ||
        !test_out_of_order_evidence_does_not_promote() ||
        !test_release_requires_all_ordered_layers()) return 1;
    puts("duck-layer-matrix: all tests passed");
    return 0;
}
