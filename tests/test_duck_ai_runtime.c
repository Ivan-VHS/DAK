#include "dak/ai/runtime.h"

#include <math.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 0; \
    } \
} while (0)

static int test_dense(void)
{
    float input_data[4] = {1.0f,2.0f,3.0f,4.0f};
    float weights[4] = {1.0f,0.0f,0.0f,1.0f};
    float bias[2] = {0.5f,-0.5f};
    float output_data[4] = {0};
    DakAiTensorF32 input={input_data,2u,2u,4u};
    DakAiTensorF32 output={output_data,0u,0u,4u};
    DakAiDenseLayerF32 layer={weights,bias,2u,2u,4u,DAK_AI_ACTIVATION_RELU};
    CHECK(dak_ai_dense_forward(&input,&layer,&output)==DAK_AI_OK);
    CHECK(output.rows==2u && output.columns==2u);
    CHECK(output_data[0]==1.5f && output_data[1]==1.5f);
    CHECK(output_data[2]==3.5f && output_data[3]==3.5f);
    return 1;
}

static int test_model(void)
{
    float input_data[2]={1.0f,2.0f};
    float weights1[4]={1.0f,0.0f,0.0f,1.0f};
    float bias1[2]={0.0f,0.0f};
    float weights2[4]={1.0f,-1.0f,0.0f,0.0f};
    float bias2[2]={0.0f,0.0f};
    float scratch_a_data[4]={0}, scratch_b_data[4]={0}, output_data[4]={0};
    DakAiTensorF32 input={input_data,1u,2u,2u};
    DakAiTensorF32 scratch_a={scratch_a_data,0u,0u,4u};
    DakAiTensorF32 scratch_b={scratch_b_data,0u,0u,4u};
    DakAiTensorF32 output={output_data,0u,0u,4u};
    DakAiDenseLayerF32 layers[2]={
        {weights1,bias1,2u,2u,4u,DAK_AI_ACTIVATION_RELU},
        {weights2,bias2,2u,2u,4u,DAK_AI_ACTIVATION_SOFTMAX}
    };
    DakAiModelF32 model={DAK_AI_ABI_VERSION,(uint32_t)sizeof(DakAiModelF32),layers,2u};
    CHECK(dak_ai_model_validate(&model,2u)==DAK_AI_OK);
    CHECK(dak_ai_run(&model,&input,&scratch_a,&scratch_b,&output)==DAK_AI_OK);
    CHECK(output.rows==1u && output.columns==2u);
    CHECK(fabsf(output_data[0]+output_data[1]-1.0f)<0.0001f);
    CHECK(output_data[0]>output_data[1]);
    CHECK(dak_ai_run(&model,&input,&scratch_a,&scratch_a,&output)==DAK_AI_INVALID_ARGUMENT);
    return 1;
}

int main(void)
{
    if(!test_dense()||!test_model()) return 1;
    puts("Duck CPU AI runtime tests: ok");
    return 0;
}
