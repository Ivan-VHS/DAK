ByteAddressBuffer MatrixA : register(t0);
ByteAddressBuffer MatrixB : register(t1);
RWByteAddressBuffer MatrixC : register(u0);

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
        const uint left_offset = (row * Inner + k) * 4;
        const uint right_offset = (k * Columns + column) * 4;
        sum += asfloat(MatrixA.Load(left_offset)) * asfloat(MatrixB.Load(right_offset));
    }
    MatrixC.Store((row * Columns + column) * 4, asuint(sum));
}
