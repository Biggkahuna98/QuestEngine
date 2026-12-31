// Matches Constants in ImGuiLayer.cpp
struct Constants
{
    float2 displayPosition;
    float2 displaySize;
};
[[vk::push_constant]] ConstantBuffer<Constants> constants;

// Same order as GraphicsPipelineDesc::bindings
Texture2D image;
SamplerState linearSampler;

// Matches ImDrawVert
struct VertexInput
{
    float2 position : POSITION;
    float2 uv : TEXCOORD;
    float4 color : COLOR;
};

struct VertexOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD;
    float4 color : COLOR;
};

float3 SrgbToLinear(float3 color)
{
    return select(color <= 0.04045, color / 12.92, pow((color + 0.055) / 1.055, 2.4));
}

[shader("vertex")]
VertexOutput VertexMain(VertexInput input)
{
    // 0 to 1 from the top left
    const float2 position = (input.position - constants.displayPosition) / constants.displaySize;

    VertexOutput output;
    output.position = float4(position.x * 2.0 - 1.0, 1.0 - position.y * 2.0, 0.0, 1.0);
    output.uv = input.uv;
    // ImGui's colors are sRGB, but the GPU expects linear colors when it writes to an sRGB target
    output.color = float4(SrgbToLinear(input.color.rgb), input.color.a);
    return output;
}

[shader("fragment")]
float4 FragmentMain(VertexOutput input) : SV_Target
{
    return input.color * image.Sample(linearSampler, input.uv);
}
