#include "architecture_atlas.h"
#include "audio_dsp.h"
#include "pipeline.h"
#include "runtime_transaction.h"
#include "trace.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_pipeline_and_topology(void) {
    pl_pipeline_plan plan;
    const pl_architecture_profile *profiles = NULL;
    pl_architecture_profile x64;
    size_t count;
    size_t index;

    assert(pl_pipeline_build(PL_TARGET_C11, &plan) == 0);
    assert(plan.target == PL_TARGET_C11);
    assert(plan.stage_count == PL_STAGE_COUNT);
    assert(plan.deterministic == 1);
    assert(plan.semantic_equivalence_required == 1);
    assert(plan.human_review_required == 1);
    for (index = 0u; index < plan.stage_count; ++index) {
        assert(plan.stages[index] == (pl_pipeline_stage)index);
    }

    count = pl_architecture_atlas_catalog(&profiles);
    assert(profiles != NULL);
    assert(count >= 3u);
    assert(pl_architecture_atlas_find("x86_64", &x64) == 0);
    assert(x64.word_bits == 64u);
    assert(strcmp(x64.name, "x86_64") == 0);
}

static void test_pulse_cadence(void) {
    const double expected = 1.0 / 48000.0;
    const double intervals[] = {
        expected, expected * 1.0002, expected * 0.9998,
        expected * 1.0001, expected * 0.9999, expected
    };
    pl_trace_cadence cadence;

    memset(&cadence, 0, sizeof(cadence));
    assert(pl_trace_analyze_cadence(
        intervals, sizeof(intervals) / sizeof(intervals[0]),
        expected, 0.02, &cadence
    ) == 0);
    assert(cadence.sample_count == sizeof(intervals) / sizeof(intervals[0]));
    assert(cadence.cadence_score > 90.0);
    assert(fabs(cadence.mean_interval - expected) < expected * 0.001);
}

static void test_transactional_state(void) {
    pl_runtime_transaction transaction;

    assert(pl_rt_init(&transaction, "open", 4u, 1u, NULL, NULL) == PL_RT_OK);
    assert(pl_rt_patch(&transaction, 0u, 4u, "sealed", 6u) == PL_RT_OK);
    assert(transaction.staged_size == 6u);
    assert(memcmp(transaction.staged, "sealed", 6u) == 0);
    assert(transaction.committed_size == 4u);
    assert(memcmp(transaction.committed, "open", 4u) == 0);

    assert(pl_rt_rollback(&transaction) == PL_RT_OK);
    assert(transaction.staged_size == 4u);
    assert(memcmp(transaction.staged, "open", 4u) == 0);
    pl_rt_destroy(&transaction);
}

static void test_non_intrusive_audio_tap(void) {
    const float source[] = {0.25f, -0.25f, 0.25f, -0.25f};
    float preserved[sizeof(source) / sizeof(source[0])];
    const pytyliki_audio_buffer_view_v1 view = {source, 4u, 48000u, 1u};
    pytyliki_audio_analysis_v1 analysis;

    memcpy(preserved, source, sizeof(source));
    memset(&analysis, 0, sizeof(analysis));

    assert(pytyliki_audio_analyze_v1(&view, &analysis) == PYTYLIKI_AUDIO_DSP_OK);
    assert(analysis.frames == 4u);
    assert(analysis.channels == 1u);
    assert(fabs(analysis.peak - 0.25) < 1.0e-6);
    assert(fabs(analysis.rms - 0.25) < 1.0e-6);
    assert(memcmp(source, preserved, sizeof(source)) == 0);
}

int main(void) {
    test_pipeline_and_topology();
    test_pulse_cadence();
    test_transactional_state();
    test_non_intrusive_audio_tap();
    puts("Pytyliki computation model integration tests passed.");
    return 0;
}
