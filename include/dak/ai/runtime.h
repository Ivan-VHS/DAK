#ifndef DAK_AI_RUNTIME_H
#define DAK_AI_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_AI_ABI_VERSION 1u
#define DAK_AI_MAX_LAYERS 64u
#define DAK_AI_MAX_TENSOR_ELEMENTS UINT64_C(16777216)

typedef enum DakAiActivation {
    DAK_AI_ACTIVATION_LINEAR = 0,
    DAK_AI_ACTIVATION_RELU = 1,
    DAK_AI_ACTIVATION_SOFTMAX = 2
} DakAiActivation;

typedef enum DakAiStatus {
    DAK_AI_OK = 0,
    DAK_AI_INVALID_ARGUMENT = 1,
    DAK_AI_INVALID_SHAPE = 2,
    DAK_AI_INSUFFICIENT_CAPACITY = 3,
    DAK_AI_INVALID_MODEL = 4,
    DAK_AI_NUMERIC_ERROR = 5
} DakAiStatus;

typedef struct DakAiTensorF32 {
    float *data;
    uint32_t rows;
    uint32_t columns;
    uint64_t capacity;
} DakAiTensorF32;

typedef struct DakAiDenseLayerF32 {
    const float *weights;
    const float *bias;
    uint32_t input_columns;
    uint32_t output_columns;
    uint64_t weight_count;
    DakAiActivation activation;
} DakAiDenseLayerF32;

typedef struct DakAiModelF32 {
    uint32_t abi_version;
    uint32_t struct_size;
    const DakAiDenseLayerF32 *layers;
    uint32_t layer_count;
} DakAiModelF32;

/*
 * CPU-only deterministic float32 dense inference. Weights are row-major [in,out].
 * Input, scratch and weight/bias buffers must be disjoint; output may alias input
 * because it is written only after the final layer has completed.
 */
DakAiStatus dak_ai_tensor_validate(const DakAiTensorF32 *tensor);
DakAiStatus dak_ai_dense_forward(
    const DakAiTensorF32 *input,
    const DakAiDenseLayerF32 *layer,
    DakAiTensorF32 *output
);
DakAiStatus dak_ai_model_validate(const DakAiModelF32 *model, uint32_t input_columns);
DakAiStatus dak_ai_run(
    const DakAiModelF32 *model,
    const DakAiTensorF32 *input,
    DakAiTensorF32 *scratch_a,
    DakAiTensorF32 *scratch_b,
    DakAiTensorF32 *output
);
const char *dak_ai_status_name(DakAiStatus status);

#ifdef __cplusplus
}
#endif

#endif
