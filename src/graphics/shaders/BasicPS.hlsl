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

cbuffer MaterialConstants : register(b1)
{
    float4 gBaseColor;
    float4 gSurfaceParams;
    float4 gDetailParams;
};

cbuffer LocalLights : register(b3)
{
    float4 gLightPosRadius[6];
    float4 gLightColorPower[6];
    float4 gLightControl;
    row_major float4x4 gShadowVP;
};
Texture2D<float> gFlashShadow : register(t2);
SamplerComparisonState gShadowSampler : register(s1);
Texture2D    gAlbedoTex   : register(t0);
Texture2D    gNormalTex   : register(t1);
SamplerState gLinearWrap  : register(s0);

struct PSInput
{
    float4 clipPos  : SV_POSITION;
    float3 worldPos : TEXCOORD0;
    float3 worldNrm : TEXCOORD1;
    float2 texCoord : TEXCOORD2;
    float4 tint     : COLOR0;
};

float ComputeFogFactor(float distanceToCamera)
{
    int fogMode = (int)gFogParams.y;
    if (fogMode == 1)
    {
        float denom = max(gFogParams.x - gFogColorStart.w, 0.0001f);
        return saturate((distanceToCamera - gFogColorStart.w) / denom);
    }
    else if (fogMode == 2)
    {
        float d = max(distanceToCamera - gFogColorStart.w, 0.0f);
        return 1.0f - saturate(exp(-d * gFogParams.x));
    }
    return 0.0f;
}

float wearHash(float2 v) {
    float3 q=frac(v.xyx*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);
}
float wearNoise(float2 p) {
    float2 i=floor(p),f=frac(p);f=f*f*(3-2*f);
    return lerp(lerp(wearHash(i),wearHash(i+float2(1,0)),f.x),lerp(wearHash(i+float2(0,1)),wearHash(i+1),f.x),f.y);
}
float4 main(PSInput input) : SV_TARGET
{
    float4 texColor = gAlbedoTex.Sample(gLinearWrap, input.texCoord);
    float4 albedo = texColor * gBaseColor * input.tint;

    if (gSurfaceParams.w > 0.0f && albedo.a < gSurfaceParams.w)
    {
        discard;
    }

    float3 N = normalize(input.worldNrm);
    float3 geometricN = N;
    float3 dp1=ddx(input.worldPos), dp2=ddy(input.worldPos);
    float2 duv1=ddx(input.texCoord), duv2=ddy(input.texCoord);
    float3 T=cross(dp2,N)*duv1.x+cross(N,dp1)*duv2.x;
    float3 B=cross(dp2,N)*duv1.y+cross(N,dp1)*duv2.y;
    float basis=max(dot(T,T),dot(B,B));
    // Explicit gradients permit quality-dependent sampling.
    [branch] if(gFogParams.z>=2.0f && basis>1e-12f){
        float3 nm=gNormalTex.SampleGrad(gLinearWrap,input.texCoord,duv1,duv2).xyz*2.0f-1.0f;
        N=normalize(N*max(nm.z,0.1f)+(T*nm.x+B*nm.y)*rsqrt(basis)*gDetailParams.z);
    }
    float floorHeight=frac((input.worldPos.y+0.001f)/4.0f)*4.0f;
    bool inside=abs(input.worldPos.x)<77.7f && abs(input.worldPos.z)<37.7f && input.worldPos.y<15.99f;
    if(gDetailParams.x>0.5f && abs(geometricN.y)<0.2f){
        float band=1.0f-smoothstep(1.13f,1.15f,floorHeight);
        albedo.rgb*=lerp(float3(1,1,1),float3(.48,.62,.53),band);
        if(floorHeight<.13f)albedo.rgb*=.48f;
        if(floorHeight>1.10f&&floorHeight<1.17f)albedo.rgb*=.63f;
    }
    // Large non-repeating stains overlay tiled wall materials.
    [branch] if(abs(gDetailParams.x)>.5f && abs(geometricN.y)<.2f && gFogParams.z>=2.0f){
        float axis=abs(geometricN.x)>.5f?input.worldPos.z:input.worldPos.x;
        float2 p=float2(axis,input.worldPos.y);
        float stain=wearNoise(p*float2(.42,.27))*.58f+wearNoise(p*float2(3.1,.19))*.42f;
        float streak=smoothstep(.43f,.78f,stain);
        albedo.rgb*=lerp(float3(1,1,1),float3(.45,.49,.43),streak*.64f);
    }
    // World-space moisture patches: continuous across adjacent meshes.
    float wet=0.0f;
    [branch] if(gDetailParams.w>.1f && geometricN.y>.5f && gFogParams.z>=2.0f) {
        float2 p=input.worldPos.xz;
        float field=sin(p.x*.87f+sin(p.y*.51f)*1.6f)*cos(p.y*.73f+sin(p.x*.32f))
                    +.35f*sin(p.x*3.17f+p.y*2.93f);
        wet=smoothstep(.02f,.65f,field)*gDetailParams.w;
        N=normalize(lerp(N,geometricN,wet*.75f));
        albedo.rgb*=lerp(1.0f,.59f,wet);
    }
    float3 L = normalize(-gSunDirIntensity.xyz);
    

    float ndotl = max(dot(N, L), 0.0f);
    float roughness=lerp(gSurfaceParams.x,.12f,wet);
    float shininess=lerp(160.0f,5.0f,saturate(roughness));
    float specular=lerp(gSurfaceParams.y,.48f,wet);
    float3 V=normalize(gCameraPos.xyz-input.worldPos);
    float fresnel=.04f+.96f*pow(1.0f-saturate(dot(N,V)),5.0f);
    float spec = 0.0f;
    [branch] if (gFogParams.z >= 2.0f && ndotl > 0.0f) {
        
        float3 H = normalize(L + V);
        spec = pow(max(dot(N,H),0.0f),shininess)*specular;
    }

    // Cheap height-based indirect shading; not screen-space AO.
    float storey=floor((input.worldPos.y+.02f)/4.0f);
    float baseAmbient=storey<0.0f?.095f:storey>=3.0f?.10f:.15f;
    float3 ambientTint=storey<0.0f?float3(1,.94,.81):float3(.88,.96,1);
    float wallContact=1.0f;
    if(inside && abs(geometricN.y)<.2f){
        wallContact=.72f+.28f*smoothstep(.03f,.55f,floorHeight);
        wallContact*=1.0f-.12f*smoothstep(3.35f,3.98f,floorHeight);
    }
    float3 ambient = (inside ? baseAmbient : gSunColor.a) * albedo.rgb * (inside ? ambientTint*wallContact : float3(1,1,1));
    float3 direct  = (albedo.rgb * ndotl + spec.xxx) * gSunColor.rgb * gSunDirIntensity.w;
    float3 litColor = ambient + direct*(inside ? .08f : 1.0f);
    // Approximate sky reflection, not a reflected view of scene geometry.
    litColor+=wet*fresnel*(inside?float3(.015,.021,.027):float3(.06,.085,.13));
    [loop] for(int i=0; i<(int)gLightControl.x; ++i) {
        float3 delta=gLightPosRadius[i].xyz-input.worldPos;
        if(floor(gLightPosRadius[i].y/4.0f)!=floor((input.worldPos.y+.02f)/4.0f))continue;
        float distanceToLight=max(length(delta),0.001f);
        float fade=saturate(1.0f-distanceToLight/max(gLightPosRadius[i].w,.1f));
        float lambert=saturate(dot(N,delta/distanceToLight));
        float3 lampTerm=albedo.rgb*(0.12f+0.88f*lambert);
        [branch] if(gFogParams.z>=2.0f && lambert>0.0f){
            float3 viewDir=normalize(gCameraPos.xyz-input.worldPos);
            float3 halfDir=normalize(delta/distanceToLight+viewDir);
            lampTerm+=pow(saturate(dot(N,halfDir)),shininess)*specular*(.5f+fresnel);
        }
        litColor += lampTerm*gLightColorPower[i].rgb*gLightColorPower[i].w*fade*fade;
    }
    [branch] if (gCameraPos.w > 0.5f) {
    float3 fromCamera = input.worldPos - gCameraPos.xyz;
    float lightDist = max(length(fromCamera), 0.001f);
    float cone = smoothstep(0.83f, 0.95f, dot(fromCamera/lightDist, normalize(gFlashDirection.xyz)));
    float falloff = saturate(1.0f - lightDist/max(gFlashDirection.w, 0.1f));
    float facing = saturate(dot(N, -fromCamera/lightDist));
    float flashlight = gCameraPos.w * cone * falloff * falloff * (0.25f + 0.75f*facing);
    [branch] if(gLightControl.y>0.5f && cone>0.0f && falloff>0.0f){
        float4 clip=mul(float4(input.worldPos,1),gShadowVP);
        if(clip.w>0.0f){float3 ndc=clip.xyz/clip.w;float2 uv=ndc.xy*float2(0.5f,-0.5f)+0.5f;
            if(all(uv>=0.0f)&&all(uv<=1.0f)&&ndc.z>=0.0f&&ndc.z<=1.0f)
                {
                    float depth=ndc.z-0.0015f;
                    if(gFogParams.z>=3.0f){
                        float2 t=float2(.7f,.7f)/1024.0f;
                        flashlight*=.25f*(gFlashShadow.SampleCmpLevelZero(gShadowSampler,uv+t,depth)+gFlashShadow.SampleCmpLevelZero(gShadowSampler,uv-t,depth)+gFlashShadow.SampleCmpLevelZero(gShadowSampler,uv+float2(t.x,-t.y),depth)+gFlashShadow.SampleCmpLevelZero(gShadowSampler,uv+float2(-t.x,t.y),depth));
                    }else flashlight*=gFlashShadow.SampleCmpLevelZero(gShadowSampler,uv,depth);
                }
        }
    }
    litColor += albedo.rgb * flashlight * 3.0f * float3(1.0f,0.96f,0.86f);

    }
    litColor += albedo.rgb * gDetailParams.y * 3.2f;
    float dist = length(gCameraPos.xyz - input.worldPos);
    float fogFactor=ComputeFogFactor(dist)*(inside?.42f:1.0f);
    if(gFogParams.y>0.0f && gFogParams.z>=2.0f) {
        // Bounded low-lying haze, stronger outside and on the basement floor.
        float height=inside?floorHeight:max(input.worldPos.y,0.0f);
        float haze=(1.0f-exp(-dist*(inside?.014f:.025f)))*exp(-height*.65f);
        fogFactor=saturate(fogFactor+haze*(inside?.22f:.40f));
    }
    float3 finalColor=lerp(litColor,gFogColorStart.rgb,saturate(fogFactor));
    // Keep linear HDR values for the separate fullscreen pass.
    return float4(max(finalColor,0.0f),albedo.a);
}
