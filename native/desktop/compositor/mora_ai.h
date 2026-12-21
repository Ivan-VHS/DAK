#ifndef DAK_MORA_AI_H
#define DAK_MORA_AI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MORA_AI_INPUTS 8u
#define MORA_AI_HIDDEN 12u
#define MORA_AI_LAYOUTS 4u
#define MORA_AI_MODEL_VERSION 1u
#define MORA_AI_MAX_TRAIN_STEPS 512u
#define MORA_AI_WIRE_BYTES 660u

typedef enum mora_ai_layout {
    MORA_AI_LAYOUT_GRID = 0,
    MORA_AI_LAYOUT_FOCUS = 1,
    MORA_AI_LAYOUT_COLUMNS = 2,
    MORA_AI_LAYOUT_STACK = 3
} mora_ai_layout;

typedef struct mora_ai_features_v1 {
    float values[MORA_AI_INPUTS];
} mora_ai_features_v1;

typedef struct mora_ai_model_v1 {
    float input_weights[MORA_AI_HIDDEN][MORA_AI_INPUTS];
    float hidden_bias[MORA_AI_HIDDEN];
    float output_weights[MORA_AI_LAYOUTS][MORA_AI_HIDDEN];
    float output_bias[MORA_AI_LAYOUTS];
    uint64_t training_samples;
} mora_ai_model_v1;

typedef struct mora_ai_prediction_v1 {
    mora_ai_layout layout;
    float confidence;
    float probabilities[MORA_AI_LAYOUTS];
} mora_ai_prediction_v1;

/* Initializes deterministic priors by training the MLP on synthetic layout examples. */
bool mora_ai_model_init(mora_ai_model_v1 *model);

/* Predicts one layout. All eight feature values must be finite and in [0, 1]. */
bool mora_ai_predict(const mora_ai_model_v1 *model,
    const mora_ai_features_v1 *features, mora_ai_prediction_v1 *prediction);

/* Explicit user feedback only. steps is bounded; learning_rate must be in [0.001, 0.2]. */
bool mora_ai_train(mora_ai_model_v1 *model,
    const mora_ai_features_v1 *features, mora_ai_layout chosen_layout,
    uint32_t steps, float learning_rate);

/* Versioned little-endian model wire image with an FNV-1a integrity checksum. */
size_t mora_ai_serialize(const mora_ai_model_v1 *model, uint8_t *output, size_t capacity);
bool mora_ai_deserialize(mora_ai_model_v1 *model, const uint8_t *input, size_t size);
const char *mora_ai_layout_name(mora_ai_layout layout);

#ifdef __cplusplus
}
#endif
#endif
