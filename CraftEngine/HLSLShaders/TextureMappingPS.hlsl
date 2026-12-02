struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float3 worldPosition : TEXCOORD1;
};

// camer constant buffer.
cbuffer CameraBuffer : register(b1)
{
    row_major matrix view;
    row_major matrix projection;
    
    float3 cameraPosition;
    float cameraPadding;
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
    
    // view direction.
    float3 viewDirection = normalize(cameraPosition - input.worldPosition);
    
    // N dot L.
    float nDotL = saturate(dot(worldNormal, surfaceToLight));
    
    // specular.
    float specularFactor = 0.0f;
    if (nDotL > 0.0f)
    {
        // get reflection vector.
        //float3 reflectionDirection = reflect(-surfaceToLight, worldNormal);
        //specularFactor
        //    = pow(saturate(dot(reflectionDirection, viewDirection)), 32.0f);
        
        float3 halfVector = normalize(surfaceToLight + viewDirection);
        specularFactor = pow(saturate(dot(halfVector, worldNormal)), 32.0f);
        //specularFactor = 1 - specularFactor;
    }
    
    float halfLambert = pow(nDotL * 0.5f + 0.5f, 2.2);
    
    // ambient light.
    float3 ambient = baseColor.rgb * ambientIntensity;
    
    // diffuse light.
    float3 diffuse = baseColor.rgb * lightColor * lightIntensity * halfLambert;
    
    // specular light.
    float specularStrength = 0.5f;
    float3 specular 
        = lightColor * lightIntensity * specularFactor * specularStrength;
    
    return float4(ambient + diffuse + specular, 1.0f);
    //return float4(-lightDirection, 1.0f);
}