// Vertex Shader Input.
struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
};

// Vertex Shader Output.
struct VSOutput
{
    float4 position : SV_POSITION;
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
};

VSOutput main(VSInput input)
{
    VSOutput output;

    // WVP(World-View-Projection) Transformation.
    output.position = mul(float4(input.position, 1), world);
    output.position = mul(output.position, view);
    output.position = mul(output.position, projection);
    
    // uv.
    output.uv = input.uv;
    
    // normal.
    // -> uniform scaled (ex: scale: 1,1,1 or 0.5,0.5,0.5).
    // -> needed inverse transpose matrix.
    output.normal = mul(float4(input.normal, 0.0f), world).xyz;
    
    return output;
}