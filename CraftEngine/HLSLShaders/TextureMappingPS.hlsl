struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
};

// light constant buffer.
cbuffer LightBuffer : register(b2)
{
    float3 lightDirection;
    float lightIntensity;
    float3 lightColor;
    float ambientIntensity;
};

// Texture.
Texture2D diffuseTexture : register(t0);

// Sampler.
SamplerState diffuseSampler : register(s0);

float4 main(VSOutput input) : SV_TARGET
{
    float4 baseColor = diffuseTexture.Sample(diffuseSampler, input.uv);
    
    // get world normal.
    float3 worldNormal = normalize(input.normal);
    
    // surface to light vector.
    float3 surfaceToLight = normalize(-lightDirection);
    
    // N dot L.
    float nDotL = saturate(dot(worldNormal, surfaceToLight));
    
    float halfLambert = pow(nDotL * 0.5f + 0.5f, 2.2);
    
    // ambient light.
    float3 ambient = baseColor.rgb * ambientIntensity;
    
    // diffuse light.
    float3 diffuse = baseColor.rgb * lightColor * lightIntensity * halfLambert;
    
    return float4(ambient + diffuse, 1.0f);
    //return float4(-lightDirection, 1.0f);
}