struct Constants
{
    float time;
};
[[vk::push_constant]] ConstantBuffer<Constants> constants;

// The format must match the texture's
[format("rgba8")]
RWTexture2D<float4> output;

[shader("compute")]
[numthreads(8, 8, 1)]
void ComputeMain(uint3 pixel : SV_DispatchThreadID)
{
    uint width, height;
    output.GetDimensions(width, height);

    const float2 uv = (float2(pixel.xy) + 0.5) / float2(width, height);
    const float wave = 0.5 + 0.5 * sin(40.0 * distance(uv, float2(0.5)) - 4.0 * constants.time);
    output[pixel.xy] = float4(uv, wave, 1.0);
}