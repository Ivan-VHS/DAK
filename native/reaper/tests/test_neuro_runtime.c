#include "dak/reaper/neuro_runtime.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>

static void test_matmul_and_softmax(void) {
    const float left_data[] = {1.0f, 2.0f, 3.0f, 4.0f};
    const float right_data[] = {2.0f, 0.0f, 1.0f, 2.0f};
    float output_data[4] = {0.0f};
    const DakNeuroConstMatrixF32 left = {left_data, 2U, 2U, 4U};
    const DakNeuroConstMatrixF32 right = {right_data, 2U, 2U, 4U};
    DakNeuroMatrixF32 output = {output_data, 2U, 2U, 4U};
    assert(dak_neuro_matmul_f32(&left, &right, &output) == DAK_NEURO_OK);
    assert(output_data[0] == 4.0f && output_data[1] == 4.0f);
    assert(output_data[2] == 10.0f && output_data[3] == 8.0f);

    float probabilities[4] = {0.0f};
    const DakNeuroConstMatrixF32 logits = {output_data, 2U, 2U, 4U};
    DakNeuroMatrixF32 probs = {probabilities, 2U, 2U, 4U};
    assert(dak_neuro_softmax_f32(&logits, &probs) == DAK_NEURO_OK);
    assert(fabsf((probabilities[0] + probabilities[1]) - 1.0f) < 1e-5f);
    assert(fabsf((probabilities[2] + probabilities[3]) - 1.0f) < 1e-5f);
}

static void test_norm_attention_and_validation(void) {
    const float values_data[] = {1.0f, 2.0f, 3.0f, 4.0f};
    float normalized_data[4] = {0.0f};
    const DakNeuroConstMatrixF32 values = {values_data, 2U, 2U, 4U};
    DakNeuroMatrixF32 normalized = {normalized_data, 2U, 2U, 4U};
    assert(dak_neuro_layer_norm_f32(&values, &normalized, 1e-5f) == DAK_NEURO_OK);
    assert(normalized_data[0] < 0.0f && normalized_data[1] > 0.0f);

    const float q_data[] = {1.0f, 0.0f};
    const float k_data[] = {1.0f, 0.0f, 0.0f, 1.0f};
    const float v_data[] = {10.0f, 0.0f, 0.0f, 10.0f};
    float context_data[2] = {0.0f};
    const DakNeuroConstMatrixF32 q = {q_data, 1U, 2U, 2U};
    const DakNeuroConstMatrixF32 k = {k_data, 2U, 2U, 4U};
    const DakNeuroConstMatrixF32 v = {v_data, 2U, 2U, 4U};
    DakNeuroMatrixF32 context = {context_data, 1U, 2U, 2U};
    assert(dak_neuro_attention_f32(&q, &k, &v, &context) == DAK_NEURO_OK);
    assert(context_data[0] > context_data[1]);

    const float bad_data[] = {NAN};
    const DakNeuroConstMatrixF32 bad = {bad_data, 1U, 1U, 1U};
    assert(dak_neuro_matrix_validate(&bad) == DAK_NEURO_NON_FINITE);
    DakNeuroMatrixF32 wrong_shape = {context_data, 1U, 1U, 2U};
    assert(dak_neuro_matmul_f32(&q, &k, &wrong_shape) == DAK_NEURO_SHAPE_MISMATCH);
}

static void test_convolution_and_pooling(void) {
    const float input_data[] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
    const float kernel_data[] = {1.0f, 0.5f};
    float conv_data[2] = {0.0f};
    float pool_data[2] = {0.0f};
    const DakNeuroConstVectorF32 input = {input_data, 5U, 5U};
    const DakNeuroConstVectorF32 kernel = {kernel_data, 2U, 2U};
    DakNeuroVectorF32 conv = {conv_data, 2U, 2U};
    DakNeuroVectorF32 pool = {pool_data, 2U, 2U};
    assert(dak_neuro_conv1d_valid_f32(&input, &kernel, 2U, &conv) == DAK_NEURO_OK);
    assert(conv_data[0] == 2.0f && conv_data[1] == 5.0f);
    assert(dak_neuro_max_pool1d_f32(&input, 2U, 2U, &pool) == DAK_NEURO_OK);
    assert(pool_data[0] == 2.0f && pool_data[1] == 4.0f);
}

int main(void) {
    test_matmul_and_softmax();
    test_norm_attention_and_validation();
    test_convolution_and_pooling();
    puts("DAK_NEURO_RUNTIME:PASS");
    return 0;
}
