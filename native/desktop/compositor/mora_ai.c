#include "mora_ai.h"

#include <math.h>
#include <string.h>

#define MORA_AI_FLOAT_COUNT (MORA_AI_HIDDEN * MORA_AI_INPUTS + MORA_AI_HIDDEN + MORA_AI_LAYOUTS * MORA_AI_HIDDEN + MORA_AI_LAYOUTS)
#define MORA_AI_HEADER_BYTES 16u
#define MORA_AI_CHECKSUM_BYTES 4u
#define MORA_AI_FLOAT_BYTES 4u

static bool features_valid(const mora_ai_features_v1 *features)
{
    if (features == NULL) return false;
    for (uint32_t i = 0u; i < MORA_AI_INPUTS; ++i) {
        const float value = features->values[i];
        if (!isfinite(value) || value < 0.0f || value > 1.0f) return false;
    }
    return true;
}

static uint32_t next_random(uint32_t *state)
{
    uint32_t value = *state;
    value ^= value << 13u;
    value ^= value >> 17u;
    value ^= value << 5u;
    *state = value;
    return value;
}

static float initial_weight(uint32_t *state)
{
    const uint32_t bits = next_random(state) & UINT32_C(0x00ffffff);
    const float unit = (float)bits / 16777215.0f;
    return (unit - 0.5f) * 0.12f;
}

static bool model_valid(const mora_ai_model_v1 *model)
{
    if (model == NULL) return false;
    if (model->training_samples > UINT64_C(1000000000)) return false;
    for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h) {
        if (!isfinite(model->hidden_bias[h]) || fabsf(model->hidden_bias[h]) > 8.0f) return false;
        for (uint32_t i = 0u; i < MORA_AI_INPUTS; ++i) {
            const float value = model->input_weights[h][i];
            if (!isfinite(value) || fabsf(value) > 8.0f) return false;
        }
    }
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o) {
        if (!isfinite(model->output_bias[o]) || fabsf(model->output_bias[o]) > 8.0f) return false;
        for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h) {
            const float value = model->output_weights[o][h];
            if (!isfinite(value) || fabsf(value) > 8.0f) return false;
        }
    }
    return true;
}

static void forward(const mora_ai_model_v1 *model,
    const mora_ai_features_v1 *features,
    float hidden[MORA_AI_HIDDEN],
    float probabilities[MORA_AI_LAYOUTS])
{
    float logits[MORA_AI_LAYOUTS];
    float maximum = -INFINITY;
    float total = 0.0f;

    for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h) {
        float activation = model->hidden_bias[h];
        for (uint32_t i = 0u; i < MORA_AI_INPUTS; ++i)
            activation += model->input_weights[h][i] * features->values[i];
        hidden[h] = tanhf(activation);
    }
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o) {
        float logit = model->output_bias[o];
        for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h)
            logit += model->output_weights[o][h] * hidden[h];
        logits[o] = logit;
        if (logit > maximum) maximum = logit;
    }
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o) {
        probabilities[o] = expf(logits[o] - maximum);
        total += probabilities[o];
    }
    if (total > 0.0f && isfinite(total)) {
        for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o) probabilities[o] /= total;
    } else {
        for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o) probabilities[o] = 0.25f;
    }
}

static bool train_step(mora_ai_model_v1 *model, const mora_ai_features_v1 *features,
    mora_ai_layout chosen, float learning_rate)
{
    float hidden[MORA_AI_HIDDEN];
    float probabilities[MORA_AI_LAYOUTS];
    float output_delta[MORA_AI_LAYOUTS];
    float hidden_delta[MORA_AI_HIDDEN];

    forward(model, features, hidden, probabilities);
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o)
        output_delta[o] = probabilities[o] - (o == (uint32_t)chosen ? 1.0f : 0.0f);
    for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h) {
        float delta = 0.0f;
        for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o)
            delta += output_delta[o] * model->output_weights[o][h];
        hidden_delta[h] = delta * (1.0f - hidden[h] * hidden[h]);
    }
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o) {
        model->output_bias[o] -= learning_rate * output_delta[o];
        for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h)
            model->output_weights[o][h] -= learning_rate * output_delta[o] * hidden[h];
    }
    for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h) {
        model->hidden_bias[h] -= learning_rate * hidden_delta[h];
        for (uint32_t i = 0u; i < MORA_AI_INPUTS; ++i)
            model->input_weights[h][i] -= learning_rate * hidden_delta[h] * features->values[i];
    }
    if (model->training_samples < UINT64_C(1000000000)) ++model->training_samples;
    return model_valid(model);
}

bool mora_ai_train(mora_ai_model_v1 *model, const mora_ai_features_v1 *features,
    mora_ai_layout chosen, uint32_t steps, float learning_rate)
{
    if (!model_valid(model) || !features_valid(features) ||
        chosen < MORA_AI_LAYOUT_GRID || chosen > MORA_AI_LAYOUT_STACK ||
        steps == 0u || steps > MORA_AI_MAX_TRAIN_STEPS ||
        !isfinite(learning_rate) || learning_rate < 0.001f || learning_rate > 0.2f)
        return false;
    for (uint32_t step = 0u; step < steps; ++step)
        if (!train_step(model, features, chosen, learning_rate)) return false;
    return true;
}

bool mora_ai_predict(const mora_ai_model_v1 *model,
    const mora_ai_features_v1 *features, mora_ai_prediction_v1 *prediction)
{
    float hidden[MORA_AI_HIDDEN];
    float probabilities[MORA_AI_LAYOUTS];
    uint32_t best = 0u;
    if (!model_valid(model) || !features_valid(features) || prediction == NULL) return false;
    forward(model, features, hidden, probabilities);
    for (uint32_t o = 1u; o < MORA_AI_LAYOUTS; ++o)
        if (probabilities[o] > probabilities[best]) best = o;
    prediction->layout = (mora_ai_layout)best;
    prediction->confidence = probabilities[best];
    memcpy(prediction->probabilities, probabilities, sizeof(probabilities));
    return true;
}

bool mora_ai_model_init(mora_ai_model_v1 *model)
{
    static const float examples[MORA_AI_LAYOUTS][MORA_AI_INPUTS] = {
        {0.56f,0.55f,0.42f,0.25f,0.45f,0.50f,0.70f,0.55f}, /* grid */
        {0.56f,0.06f,0.70f,0.90f,0.82f,0.10f,0.70f,0.85f}, /* focus */
        {0.92f,0.34f,0.78f,0.55f,0.55f,0.75f,0.88f,0.50f}, /* columns */
        {0.92f,0.90f,0.25f,0.10f,0.20f,0.20f,0.85f,0.30f}  /* stack */
    };
    uint32_t random_state = UINT32_C(0x4d4f5241);

    if (model == NULL || sizeof(float) != 4u) return false;
    memset(model, 0, sizeof(*model));
    for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h) {
        model->hidden_bias[h] = initial_weight(&random_state);
        for (uint32_t i = 0u; i < MORA_AI_INPUTS; ++i)
            model->input_weights[h][i] = initial_weight(&random_state);
    }
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o) {
        model->output_bias[o] = initial_weight(&random_state);
        for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h)
            model->output_weights[o][h] = initial_weight(&random_state);
    }
    for (uint32_t epoch = 0u; epoch < 2048u; ++epoch) {
        const uint32_t label = epoch % MORA_AI_LAYOUTS;
        mora_ai_features_v1 features = {{0}};
        memcpy(features.values, examples[label], sizeof(features.values));
        if (!train_step(model, &features, (mora_ai_layout)label, 0.025f)) return false;
    }
    return model_valid(model);
}

static void put_u32(uint8_t *bytes, uint32_t value)
{
    bytes[0] = (uint8_t)(value & 0xffu);
    bytes[1] = (uint8_t)((value >> 8u) & 0xffu);
    bytes[2] = (uint8_t)((value >> 16u) & 0xffu);
    bytes[3] = (uint8_t)((value >> 24u) & 0xffu);
}

static uint32_t get_u32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8u) |
        ((uint32_t)bytes[2] << 16u) | ((uint32_t)bytes[3] << 24u);
}

static void put_u64(uint8_t *bytes, uint64_t value)
{
    put_u32(bytes, (uint32_t)(value & UINT64_C(0xffffffff)));
    put_u32(bytes + 4u, (uint32_t)(value >> 32u));
}

static uint64_t get_u64(const uint8_t *bytes)
{
    return (uint64_t)get_u32(bytes) | ((uint64_t)get_u32(bytes + 4u) << 32u);
}

static uint32_t checksum(const uint8_t *bytes, size_t length)
{
    uint32_t value = UINT32_C(2166136261);
    for (size_t i = 0u; i < length; ++i) {
        value ^= bytes[i];
        value *= UINT32_C(16777619);
    }
    return value;
}

size_t mora_ai_serialize(const mora_ai_model_v1 *model, uint8_t *output, size_t capacity)
{
    size_t offset = MORA_AI_HEADER_BYTES;
    if (!model_valid(model) || output == NULL || capacity < MORA_AI_WIRE_BYTES || sizeof(float) != 4u)
        return 0u;
    output[0] = 'M'; output[1] = 'R'; output[2] = 'A'; output[3] = 'I';
    put_u32(output + 4u, MORA_AI_MODEL_VERSION);
    put_u64(output + 8u, model->training_samples);
#define WRITE_FLOAT(value) do { \
        uint32_t bits = 0u; \
        memcpy(&bits, &(value), sizeof(bits)); \
        put_u32(output + offset, bits); \
        offset += MORA_AI_FLOAT_BYTES; \
    } while (0)
    for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h)
        for (uint32_t i = 0u; i < MORA_AI_INPUTS; ++i)
            WRITE_FLOAT(model->input_weights[h][i]);
    for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h) WRITE_FLOAT(model->hidden_bias[h]);
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o)
        for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h)
            WRITE_FLOAT(model->output_weights[o][h]);
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o) WRITE_FLOAT(model->output_bias[o]);
#undef WRITE_FLOAT
    put_u32(output + offset, checksum(output, offset));
    offset += MORA_AI_CHECKSUM_BYTES;
    return offset == MORA_AI_WIRE_BYTES ? offset : 0u;
}

bool mora_ai_deserialize(mora_ai_model_v1 *model, const uint8_t *input, size_t size)
{
    size_t offset = MORA_AI_HEADER_BYTES;
    if (model == NULL || input == NULL || size != MORA_AI_WIRE_BYTES ||
        input[0] != 'M' || input[1] != 'R' || input[2] != 'A' || input[3] != 'I' ||
        get_u32(input + 4u) != MORA_AI_MODEL_VERSION ||
        get_u32(input + size - MORA_AI_CHECKSUM_BYTES) != checksum(input, size - MORA_AI_CHECKSUM_BYTES) ||
        sizeof(float) != 4u)
        return false;

    mora_ai_model_v1 candidate;
    memset(&candidate, 0, sizeof(candidate));
    candidate.training_samples = get_u64(input + 8u);
#define READ_FLOAT(target) do { \
        const uint32_t bits = get_u32(input + offset); \
        memcpy(&(target), &bits, sizeof(bits)); \
        offset += MORA_AI_FLOAT_BYTES; \
    } while (0)
    for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h)
        for (uint32_t i = 0u; i < MORA_AI_INPUTS; ++i)
            READ_FLOAT(candidate.input_weights[h][i]);
    for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h) READ_FLOAT(candidate.hidden_bias[h]);
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o)
        for (uint32_t h = 0u; h < MORA_AI_HIDDEN; ++h)
            READ_FLOAT(candidate.output_weights[o][h]);
    for (uint32_t o = 0u; o < MORA_AI_LAYOUTS; ++o) READ_FLOAT(candidate.output_bias[o]);
#undef READ_FLOAT
    if (offset + MORA_AI_CHECKSUM_BYTES != size || !model_valid(&candidate)) return false;
    *model = candidate;
    return true;
}

const char *mora_ai_layout_name(mora_ai_layout layout)
{
    switch (layout) {
    case MORA_AI_LAYOUT_GRID: return "grid";
    case MORA_AI_LAYOUT_FOCUS: return "focus";
    case MORA_AI_LAYOUT_COLUMNS: return "columns";
    case MORA_AI_LAYOUT_STACK: return "stack";
    }
    return "unknown";
}
