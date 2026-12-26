// Fullscreen tone mapping and bounded bloom. No screen-space reflection pass.
cbuffer FrameConstants : register(b0) {
    row_major float4x4 gViewProj;
    float4 gCameraPos, gSunDirIntensity, gSunColor, gFogColorStart, gFogParams, gFlashDirection;
};
Texture2D<float4> gScene : register(t0);
float3 readScene(int2 p) { return gScene.Load(int3(clamp(p,int2(0,0),int2(1279,719)),0)).rgb; }
float3 bright(int2 p) { return max(readScene(p)-.65,0); }
float3 tone(float3 x) {
    x=max(x,0.0); return saturate((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14));
}
float4 main(float4 pos:SV_POSITION,float2 uv:TEXCOORD0):SV_TARGET {
    int2 p=int2(pos.xy);float3 col=readScene(p);
    [branch] if(gFogParams.z>=2) {
        float3 bloom=bright(p)*.18;
        bloom+=(bright(p+int2(3,0))+bright(p-int2(3,0))+bright(p+int2(0,3))+bright(p-int2(0,3)))*.12;
        bloom+=(bright(p+int2(7,7))+bright(p+int2(-7,7))+bright(p+int2(7,-7))+bright(p-int2(7,7)))*.065;
        col+=bloom*.32;
        float gray=dot(col,float3(.2126,.7152,.0722));
        col=lerp(col,gray.xxx,.10);
        float2 d=(uv-.5)*float2(1.0,.76);
        col*=1.0-.23*smoothstep(.08,.38,dot(d,d));
    }
    col=tone(col*1.35);
    return float4(pow(col,1.0/2.2),1);
}
