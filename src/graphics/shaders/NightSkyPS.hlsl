// Linear scene radiance, composited before opaque geometry.
cbuffer FrameConstants : register(b0) {
    row_major float4x4 gViewProj;
    float4 gCameraPos, gSunDirIntensity, gSunColor, gFogColorStart, gFogParams, gFlashDirection;
};
float hash(float2 p) {
    float3 q = frac(p.xyx * 0.1031);
    q += dot(q,q.yzx+33.33);
    return frac((q.x+q.y)*q.z);
}
float noise(float2 p) {
    float2 i=floor(p), f=frac(p); f=f*f*(3-2*f);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
}
float4 main(float4 position:SV_POSITION,float2 uv:TEXCOORD0):SV_TARGET {
    float3 forward=normalize(gFlashDirection.xyz);
    float3 right=normalize(cross(float3(0,1,0),forward));
    float3 up=cross(forward,right);
    float2 p=uv*float2(2,-2)+float2(-1,1);
    float3 ray=normalize(forward+right*p.x*(1280.0/720.0)*0.41421356+up*p.y*0.41421356);
    float horizon=saturate(ray.y*3.0);
    float3 color=lerp(float3(.018,.026,.038),float3(.003,.007,.018),horizon);
    float3 moon=normalize(-gSunDirIntensity.xyz);
    float alignment=dot(ray,moon);
    float halo=pow(saturate(alignment),42.0);
    float disk=smoothstep(.9992,.99965,alignment)*smoothstep(.0,.08,ray.y);
    color+=float3(.045,.071,.11)*halo;
    if(gFogParams.z<1.0f)return float4(color+disk*float3(2.4,2.7,3.0),1);
    float2 cloudUV=ray.xz/(max(ray.y,.08)+.15)*3.2+float2(gFogParams.w*.009,0);
    float cloud=noise(cloudUV)*.56+noise(cloudUV*2.13)*.28+noise(cloudUV*4.27)*.11+noise(cloudUV*8.15)*.05;
    cloud=smoothstep(.38,.72,cloud)*smoothstep(.01,.17,ray.y);
    float3 cloudColor=float3(.024,.031,.042)+halo*float3(.055,.078,.115);
    color=lerp(color,cloudColor,cloud*.86);
    color+=disk*float3(2.4,2.7,3.0)*(1.0-cloud*.9);
    return float4(color,1);
}
