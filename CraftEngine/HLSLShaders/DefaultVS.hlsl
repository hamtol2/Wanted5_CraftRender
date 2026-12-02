// Vertex Shader Input.
struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
};

// transform constant buffer.
cbuffer TransformBuffer : register(b0)
{
    // world matrix.
    row_major matrix world;
};

// camer constant buffer.
cbuffer CameraBuffer : register(b1)
{
    row_major matrix view;
    row_major matrix projection;
    
    float3 cameraPosition;
    float cameraPadding;
};

float4 main(VSInput input) : SV_POSITION
{
    float4 worldPosition = mul(float4(input.position, 1), world);
    float4 viewPosition = mul(worldPosition, view);
    float4 clipPosition = mul(viewPosition, projection);
    
    return clipPosition;
}