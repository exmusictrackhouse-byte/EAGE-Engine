cbuffer FrameConstants : register(b0)
{
    row_major float4x4 gViewProj;
    float4 gCameraPos;
    float4 gSunDirIntensity;
    float4 gSunColor;
    float4 gFogColorStart;
    float4 gFogParams;
    float4 gFlashDirection;
};

cbuffer ObjectConstants : register(b2)
{
    row_major float4x4 gWorld;
    row_major float4x4 gNormalWorld;
    float4 gTintColor;
};

struct VSInput
{
    float3 position : POSITION;
    float3 normal   : NORMAL;
    float2 texCoord : TEXCOORD0;
};

struct VSOutput
{
    float4 clipPos  : SV_POSITION;
    float3 worldPos : TEXCOORD0;
    float3 worldNrm : TEXCOORD1;
    float2 texCoord : TEXCOORD2;
    float4 tint     : COLOR0;
};

VSOutput main(VSInput input)
{
    VSOutput output;

    float4 worldPosition = mul(float4(input.position, 1.0f), gWorld);
    output.clipPos  = mul(worldPosition, gViewProj);
    output.worldPos = worldPosition.xyz;
    output.worldNrm = mul(input.normal, (float3x3)gNormalWorld);
    output.texCoord = input.texCoord;
    output.tint     = gTintColor;

    return output;
}
