// Matches QuadInstance in Engine.cpp
struct Instance
{
    float2 offset;
    float scale;
};

struct Constants
{
    float aspectRatio;
};
[[vk::push_constant]] ConstantBuffer<Constants> constants;

// Same order as GraphicsPipelineDesc::bindings
StructuredBuffer<Instance> instances;
Texture2D pattern;
Texture2D checker;
SamplerState linearSampler;

struct VertexInput
{
    float2 position : POSITION;
    float2 uv : TEXCOORD;
};

struct VertexOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD;
};

[shader("vertex")]
VertexOutput VertexMain(VertexInput input, uint instanceIndex : SV_InstanceID)
{
    const Instance instance = instances[instanceIndex];
    float2 position = input.position * instance.scale + instance.offset;
    position.x /= constants.aspectRatio;

    VertexOutput output;
    output.position = float4(position, 0.0, 1.0);
    output.uv = input.uv;
    return output;
}

[shader("fragment")]
float4 FragmentMain(VertexOutput input) : SV_Target
{
    return pattern.Sample(linearSampler, input.uv) * checker.Sample(linearSampler, input.uv);
}