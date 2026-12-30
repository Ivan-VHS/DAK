#include "dak/ai/runtime.h"

#include <float.h>
#include <math.h>

static int multiply_u64(uint64_t left, uint64_t right, uint64_t *out)
{
    if (out == NULL || (right != 0u && left > UINT64_MAX / right)) return 0;
    *out = left * right;
    return 1;
}

static int finite_float(float value)
{
    return value == value && value <= FLT_MAX && value >= -FLT_MAX;
}

static int activation_valid(DakAiActivation activation)
{
    return activation >= DAK_AI_ACTIVATION_LINEAR &&
        activation <= DAK_AI_ACTIVATION_SOFTMAX;
}

DakAiStatus dak_ai_tensor_validate(const DakAiTensorF32 *tensor)
{
    uint64_t elements;
    uint64_t index;
    if (tensor == NULL || tensor->data == NULL ||
        tensor->rows == 0u || tensor->columns == 0u ||
        !multiply_u64(tensor->rows, tensor->columns, &elements) ||
        elements > DAK_AI_MAX_TENSOR_ELEMENTS || tensor->capacity < elements)
        return DAK_AI_INVALID_SHAPE;
    for (index = 0u; index < elements; ++index)
        if (!finite_float(tensor->data[index])) return DAK_AI_NUMERIC_ERROR;
    return DAK_AI_OK;
}

DakAiStatus dak_ai_dense_forward(
    const DakAiTensorF32 *input,
    const DakAiDenseLayerF32 *layer,
    DakAiTensorF32 *output
)
{
    uint64_t weight_count, output_elements;
    uint32_t row, column, inner;
    uint64_t weight_index;
    DakAiStatus status;
    if (input == NULL || layer == NULL || output == NULL ||
        layer->weights == NULL || layer->bias == NULL ||
        !activation_valid(layer->activation)) return DAK_AI_INVALID_ARGUMENT;
    status = dak_ai_tensor_validate(input);
    if (status != DAK_AI_OK) return status;
    if (input->columns != layer->input_columns ||
        layer->input_columns == 0u || layer->output_columns == 0u ||
        !multiply_u64(layer->input_columns, layer->output_columns, &weight_count) ||
        weight_count > DAK_AI_MAX_TENSOR_ELEMENTS ||
        layer->weight_count != weight_count ||
        !multiply_u64(input->rows, layer->output_columns, &output_elements) ||
        output_elements > DAK_AI_MAX_TENSOR_ELEMENTS)
        return DAK_AI_INVALID_SHAPE;
    if (output->data == NULL || output->capacity < output_elements)
        return DAK_AI_INSUFFICIENT_CAPACITY;
    for (column = 0u; column < layer->output_columns; ++column)
        if (!finite_float(layer->bias[column])) return DAK_AI_NUMERIC_ERROR;
    for (weight_index = 0u; weight_index < weight_count; ++weight_index)
        if (!finite_float(layer->weights[weight_index])) return DAK_AI_NUMERIC_ERROR;

    output->rows = input->rows;
    output->columns = layer->output_columns;
    for (row = 0u; row < input->rows; ++row) {
        for (column = 0u; column < layer->output_columns; ++column) {
            float sum = layer->bias[column];
            for (inner = 0u; inner < layer->input_columns; ++inner) {
                const float weight = layer->weights[(uint64_t)inner * layer->output_columns + column];
                sum += input->data[(uint64_t)row * input->columns + inner] * weight;
            }
            if (!finite_float(sum)) return DAK_AI_NUMERIC_ERROR;
            if (layer->activation == DAK_AI_ACTIVATION_RELU && sum < 0.0f) sum = 0.0f;
            output->data[(uint64_t)row * output->columns + column] = sum;
        }
        if (layer->activation == DAK_AI_ACTIVATION_SOFTMAX) {
            float maximum = output->data[(uint64_t)row * output->columns];
            float total = 0.0f;
            for (column = 1u; column < layer->output_columns; ++column) {
                const float value = output->data[(uint64_t)row * output->columns + column];
                if (value > maximum) maximum = value;
            }
            for (column = 0u; column < layer->output_columns; ++column) {
                const uint64_t offset = (uint64_t)row * output->columns + column;
                const float value = expf(output->data[offset] - maximum);
                if (!finite_float(value)) return DAK_AI_NUMERIC_ERROR;
                output->data[offset] = value;
                total += value;
            }
            if (!(total > 0.0f) || !finite_float(total)) return DAK_AI_NUMERIC_ERROR;
            for (column = 0u; column < layer->output_columns; ++column)
                output->data[(uint64_t)row * output->columns + column] /= total;
        }
    }
    return DAK_AI_OK;
}

DakAiStatus dak_ai_model_validate(const DakAiModelF32 *model, uint32_t input_columns)
{
    uint32_t index;
    uint32_t expected = input_columns;
    if (model == NULL || model->abi_version != DAK_AI_ABI_VERSION ||
        model->struct_size != (uint32_t)sizeof(*model) ||
        model->layers == NULL || model->layer_count == 0u ||
        model->layer_count > DAK_AI_MAX_LAYERS || input_columns == 0u)
        return DAK_AI_INVALID_MODEL;
    for (index = 0u; index < model->layer_count; ++index) {
        const DakAiDenseLayerF32 *layer = &model->layers[index];
        uint64_t count;
        if (layer->weights == NULL || layer->bias == NULL ||
            layer->input_columns != expected || layer->output_columns == 0u ||
            !activation_valid(layer->activation) ||
            !multiply_u64(layer->input_columns, layer->output_columns, &count) ||
            count > DAK_AI_MAX_TENSOR_ELEMENTS || count != layer->weight_count) return DAK_AI_INVALID_MODEL;
        expected = layer->output_columns;
    }
    return DAK_AI_OK;
}

DakAiStatus dak_ai_run(
    const DakAiModelF32 *model,
    const DakAiTensorF32 *input,
    DakAiTensorF32 *scratch_a,
    DakAiTensorF32 *scratch_b,
    DakAiTensorF32 *output
)
{
    const DakAiTensorF32 *current;
    DakAiTensorF32 *next;
    uint32_t index;
    DakAiStatus status;
    if (input == NULL || scratch_a == NULL || scratch_b == NULL || output == NULL ||
        scratch_a == scratch_b || scratch_a == output || scratch_b == output ||
        input->data == scratch_a->data || input->data == scratch_b->data ||
        scratch_a->data == scratch_b->data ||
        scratch_a->data == output->data || scratch_b->data == output->data)
        return DAK_AI_INVALID_ARGUMENT;
    status = dak_ai_model_validate(model, input->columns);
    if (status != DAK_AI_OK) return status;
    current = input;
    for (index = 0u; index < model->layer_count; ++index) {
        next = (index & 1u) == 0u ? scratch_a : scratch_b;
        status = dak_ai_dense_forward(current, &model->layers[index], next);
        if (status != DAK_AI_OK) return status;
        current = next;
    }
    if (output->data == NULL || output->capacity <
        (uint64_t)current->rows * current->columns) return DAK_AI_INSUFFICIENT_CAPACITY;
    {
        const uint64_t elements = (uint64_t)current->rows * current->columns;
        uint64_t position;
        for (position = 0u; position < elements; ++position)
            output->data[position] = current->data[position];
    }
    output->rows = current->rows;
    output->columns = current->columns;
    return DAK_AI_OK;
}

const char *dak_ai_status_name(DakAiStatus status)
{
    switch (status) {
    case DAK_AI_OK: return "ok";
    case DAK_AI_INVALID_ARGUMENT: return "invalid argument";
    case DAK_AI_INVALID_SHAPE: return "invalid tensor shape";
    case DAK_AI_INSUFFICIENT_CAPACITY: return "insufficient tensor capacity";
    case DAK_AI_INVALID_MODEL: return "invalid model";
    case DAK_AI_NUMERIC_ERROR: return "non-finite tensor value";
    default: return "unknown AI runtime status";
    }
}
