// Proponowany vertex shader skinningu (NIE kompilowany fxc w środowisku autora - do weryfikacji na Windows).
// Rozszerza BasicVS.hlsl od Gemini o bone indices/weights. Macierze: wektory wierszowe (mul(v, M)), tak jak
// DirectX::XMFLOAT4X4 i eage::math::Mat4 - bez transpozycji przy wysyłaniu bonów.
// Limit: 64 kości (patrz eage::anim::kMaxBones). Rejestr b3 - wolny w układzie Gemini (b0 Frame, b1 Material, b2 Object).

cbuffer FrameConstants : register(b0)
{
    float4x4 viewProj;
    float4   cameraPos;
    float4   sunDirIntensity;
    float4   sunColor;
    float4   fogColorStart;
    float4   fogParams;
};

cbuffer ObjectConstants : register(b2)
{
    float4x4 world;
    float4   tintColor;
};

cbuffer BoneConstants : register(b3)
{
    float4x4 bones[64];   // = inverseBind * global (Animator::SkinMatrices())
};

struct VSIn
{
    float3 position : POSITION;
    float3 normal   : NORMAL;
    float2 texCoord : TEXCOORD0;
    uint4  boneIdx  : BLENDINDICES;   // R8G8B8A8_UINT
    float4 boneW    : BLENDWEIGHT;    // R8G8B8A8_UNORM (suma = 1)
};

struct VSOut
{
    float4 pos      : SV_POSITION;
    float3 worldPos : TEXCOORD1;
    float3 normal   : NORMAL;
    float2 uv       : TEXCOORD0;
};

VSOut main(VSIn v)
{
    float4x4 skin = bones[v.boneIdx.x] * v.boneW.x + bones[v.boneIdx.y] * v.boneW.y
                  + bones[v.boneIdx.z] * v.boneW.z + bones[v.boneIdx.w] * v.boneW.w;
    float4 p  = mul(float4(v.position, 1.0f), skin);
    float3 n  = mul(float4(v.normal, 0.0f), skin).xyz;

    VSOut o;
    float4 wp = mul(p, world);
    o.worldPos = wp.xyz;
    o.pos      = mul(wp, viewProj);
    o.normal   = normalize(mul(float4(n, 0.0f), world).xyz);
    o.uv       = v.texCoord;
    return o;
}
