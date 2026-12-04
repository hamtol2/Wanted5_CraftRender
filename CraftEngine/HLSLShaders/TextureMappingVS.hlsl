// Vertex Shader Input.
struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float3 bitangent : BITANGENT;
};

// Vertex Shader Output.
struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
    float3 normal : NORMAL;
    float3 worldPosition : TEXCOORD1;
    float3 tangent : TANGENT;
    float3 bitangent : BITANGENT;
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

VSOutput main(VSInput input)
{
    VSOutput output;

    // WVP(World-View-Projection) Transformation.
    float4 worldPosition = mul(float4(input.position, 1), world);
    output.position = mul(worldPosition, view);
    output.position = mul(output.position, projection);
    
    // uv.
    output.uv = input.uv;
    
    // normal.
    // -> uniform scaled (ex: scale: 1,1,1 or 0.5,0.5,0.5).
    // -> needed inverse transpose matrix.
    output.normal = normalize(mul(float4(input.normal, 0.0f), world).xyz);
    
    output.tangent = normalize(mul(float4(input.tangent, 0.0f), world).xyz);
    output.bitangent = normalize(mul(float4(input.bitangent, 0.0f), world).xyz);
    
    // world position.
    output.worldPosition = worldPosition.xyz;
    
    return output;
}