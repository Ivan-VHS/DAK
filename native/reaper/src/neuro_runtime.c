#include "dak/reaper/neuro_runtime.h"

#include <float.h>
#include <math.h>
#include <stdint.h>

static int checked_elements(size_t rows, size_t columns, size_t *elements) {
    if (rows == 0U || columns == 0U || elements == NULL) return 0;
    if (rows > SIZE_MAX / columns) return 0;
    *elements = rows * columns;
    return *elements <= DAK_NEURO_MAX_ELEMENTS;
}

static DakNeuroStatus validate_vector(const DakNeuroConstVectorF32 *vector) {
    if (vector == NULL || vector->data == NULL || vector->length == 0U)
        return DAK_NEURO_INVALID_ARGUMENT;
    if (vector->length > DAK_NEURO_MAX_ELEMENTS || vector->capacity < vector->length)
        return DAK_NEURO_CAPACITY;
    for (size_t i = 0U; i < vector->length; ++i) {
        if (!isfinite(vector->data[i])) return DAK_NEURO_NON_FINITE;
    }
    return DAK_NEURO_OK;
}

static DakNeuroStatus validate_output_matrix(
    const DakNeuroMatrixF32 *output, size_t rows, size_t columns
) {
    size_t elements = 0U;
    if (output == NULL || output->data == NULL) return DAK_NEURO_INVALID_ARGUMENT;
    if (!checked_elements(rows, columns, &elements)) return DAK_NEURO_OUT_OF_RANGE;
    if (output->rows != rows || output->columns != columns)
        return DAK_NEURO_SHAPE_MISMATCH;
    if (output->capacity < elements) return DAK_NEURO_CAPACITY;
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_matrix_validate(const DakNeuroConstMatrixF32 *matrix) {
    size_t elements = 0U;
    if (matrix == NULL || matrix->data == NULL) return DAK_NEURO_INVALID_ARGUMENT;
    if (!checked_elements(matrix->rows, matrix->columns, &elements))
        return DAK_NEURO_OUT_OF_RANGE;
    if (matrix->capacity < elements) return DAK_NEURO_CAPACITY;
    for (size_t i = 0U; i < elements; ++i) {
        if (!isfinite(matrix->data[i])) return DAK_NEURO_NON_FINITE;
    }
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_matmul_f32(
    const DakNeuroConstMatrixF32 *left,
    const DakNeuroConstMatrixF32 *right,
    DakNeuroMatrixF32 *output
) {
    DakNeuroStatus status = dak_neuro_matrix_validate(left);
    if (status != DAK_NEURO_OK) return status;
    status = dak_neuro_matrix_validate(right);
    if (status != DAK_NEURO_OK) return status;
    if (left->columns != right->rows) return DAK_NEURO_SHAPE_MISMATCH;
    status = validate_output_matrix(output, left->rows, right->columns);
    if (status != DAK_NEURO_OK) return status;

    for (size_t row = 0U; row < left->rows; ++row) {
        for (size_t column = 0U; column < right->columns; ++column) {
            double total = 0.0;
            for (size_t inner = 0U; inner < left->columns; ++inner) {
                total += (double)left->data[row * left->columns + inner] *
                         (double)right->data[inner * right->columns + column];
            }
            if (!isfinite(total) || total > (double)FLT_MAX || total < -(double)FLT_MAX)
                return DAK_NEURO_OUT_OF_RANGE;
            output->data[row * output->columns + column] = (float)total;
        }
    }
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_softmax_f32(
    const DakNeuroConstMatrixF32 *input,
    DakNeuroMatrixF32 *output
) {
    DakNeuroStatus status = dak_neuro_matrix_validate(input);
    if (status != DAK_NEURO_OK) return status;
    status = validate_output_matrix(output, input->rows, input->columns);
    if (status != DAK_NEURO_OK) return status;

    for (size_t row = 0U; row < input->rows; ++row) {
        const size_t offset = row * input->columns;
        float maximum = input->data[offset];
        for (size_t column = 1U; column < input->columns; ++column) {
            const float value = input->data[offset + column];
            if (value > maximum) maximum = value;
        }
        double denominator = 0.0;
        for (size_t column = 0U; column < input->columns; ++column) {
            const float value = expf(input->data[offset + column] - maximum);
            output->data[offset + column] = value;
            denominator += (double)value;
        }
        if (!isfinite(denominator) || denominator <= 0.0)
            return DAK_NEURO_OUT_OF_RANGE;
        for (size_t column = 0U; column < input->columns; ++column) {
            output->data[offset + column] =
                (float)((double)output->data[offset + column] / denominator);
        }
    }
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_layer_norm_f32(
    const DakNeuroConstMatrixF32 *input,
    DakNeuroMatrixF32 *output,
    float epsilon
) {
    DakNeuroStatus status = dak_neuro_matrix_validate(input);
    if (status != DAK_NEURO_OK) return status;
    if (!isfinite(epsilon) || epsilon <= 0.0f) return DAK_NEURO_INVALID_ARGUMENT;
    status = validate_output_matrix(output, input->rows, input->columns);
    if (status != DAK_NEURO_OK) return status;

    for (size_t row = 0U; row < input->rows; ++row) {
        const size_t offset = row * input->columns;
        double total = 0.0;
        for (size_t column = 0U; column < input->columns; ++column)
            total += (double)input->data[offset + column];
        const double mean = total / (double)input->columns;
        double squared = 0.0;
        for (size_t column = 0U; column < input->columns; ++column) {
            const double delta = (double)input->data[offset + column] - mean;
            squared += delta * delta;
        }
        const double variance = squared / (double)input->columns;
        const double denominator = sqrt(variance + (double)epsilon);
        if (!isfinite(denominator) || denominator <= 0.0)
            return DAK_NEURO_OUT_OF_RANGE;
        for (size_t column = 0U; column < input->columns; ++column) {
            const double normalized =
                ((double)input->data[offset + column] - mean) / denominator;
            if (!isfinite(normalized) || normalized > (double)FLT_MAX ||
                normalized < -(double)FLT_MAX)
                return DAK_NEURO_OUT_OF_RANGE;
            output->data[offset + column] = (float)normalized;
        }
    }
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_attention_f32(
    const DakNeuroConstMatrixF32 *query,
    const DakNeuroConstMatrixF32 *keys,
    const DakNeuroConstMatrixF32 *values,
    DakNeuroMatrixF32 *output
) {
    DakNeuroStatus status = dak_neuro_matrix_validate(query);
    if (status != DAK_NEURO_OK) return status;
    status = dak_neuro_matrix_validate(keys);
    if (status != DAK_NEURO_OK) return status;
    status = dak_neuro_matrix_validate(values);
    if (status != DAK_NEURO_OK) return status;
    if (query->rows != 1U || query->columns != keys->columns ||
        keys->rows != values->rows)
        return DAK_NEURO_SHAPE_MISMATCH;
    status = validate_output_matrix(output, 1U, values->columns);
    if (status != DAK_NEURO_OK) return status;

    const double scale = 1.0 / sqrt((double)query->columns);
    double maximum = -HUGE_VAL;
    for (size_t key_index = 0U; key_index < keys->rows; ++key_index) {
        double score = 0.0;
        for (size_t depth = 0U; depth < query->columns; ++depth) {
            score += (double)query->data[depth] *
                     (double)keys->data[key_index * keys->columns + depth];
        }
        score *= scale;
        if (score > maximum) maximum = score;
    }

    double denominator = 0.0;
    for (size_t key_index = 0U; key_index < keys->rows; ++key_index) {
        double score = 0.0;
        for (size_t depth = 0U; depth < query->columns; ++depth) {
            score += (double)query->data[depth] *
                     (double)keys->data[key_index * keys->columns + depth];
        }
        denominator += exp(score * scale - maximum);
    }
    if (!isfinite(denominator) || denominator <= 0.0)
        return DAK_NEURO_OUT_OF_RANGE;

    for (size_t value_column = 0U; value_column < values->columns; ++value_column) {
        double weighted = 0.0;
        for (size_t key_index = 0U; key_index < keys->rows; ++key_index) {
            double score = 0.0;
            for (size_t depth = 0U; depth < query->columns; ++depth) {
                score += (double)query->data[depth] *
                         (double)keys->data[key_index * keys->columns + depth];
            }
            const double weight = exp(score * scale - maximum) / denominator;
            weighted += weight *
                (double)values->data[key_index * values->columns + value_column];
        }
        if (!isfinite(weighted) || weighted > (double)FLT_MAX ||
            weighted < -(double)FLT_MAX)
            return DAK_NEURO_OUT_OF_RANGE;
        output->data[value_column] = (float)weighted;
    }
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_conv1d_valid_f32(
    const DakNeuroConstVectorF32 *input,
    const DakNeuroConstVectorF32 *kernel,
    size_t stride,
    DakNeuroVectorF32 *output
) {
    DakNeuroStatus status = validate_vector(input);
    if (status != DAK_NEURO_OK) return status;
    status = validate_vector(kernel);
    if (status != DAK_NEURO_OK) return status;
    if (stride == 0U || kernel->length > input->length)
        return DAK_NEURO_INVALID_ARGUMENT;
    const size_t expected = 1U + (input->length - kernel->length) / stride;
    if (output == NULL || output->data == NULL) return DAK_NEURO_INVALID_ARGUMENT;
    if (output->length != expected) return DAK_NEURO_SHAPE_MISMATCH;
    if (output->capacity < expected) return DAK_NEURO_CAPACITY;

    for (size_t position = 0U; position < expected; ++position) {
        double total = 0.0;
        const size_t offset = position * stride;
        for (size_t tap = 0U; tap < kernel->length; ++tap)
            total += (double)input->data[offset + tap] * (double)kernel->data[tap];
        if (!isfinite(total) || total > (double)FLT_MAX || total < -(double)FLT_MAX)
            return DAK_NEURO_OUT_OF_RANGE;
        output->data[position] = (float)total;
    }
    return DAK_NEURO_OK;
}

DakNeuroStatus dak_neuro_max_pool1d_f32(
    const DakNeuroConstVectorF32 *input,
    size_t window,
    size_t stride,
    DakNeuroVectorF32 *output
) {
    DakNeuroStatus status = validate_vector(input);
    if (status != DAK_NEURO_OK) return status;
    if (window == 0U || stride == 0U || window > input->length)
        return DAK_NEURO_INVALID_ARGUMENT;
    const size_t expected = 1U + (input->length - window) / stride;
    if (output == NULL || output->data == NULL) return DAK_NEURO_INVALID_ARGUMENT;
    if (output->length != expected) return DAK_NEURO_SHAPE_MISMATCH;
    if (output->capacity < expected) return DAK_NEURO_CAPACITY;

    for (size_t position = 0U; position < expected; ++position) {
        const size_t offset = position * stride;
        float maximum = input->data[offset];
        for (size_t index = 1U; index < window; ++index) {
            const float value = input->data[offset + index];
            if (value > maximum) maximum = value;
        }
        output->data[position] = maximum;
    }
    return DAK_NEURO_OK;
}

const char *dak_neuro_status_name(DakNeuroStatus status) {
    switch (status) {
        case DAK_NEURO_OK: return "ok";
        case DAK_NEURO_INVALID_ARGUMENT: return "invalid_argument";
        case DAK_NEURO_SHAPE_MISMATCH: return "shape_mismatch";
        case DAK_NEURO_CAPACITY: return "capacity";
        case DAK_NEURO_NON_FINITE: return "non_finite";
        case DAK_NEURO_OUT_OF_RANGE: return "out_of_range";
        default: return "unknown";
    }
}
