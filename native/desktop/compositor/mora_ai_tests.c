#include "mora_ai.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void feature(mora_ai_features_v1 *value, const float *source)
{
    memcpy(value->values, source, sizeof(value->values));
}

int main(void)
{
    static const float examples[MORA_AI_LAYOUTS][MORA_AI_INPUTS] = {
        {0.56f,0.55f,0.42f,0.25f,0.45f,0.50f,0.70f,0.55f},
        {0.56f,0.06f,0.70f,0.90f,0.82f,0.10f,0.70f,0.85f},
        {0.92f,0.34f,0.78f,0.55f,0.55f,0.75f,0.88f,0.50f},
        {0.92f,0.90f,0.25f,0.10f,0.20f,0.20f,0.85f,0.30f}
    };
    mora_ai_model_v1 model;
    mora_ai_model_v1 restored;
    uint8_t wire[MORA_AI_WIRE_BYTES];
    mora_ai_prediction_v1 prediction;
    mora_ai_features_v1 input = {{0}};

    assert(mora_ai_model_init(&model));
    assert(model.training_samples == 2048u);
    for (uint32_t layout = 0u; layout < MORA_AI_LAYOUTS; ++layout) {
        feature(&input, examples[layout]);
        assert(mora_ai_predict(&model, &input, &prediction));
        assert(prediction.layout == (mora_ai_layout)layout);
        assert(prediction.confidence >= 0.25f && prediction.confidence <= 1.0f);
    }

    feature(&input, examples[MORA_AI_LAYOUT_GRID]);
    assert(mora_ai_predict(&model, &input, &prediction));
    const float before = prediction.probabilities[MORA_AI_LAYOUT_STACK];
    assert(mora_ai_train(&model, &input, MORA_AI_LAYOUT_STACK, 128u, 0.05f));
    assert(mora_ai_predict(&model, &input, &prediction));
    assert(prediction.probabilities[MORA_AI_LAYOUT_STACK] > before);

    const size_t written = mora_ai_serialize(&model, wire, sizeof(wire));
    assert(written == sizeof(wire));
    assert(mora_ai_deserialize(&restored, wire, written));
    assert(mora_ai_predict(&restored, &input, &prediction));
    assert(prediction.layout == MORA_AI_LAYOUT_STACK);

    wire[31] ^= 0x40u;
    assert(!mora_ai_deserialize(&restored, wire, written));
    input.values[0] = NAN;
    assert(!mora_ai_predict(&model, &input, &prediction));
    assert(!mora_ai_train(&model, &input, MORA_AI_LAYOUT_GRID, 1u, 0.05f));
    input.values[0] = 0.5f;
    assert(!mora_ai_train(&model, &input, MORA_AI_LAYOUT_GRID, MORA_AI_MAX_TRAIN_STEPS + 1u, 0.05f));

    puts("MORA_AI_MLP:PASS");
    return 0;
}
