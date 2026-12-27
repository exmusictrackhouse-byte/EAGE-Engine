cbuffer FrameConstants : register(b0) {
    row_major float4x4 gViewProj;
    float4 gCameraPos, gSunDirIntensity, gSunColor, gFogColorStart, gFogParams, gFlashDirection;
};
cbuffer MaterialConstants : register(b1) { float4 gBaseColor, gSurfaceParams, gDetailParams; };
struct PSInput {
    float4 clipPos:SV_POSITION; float3 worldPos:TEXCOORD0; float3 worldNrm:TEXCOORD1;
    float2 texCoord:TEXCOORD2; float4 tint:COLOR0;
};
float4 main(PSInput input):SV_TARGET {
    float3 N=normalize(input.worldNrm);
    float3 albedo=gBaseColor.rgb*input.tint.rgb;
    // Gentle concrete grid makes movement and the metric workshop scale readable.
    if(gDetailParams.x>0.5 && N.y>0.5) {
        float2 grid=abs(frac(input.worldPos.xz)-0.5);
        float edge=smoothstep(0.47,0.495,max(grid.x,grid.y));
        albedo*=1-edge*0.17;
    }
    float sun=max(dot(N,normalize(-gSunDirIntensity.xyz)),0);
    float3 light=albedo*(gSunColor.a+sun*gSunDirIntensity.w*gSunColor.rgb);
    const float3 lamps[3]={float3(-3,3.0,3),float3(3,3.0,7),float3(0,3.0,10)};
    [unroll]for(int i=0;i<3;i++) {
        float3 delta=lamps[i]-input.worldPos; float d=max(length(delta),0.01);
        float fade=saturate(1-d/10); float diffuse=max(dot(N,delta/d),0);
        light+=albedo*(0.14+0.6*diffuse)*fade*fade*float3(1,.93,.8);
    }
    if(gCameraPos.w>0.5) {
        float3 ray=input.worldPos-gCameraPos.xyz; float d=max(length(ray),0.01);
        float cone=smoothstep(.86,.97,dot(ray/d,normalize(gFlashDirection.xyz)));
        light+=albedo*cone*saturate(1-d/15)*max(dot(N,-ray/d),.12);
    }
    float3 V=normalize(gCameraPos.xyz-input.worldPos);
    float3 H=normalize(V+normalize(-gSunDirIntensity.xyz));
    light+=pow(saturate(dot(N,H)),28)*gSurfaceParams.y;
    light+=albedo*gDetailParams.y;
    float fog=saturate((length(gCameraPos.xyz-input.worldPos)-55)/390)*gFogParams.y;
    light=lerp(light,gFogColorStart.rgb,fog);
    return float4(pow(saturate(light),1.0/2.2),1);
}
