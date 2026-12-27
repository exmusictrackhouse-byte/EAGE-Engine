cbuffer FrameConstants : register(b0) {
    row_major float4x4 vp;
    float4 camera, sun, daylight, fog, params, look;
};
float hash(float n){return frac(sin(n*43.23)*1454.62);}
float ridge(float p){
    float i=floor(p);
    return lerp(hash(i),hash(i+1),frac(p));
}
float4 main(float4 position:SV_POSITION,float2 uv:TEXCOORD0):SV_TARGET{
    float3 r=normalize(cross(float3(0,1,0),look.xyz));
    float3 u=cross(look.xyz,r);
    float3 d=normalize(look.xyz+(uv.x-.5)*1.47276*r+(.5-uv.y)*.82843*u);
    float a=atan2(d.x,d.z)*.15915494;
    float h=d.y;
    float3 col=lerp(float3(.95,.83,.69),float3(.24,.48,.68),smoothstep(.0,.48,h));
    float glow=saturate(dot(d,normalize(float3(.42,.2,-.91))));
    col+=pow(glow,90)*float3(.3,.2,.1)+smoothstep(.99965,.9998,glow)*.6;
    float p=a*52;
    float top=.09+.19*ridge(p*.51)+.085*ridge(p)+.032*ridge(p*4)+.011*ridge(p*23);
    if(h<top){
        float l=clamp(.6+3*(ridge(p+.02)-ridge(p-.02))+.32*(ridge(p*7+h*16)-.5),0,1);
        col=lerp(float3(.22,.31,.44),float3(.62,.69,.78),l);
        col+=smoothstep(.155,.19,h+.09*ridge(p*4+h*18)-.04)*float3(.34,.28,.2);
        col=lerp(float3(.67,.74,.8),col,saturate(h*4));
    }
    if(h<.035+.09*ridge(11+p*.34)+.01*ridge(p*60))
        col=lerp(float3(.65,.73,.79),float3(.21,.32,.39),saturate(h*7));
    return float4(col,1);
}
