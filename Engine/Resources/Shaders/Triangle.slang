struct VertexOutput
{
    float4 position : SV_Position;
    float3 color : COLOR;
};

static const float2 Positions[] = { float2(0.0, 0.5), float2(0.5, -0.5), float2(-0.5, -0.5) };
static const float3 Colors[] = { float3(1, 0, 0), float3(0, 1, 0), float3(0, 0, 1) };

[shader("vertex")]
VertexOutput VertexMain(uint vertexIndex : SV_VertexID)
{
    VertexOutput output;
    output.position = float4(Positions[vertexIndex], 0.0, 1.0);
    output.color = Colors[vertexIndex];
    return output;
}

[shader("fragment")]
float4 FragmentMain(VertexOutput input) : SV_Target
{
    return float4(input.color, 1.0);
}