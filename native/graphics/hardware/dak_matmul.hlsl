ByteAddressBuffer MatrixA : register(t0);
ByteAddressBuffer MatrixB : register(t1);
RWByteAddressBuffer MatrixC : register(u0);

cbuffer Dimensions : register(b0)
{
    uint Rows;
    uint Inner;
    uint Columns;
};

groupshared float TileA[16][16];
groupshared float TileB[16][16];

[numthreads(16, 16, 1)]
void main(
    uint3 group_id : SV_GroupID,
    uint3 group_thread_id : SV_GroupThreadID)
{
    const uint local_x = group_thread_id.x;
    const uint local_y = group_thread_id.y;
    const uint row = group_id.y * 16 + local_y;
    const uint column = group_id.x * 16 + local_x;
    float sum = 0.0f;

    const uint tile_count = (Inner + 15) / 16;
    for (uint tile = 0; tile < tile_count; ++tile)
    {
        const uint a_column = tile * 16 + local_x;
        const uint b_row = tile * 16 + local_y;

        TileA[local_y][local_x] =
            (row < Rows && a_column < Inner)
                ? asfloat(MatrixA.Load((row * Inner + a_column) * 4))
                : 0.0f;
        TileB[local_y][local_x] =
            (b_row < Inner && column < Columns)
                ? asfloat(MatrixB.Load((b_row * Columns + column) * 4))
                : 0.0f;

        GroupMemoryBarrierWithGroupSync();
        for (uint k = 0; k < 16; ++k)
        {
            sum += TileA[local_y][k] * TileB[k][local_x];
        }
        GroupMemoryBarrierWithGroupSync();
    }

    if (row < Rows && column < Columns)
    {
        MatrixC.Store((row * Columns + column) * 4, asuint(sum));
    }
}
