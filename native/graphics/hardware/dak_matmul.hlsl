StructuredBuffer<float> MatrixA : register(t0);
StructuredBuffer<float> MatrixB : register(t1);
RWStructuredBuffer<float> MatrixC : register(u0);

cbuffer Dimensions : register(b0)
{
    uint Rows;
    uint Inner;
    uint Columns;
};

[numthreads(16, 16, 1)]
void main(uint3 dispatch_id : SV_DispatchThreadID)
{
    const uint row = dispatch_id.y;
    const uint column = dispatch_id.x;
    if (row >= Rows || column >= Columns)
    {
        return;
    }

    float sum = 0.0f;
    for (uint k = 0; k < Inner; ++k)
    {
        sum += MatrixA[row * Inner + k] * MatrixB[k * Columns + column];
    }
    MatrixC[row * Columns + column] = sum;
}
