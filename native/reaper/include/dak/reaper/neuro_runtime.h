#ifndef DAK_NEURO_RUNTIME_H
#define DAK_NEURO_RUNTIME_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DAK_NEURO_RUNTIME_ABI 1U
#define DAK_NEURO_MAX_ELEMENTS ((size_t)1048576U)

typedef enum {
    DAK_NEURO_OK = 0,
    DAK_NEURO_INVALID_ARGUMENT,
    DAK_NEURO_SHAPE_MISMATCH,
    DAK_NEURO_CAPACITY,
    DAK_NEURO_NON_FINITE,
    DAK_NEURO_OUT_OF_RANGE
} DakNeuroStatus;

typedef struct {
    const float *data;
    size_t rows;
    size_t columns;
    size_t capacity;
} DakNeuroConstMatrixF32;

typedef struct {
    float *data;
    size_t rows;
    size_t columns;
    size_t capacity;
} DakNeuroMatrixF32;

typedef struct {
    const float *data;
    size_t length;
    size_t capacity;
} DakNeuroConstVectorF32;

typedef struct {
    float *data;
    size_t length;
    size_t capacity;
} DakNeuroVectorF32;

DakNeuroStatus dak_neuro_matrix_validate(const DakNeuroConstMatrixF32 *matrix);
DakNeuroStatus dak_neuro_matmul_f32(
    const DakNeuroConstMatrixF32 *left,
    const DakNeuroConstMatrixF32 *right,
    DakNeuroMatrixF32 *output
);
DakNeuroStatus dak_neuro_softmax_f32(
    const DakNeuroConstMatrixF32 *input,
    DakNeuroMatrixF32 *output
);
DakNeuroStatus dak_neuro_layer_norm_f32(
    const DakNeuroConstMatrixF32 *input,
    DakNeuroMatrixF32 *output,
    float epsilon
);
DakNeuroStatus dak_neuro_attention_f32(
    const DakNeuroConstMatrixF32 *query,
    const DakNeuroConstMatrixF32 *keys,
    const DakNeuroConstMatrixF32 *values,
    DakNeuroMatrixF32 *output
);
DakNeuroStatus dak_neuro_conv1d_valid_f32(
    const DakNeuroConstVectorF32 *input,
    const DakNeuroConstVectorF32 *kernel,
    size_t stride,
    DakNeuroVectorF32 *output
);
DakNeuroStatus dak_neuro_max_pool1d_f32(
    const DakNeuroConstVectorF32 *input,
    size_t window,
    size_t stride,
    DakNeuroVectorF32 *output
);
const char *dak_neuro_status_name(DakNeuroStatus status);

#ifdef __cplusplus
}
#endif

#endif
